#pragma once

#include "core/chess/position.h"
#include "core/notation/uci.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QObject>
#include <QSocketNotifier>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#ifdef Q_OS_UNIX
#include <cerrno>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace zelyrachess::hardware {

enum class BoardConnectionState { Disconnected, Connecting, Connected, Error };

struct ElectronicBoardDescriptor {
    QString adapterId;
    QString displayName;
    QString transport; // e.g. "serial", "bluetooth", "hid/ble"
    bool hardwareVerified = false; // Remains false until verified on real physical hardware per AGENTS.md
};

// Abstract adapter interface for electronic chessboards (DGT, Millennium, Certabo, Chessnut).
class IElectronicBoardAdapter {
public:
    virtual ~IElectronicBoardAdapter() = default;
    [[nodiscard]] virtual ElectronicBoardDescriptor descriptor() const = 0;
    [[nodiscard]] virtual BoardConnectionState state() const = 0;
    virtual bool connectDevice(const QString& devicePath) = 0;
    virtual void disconnectDevice() = 0;
};

// Scans Linux /dev for common USB-serial / Bluetooth RFCOMM electronic board endpoints.
[[nodiscard]] inline QStringList discoverLinuxSerialDevices() {
    QStringList devices;
#ifdef Q_OS_UNIX
    QDir devDir(QStringLiteral("/dev"));
    const QStringList filters{
        QStringLiteral("ttyUSB*"),
        QStringLiteral("ttyACM*"),
        QStringLiteral("rfcomm*"),
    };
    for (const auto& name : devDir.entryList(filters, QDir::System | QDir::Readable, QDir::Name)) {
        devices.push_back(QStringLiteral("/dev/") + name);
    }
#endif
    return devices;
}

[[nodiscard]] inline std::string fenPlacementOf(const chess::Position& pos) {
    const std::string fen = pos.toFen();
    const auto sp = fen.find(' ');
    return sp == std::string::npos ? fen : fen.substr(0, sp);
}

// Infers a unique legal move from `current` whose resulting board placement matches `observedPlacement`.
[[nodiscard]] inline std::optional<chess::Move> inferLegalMoveFromBoardPlacement(
    const chess::Position& current, const std::string& observedPlacement) {
    std::optional<chess::Move> matched;
    for (const auto& mv : current.legalMoves()) {
        const auto next = current.played(mv);
        if (!next) continue;
        if (fenPlacementOf(*next) == observedPlacement) {
            if (matched) return std::nullopt; // Ambiguous
            matched = mv;
        }
    }
    return matched;
}

// ============================================================================
// 1. DGT Electronic Board & DGT Clock Serial Protocol (2.9.0)
// ============================================================================
namespace dgt {

constexpr std::uint8_t kCmdSendBrd = 0x42;
constexpr std::uint8_t kCmdSendClk = 0x41;
constexpr std::uint8_t kCmdUpdateNice = 0x4b;
constexpr std::uint8_t kCmdReturnSerialNr = 0x45;
constexpr std::uint8_t kCmdReturnVersion = 0x4d;

constexpr std::uint8_t kMsgBoardDump = 0x86;     // 3-byte header + 64-byte board = 67 bytes
constexpr std::uint8_t kMsgBWTimer = 0x8d;       // 3-byte header + 7-byte clock = 10 bytes
constexpr std::uint8_t kMsgFieldUpdate = 0x8e;   // 3-byte header + 2 bytes (sq, piece) = 5 bytes
constexpr std::uint8_t kMsgSerialNr = 0x91;
constexpr std::uint8_t kMsgVersion = 0x93;

struct DgtClockState {
    int rightHours = 0;
    int rightMinutes = 0;
    int rightSeconds = 0;
    int leftHours = 0;
    int leftMinutes = 0;
    int leftSeconds = 0;
    bool clockRunning = false;
    bool rightTurn = false;
    bool leftTurn = false;
    bool connected = false;

    [[nodiscard]] int rightTotalSeconds() const { return rightHours * 3600 + rightMinutes * 60 + rightSeconds; }
    [[nodiscard]] int leftTotalSeconds() const { return leftHours * 3600 + leftMinutes * 60 + leftSeconds; }
};

[[nodiscard]] inline int bcdToInt(std::uint8_t bcd) {
    return ((bcd >> 4) & 0x0f) * 10 + (bcd & 0x0f);
}

[[nodiscard]] inline std::uint8_t intToBcd(int val) {
    const int clamped = std::clamp(val, 0, 99);
    return static_cast<std::uint8_t>(((clamped / 10) << 4) | (clamped % 10));
}

[[nodiscard]] inline std::optional<char> decodePieceByte(std::uint8_t code) {
    switch (code) {
        case 0x00: return '.';
        case 0x01: return 'P';
        case 0x02: return 'R';
        case 0x03: return 'N';
        case 0x04: return 'B';
        case 0x05: return 'K';
        case 0x06: return 'Q';
        case 0x07: return 'p';
        case 0x08: return 'r';
        case 0x09: return 'n';
        case 0x0a: return 'b';
        case 0x0b: return 'k';
        case 0x0c: return 'q';
        default: return std::nullopt;
    }
}

[[nodiscard]] inline std::optional<std::uint8_t> encodePieceChar(char piece) {
    switch (piece) {
        case '.': return 0x00;
        case 'P': return 0x01;
        case 'R': return 0x02;
        case 'N': return 0x03;
        case 'B': return 0x04;
        case 'K': return 0x05;
        case 'Q': return 0x06;
        case 'p': return 0x07;
        case 'r': return 0x08;
        case 'n': return 0x09;
        case 'b': return 0x0a;
        case 'k': return 0x0b;
        case 'q': return 0x0c;
        default: return std::nullopt;
    }
}

struct DgtBoardState {
    // DGT square order: index 0 = a8, 1 = b8, ..., 7 = h8, 8 = a7, ..., 63 = h1.
    std::array<char, 64> squares{};
    DgtBoardState() { squares.fill('.'); }

    [[nodiscard]] std::string toFenPlacement() const {
        std::string fen;
        fen.reserve(72);
        for (int rank = 0; rank < 8; ++rank) {
            if (rank > 0) fen.push_back('/');
            int empty = 0;
            for (int file = 0; file < 8; ++file) {
                const char p = squares[static_cast<std::size_t>(rank * 8 + file)];
                if (p == '.') {
                    ++empty;
                } else {
                    if (empty > 0) {
                        fen.push_back(static_cast<char>('0' + empty));
                        empty = 0;
                    }
                    fen.push_back(p);
                }
            }
            if (empty > 0) fen.push_back(static_cast<char>('0' + empty));
        }
        return fen;
    }
};

[[nodiscard]] inline QByteArray buildBoardDumpPacket(const DgtBoardState& state) {
    QByteArray pkt;
    pkt.reserve(67);
    pkt.append(static_cast<char>(kMsgBoardDump));
    pkt.append(static_cast<char>(0x00));
    pkt.append(static_cast<char>(67));
    for (const char ch : state.squares) {
        pkt.append(static_cast<char>(encodePieceChar(ch).value_or(0x00)));
    }
    return pkt;
}

[[nodiscard]] inline QByteArray buildFieldUpdatePacket(std::uint8_t dgtSquare, char piece) {
    QByteArray pkt;
    pkt.reserve(5);
    pkt.append(static_cast<char>(kMsgFieldUpdate));
    pkt.append(static_cast<char>(0x00));
    pkt.append(static_cast<char>(5));
    pkt.append(static_cast<char>(dgtSquare));
    pkt.append(static_cast<char>(encodePieceChar(piece).value_or(0x00)));
    return pkt;
}

[[nodiscard]] inline QByteArray buildClockPacket(const DgtClockState& clk) {
    QByteArray pkt;
    pkt.reserve(10);
    pkt.append(static_cast<char>(kMsgBWTimer));
    pkt.append(static_cast<char>(0x00));
    pkt.append(static_cast<char>(10));
    pkt.append(static_cast<char>(clk.rightHours & 0x0f));
    pkt.append(static_cast<char>(intToBcd(clk.rightMinutes)));
    pkt.append(static_cast<char>(intToBcd(clk.rightSeconds)));
    pkt.append(static_cast<char>(clk.leftHours & 0x0f));
    pkt.append(static_cast<char>(intToBcd(clk.leftMinutes)));
    pkt.append(static_cast<char>(intToBcd(clk.leftSeconds)));
    std::uint8_t status = 0;
    if (clk.clockRunning) status |= 0x01;
    if (clk.rightTurn) status |= 0x08;
    if (clk.leftTurn) status |= 0x10;
    pkt.append(static_cast<char>(status));
    return pkt;
}

[[nodiscard]] inline std::string fenPlacementOf(const chess::Position& pos) {
    return hardware::fenPlacementOf(pos);
}

[[nodiscard]] inline std::optional<chess::Move> inferLegalMoveFromBoardPlacement(
    const chess::Position& current, const std::string& observedPlacement) {
    return hardware::inferLegalMoveFromBoardPlacement(current, observedPlacement);
}

// Incremental stream parser for DGT serial packets (board dump, field updates & DGT XL/3000 clock).
class DgtStreamParser final {
public:
    std::function<void(const DgtBoardState&)> onBoardStateChanged;
    std::function<void(const DgtClockState&)> onClockStateChanged;

    void reset() {
        buffer_.clear();
        hasDump_ = false;
        state_ = DgtBoardState{};
        clockState_ = DgtClockState{};
    }

    void feed(const QByteArray& chunk) {
        if (chunk.isEmpty()) return;
        buffer_.append(chunk);
        if (buffer_.size() > 65536) {
            buffer_.clear();
            return;
        }
        while (buffer_.size() >= 3) {
            const auto msgType = static_cast<std::uint8_t>(buffer_[0]);
            if ((msgType & 0x80u) == 0u) {
                buffer_.remove(0, 1);
                continue;
            }
            const auto msb = static_cast<std::uint8_t>(buffer_[1]) & 0x7fu;
            const auto lsb = static_cast<std::uint8_t>(buffer_[2]) & 0x7fu;
            const int msgLen = static_cast<int>((msb << 7) | lsb);
            if (msgLen < 3 || msgLen > 4096) {
                buffer_.remove(0, 1);
                continue;
            }
            if (buffer_.size() < msgLen) break;

            const QByteArray packet = buffer_.left(msgLen);
            buffer_.remove(0, msgLen);
            processPacket(msgType, packet);
        }
    }

    [[nodiscard]] bool hasBoardDump() const { return hasDump_; }
    [[nodiscard]] const DgtBoardState& state() const { return state_; }
    [[nodiscard]] const DgtClockState& clockState() const { return clockState_; }

private:
    void processPacket(std::uint8_t msgType, const QByteArray& packet) {
        if (msgType == kMsgBoardDump && packet.size() == 67) {
            DgtBoardState next;
            for (int i = 0; i < 64; ++i) {
                const auto ch = decodePieceByte(static_cast<std::uint8_t>(packet[3 + i]));
                if (!ch) return;
                next.squares[static_cast<std::size_t>(i)] = *ch;
            }
            state_ = next;
            hasDump_ = true;
            if (onBoardStateChanged) onBoardStateChanged(state_);
        } else if (msgType == kMsgFieldUpdate && packet.size() == 5 && hasDump_) {
            const auto sq = static_cast<std::uint8_t>(packet[3]);
            const auto ch = decodePieceByte(static_cast<std::uint8_t>(packet[4]));
            if (sq < 64 && ch) {
                state_.squares[sq] = *ch;
                if (onBoardStateChanged) onBoardStateChanged(state_);
            }
        } else if (msgType == kMsgBWTimer && packet.size() == 10) {
            const auto rHourRaw = static_cast<std::uint8_t>(packet[3]);
            const auto status = static_cast<std::uint8_t>(packet[9]);
            DgtClockState clk;
            clk.connected = (status & 0x20u) == 0u;
            clk.rightHours = rHourRaw & 0x0fu;
            clk.rightMinutes = bcdToInt(static_cast<std::uint8_t>(packet[4]));
            clk.rightSeconds = bcdToInt(static_cast<std::uint8_t>(packet[5]));
            clk.leftHours = static_cast<std::uint8_t>(packet[6]) & 0x0fu;
            clk.leftMinutes = bcdToInt(static_cast<std::uint8_t>(packet[7]));
            clk.leftSeconds = bcdToInt(static_cast<std::uint8_t>(packet[8]));
            clk.clockRunning = (status & 0x01u) != 0u;
            clk.rightTurn = (status & 0x08u) != 0u;
            clk.leftTurn = (status & 0x10u) != 0u;
            clockState_ = clk;
            if (onClockStateChanged) onClockStateChanged(clockState_);
        }
    }

    QByteArray buffer_;
    DgtBoardState state_;
    DgtClockState clockState_;
    bool hasDump_ = false;
};

// Real Linux POSIX serial/USB adapter for DGT boards (9600 8N1 raw mode via QSocketNotifier).
// Hardware verification status remains false until tested on a physical DGT board.
class DgtSerialBoardAdapter final : public QObject, public IElectronicBoardAdapter {
public:
    std::function<void(const std::string& fenPlacement)> onBoardPlacementChanged;
    std::function<void(const DgtClockState&)> onClockUpdated;
    std::function<void(const QString&)> onStatusMessage;

    explicit DgtSerialBoardAdapter(QObject* parent = nullptr) : QObject(parent) {
        parser_.onBoardStateChanged = [this](const DgtBoardState& st) {
            if (onBoardPlacementChanged) onBoardPlacementChanged(st.toFenPlacement());
        };
        parser_.onClockStateChanged = [this](const DgtClockState& clk) {
            if (onClockUpdated) onClockUpdated(clk);
        };
    }

    ~DgtSerialBoardAdapter() override { disconnectDevice(); }

    [[nodiscard]] ElectronicBoardDescriptor descriptor() const override {
        return {
            QStringLiteral("dgt-serial"),
            QStringLiteral("DGT e-Board (USB / Serial / Bluetooth RFCOMM)"),
            QStringLiteral("serial"),
            false, // Community physical hardware test still open per AGENTS.md
        };
    }

    [[nodiscard]] BoardConnectionState state() const override { return state_; }

    bool connectDevice(const QString& devicePath) override {
        disconnectDevice();
        if (devicePath.trimmed().isEmpty()) {
            state_ = BoardConnectionState::Error;
            if (onStatusMessage) onStatusMessage(QObject::tr("No serial device path selected."));
            return false;
        }
#ifdef Q_OS_UNIX
        const QByteArray encoded = QFile::encodeName(devicePath.trimmed());
        fd_ = ::open(encoded.constData(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd_ < 0) {
            state_ = BoardConnectionState::Error;
            if (onStatusMessage) onStatusMessage(QObject::tr("Could not open %1 (errno %2). Check permissions (dialout group).").arg(devicePath).arg(errno));
            return false;
        }
        struct termios tty{};
        if (::tcgetattr(fd_, &tty) == 0) {
            ::cfsetispeed(&tty, B9600);
            ::cfsetospeed(&tty, B9600);
            ::cfmakeraw(&tty);
            tty.c_cflag |= (CLOCAL | CREAD);
            tty.c_cflag &= ~static_cast<tcflag_t>(PARENB | CSTOPB | CRTSCTS);
            tty.c_cflag = (tty.c_cflag & ~static_cast<tcflag_t>(CSIZE)) | CS8;
            ::tcsetattr(fd_, TCSANOW, &tty);
        }
        notifier_ = new QSocketNotifier(fd_, QSocketNotifier::Read, this);
        connect(notifier_, &QSocketNotifier::activated, this, [this] { readAvailable(); });
        state_ = BoardConnectionState::Connected;
        parser_.reset();
        // Request initial board dump + nice update mode + clock
        sendCommandByte(kCmdSendBrd);
        sendCommandByte(kCmdUpdateNice);
        sendCommandByte(kCmdSendClk);
        if (onStatusMessage) onStatusMessage(QObject::tr("Connected to DGT board on %1 (9600 8N1).").arg(devicePath));
        return true;
#else
        state_ = BoardConnectionState::Error;
        if (onStatusMessage) onStatusMessage(QObject::tr("POSIX serial transport is only available on Linux/Unix."));
        return false;
#endif
    }

    void disconnectDevice() override {
#ifdef Q_OS_UNIX
        if (notifier_) {
            notifier_->setEnabled(false);
            delete notifier_;
            notifier_ = nullptr;
        }
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
#endif
        parser_.reset();
        state_ = BoardConnectionState::Disconnected;
    }

    // Allows feeding captured or simulated DGT bytes directly for diagnostics without physical hardware.
    void feedDiagnosticBytes(const QByteArray& bytes) {
        parser_.feed(bytes);
    }

private:
    void sendCommandByte(std::uint8_t cmd) {
#ifdef Q_OS_UNIX
        if (fd_ >= 0) {
            const auto written = ::write(fd_, &cmd, 1);
            (void)written;
        }
#else
        (void)cmd;
#endif
    }

    void readAvailable() {
#ifdef Q_OS_UNIX
        if (fd_ < 0) return;
        std::array<char, 512> buf{};
        while (true) {
            const ssize_t n = ::read(fd_, buf.data(), buf.size());
            if (n > 0) {
                parser_.feed(QByteArray(buf.data(), static_cast<qsizetype>(n)));
            } else {
                break;
            }
        }
#endif
    }

    DgtStreamParser parser_;
    BoardConnectionState state_ = BoardConnectionState::Disconnected;
#ifdef Q_OS_UNIX
    int fd_ = -1;
    QSocketNotifier* notifier_ = nullptr;
#endif
};

} // namespace dgt

// ============================================================================
// 2. Millennium ChessLink Protocol Parser (2.9.1)
// ============================================================================
namespace millennium {

// Strips odd-parity bit (bit 7) used on Millennium ChessLink 7-bit ASCII frames.
[[nodiscard]] inline QByteArray stripOddParity(const QByteArray& raw) {
    QByteArray out;
    out.reserve(raw.size());
    for (const char ch : raw) {
        out.append(static_cast<char>(static_cast<std::uint8_t>(ch) & 0x7fu));
    }
    return out;
}

[[nodiscard]] inline QByteArray addOddParity(const QByteArray& ascii) {
    QByteArray out;
    out.reserve(ascii.size());
    for (const char ch : ascii) {
        auto b = static_cast<std::uint8_t>(ch) & 0x7fu;
        int ones = 0;
        for (int i = 0; i < 7; ++i) if ((b >> i) & 1u) ++ones;
        if ((ones % 2) == 0) b |= 0x80u;
        out.append(static_cast<char>(b));
    }
    return out;
}

// Parses a Millennium ChessLink board status frame: 's' followed by 64 piece chars (h8..a1 or a8..h1).
// ChessLink transmits from h1..a8 (or reversed depending on orientation); `h8ToA1Order` selects standard ChessLink order.
[[nodiscard]] inline std::optional<std::string> parseStatusFrameToFenPlacement(
    const QByteArray& rawFrame, bool standardChessLinkOrder = true) {
    const QByteArray ascii = stripOddParity(rawFrame).trimmed();
    if (ascii.size() < 65 || ascii[0] != 's') return std::nullopt;
    std::array<char, 64> squares{}; // a8..h1
    for (int i = 0; i < 64; ++i) {
        const char ch = ascii[1 + i];
        if (ch != '.' && std::string_view("PNBRQKpnbrqk").find(ch) == std::string_view::npos) {
            return std::nullopt;
        }
        // Standard ChessLink order: index 0 = h1, 1 = g1, ..., 7 = a1, ..., 63 = a8 -> reverse to a8..h1
        const int targetIdx = standardChessLinkOrder ? (63 - i) : i;
        squares[static_cast<std::size_t>(targetIdx)] = ch;
    }
    dgt::DgtBoardState tmp;
    tmp.squares = squares;
    return tmp.toFenPlacement();
}

} // namespace millennium

// ============================================================================
// 3. Certabo RFID Electronic Board Protocol Parser (2.9.1)
// ============================================================================
namespace certabo {

// Certabo boards emit 64 space-separated 5-byte RFID chip signatures per line (a8..h1).
// Calibration maps observed RFID signatures on the starting position to FEN piece characters.
class CertaboRfidDecoder final {
public:
    bool calibrateFromStartingPosition(const QString& rawLine) {
        const QStringList tokens = rawLine.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (tokens.size() != 64) return false;
        static constexpr std::string_view kStartSquares =
            "rnbqkbnr"
            "pppppppp"
            "........"
            "........"
            "........"
            "........"
            "PPPPPPPP"
            "RNBQKBNR";
        chipToPiece_.clear();
        for (int i = 0; i < 64; ++i) {
            const QString& tok = tokens[i];
            const char piece = kStartSquares[static_cast<std::size_t>(i)];
            if (piece == '.') {
                emptyToken_ = tok;
            } else {
                chipToPiece_[tok] = piece;
            }
        }
        calibrated_ = !chipToPiece_.empty();
        return calibrated_;
    }

    [[nodiscard]] std::optional<std::string> decodeLineToFenPlacement(const QString& rawLine) const {
        if (!calibrated_) return std::nullopt;
        const QStringList tokens = rawLine.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (tokens.size() != 64) return std::nullopt;
        dgt::DgtBoardState st;
        for (int i = 0; i < 64; ++i) {
            const QString& tok = tokens[i];
            if (tok == emptyToken_ || tok == QStringLiteral("0-0-0-0-0")) {
                st.squares[static_cast<std::size_t>(i)] = '.';
            } else if (const auto it = chipToPiece_.find(tok); it != chipToPiece_.end()) {
                st.squares[static_cast<std::size_t>(i)] = it->second;
            } else {
                return std::nullopt;
            }
        }
        return st.toFenPlacement();
    }

    [[nodiscard]] bool isCalibrated() const { return calibrated_; }

private:
    std::map<QString, char> chipToPiece_;
    QString emptyToken_ = QStringLiteral("0-0-0-0-0");
    bool calibrated_ = false;
};

} // namespace certabo

// ============================================================================
// 4. Chessnut (Air / Pro / Evo) Nibble-Packed Board Packet Parser (2.9.1)
// ============================================================================
namespace chessnut {

// Chessnut board packets start with 0x01, 0x24 followed by 32 bytes (64 4-bit nibbles, a8..h1).
[[nodiscard]] inline std::optional<char> decodeNibble(std::uint8_t nibble) {
    switch (nibble & 0x0fu) {
        case 0x0: return '.';
        case 0x1: return 'q';
        case 0x2: return 'k';
        case 0x3: return 'b';
        case 0x4: return 'p';
        case 0x5: return 'n';
        case 0x6: return 'R';
        case 0x7: return 'P';
        case 0x8: return 'r';
        case 0x9: return 'B';
        case 0xa: return 'N';
        case 0xb: return 'Q';
        case 0xc: return 'K';
        default: return std::nullopt;
    }
}

[[nodiscard]] inline std::optional<std::uint8_t> encodeNibble(char piece) {
    switch (piece) {
        case '.': return 0x0;
        case 'q': return 0x1;
        case 'k': return 0x2;
        case 'b': return 0x3;
        case 'p': return 0x4;
        case 'n': return 0x5;
        case 'R': return 0x6;
        case 'P': return 0x7;
        case 'r': return 0x8;
        case 'B': return 0x9;
        case 'N': return 0xa;
        case 'Q': return 0xb;
        case 'K': return 0xc;
        default: return std::nullopt;
    }
}

[[nodiscard]] inline QByteArray buildBoardPacket(const std::array<char, 64>& squares) {
    QByteArray pkt;
    pkt.reserve(34);
    pkt.append(static_cast<char>(0x01));
    pkt.append(static_cast<char>(0x24));
    for (int i = 0; i < 64; i += 2) {
        const auto hi = encodeNibble(squares[static_cast<std::size_t>(i)]).value_or(0);
        const auto lo = encodeNibble(squares[static_cast<std::size_t>(i + 1)]).value_or(0);
        pkt.append(static_cast<char>((hi << 4) | lo));
    }
    return pkt;
}

[[nodiscard]] inline std::optional<std::string> parseBoardPacketToFenPlacement(const QByteArray& pkt) {
    if (pkt.size() < 34 ||
        static_cast<std::uint8_t>(pkt[0]) != 0x01u ||
        static_cast<std::uint8_t>(pkt[1]) != 0x24u) {
        return std::nullopt;
    }
    dgt::DgtBoardState st;
    for (int i = 0; i < 32; ++i) {
        const auto b = static_cast<std::uint8_t>(pkt[2 + i]);
        const auto p0 = decodeNibble(b >> 4);
        const auto p1 = decodeNibble(b & 0x0fu);
        if (!p0 || !p1) return std::nullopt;
        st.squares[static_cast<std::size_t>(i * 2)] = *p0;
        st.squares[static_cast<std::size_t>(i * 2 + 1)] = *p1;
    }
    return st.toFenPlacement();
}

} // namespace chessnut

} // namespace zelyrachess::hardware
