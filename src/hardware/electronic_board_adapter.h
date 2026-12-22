#pragma once

#include "core/chess/position.h"
#include "core/notation/uci.h"

#include <QByteArray>
#include <QString>
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace zelyrachess::hardware {

enum class BoardConnectionState { Disconnected, Connecting, Connected, Error };

struct ElectronicBoardDescriptor {
    QString adapterId;
    QString displayName;
    QString transport; // e.g. "serial", "bluetooth", "livechess"
    bool hardwareVerified = false;
};

// Abstract adapter interface for electronic chessboards (e.g. DGT USB/BT e-Boards).
class IElectronicBoardAdapter {
public:
    virtual ~IElectronicBoardAdapter() = default;
    [[nodiscard]] virtual ElectronicBoardDescriptor descriptor() const = 0;
    [[nodiscard]] virtual BoardConnectionState state() const = 0;
    virtual bool connectDevice(const QString& devicePath) = 0;
    virtual void disconnectDevice() = 0;
};

// DGT Serial Protocol v1.x message constants (publicly documented DGT electronic board protocol).
namespace dgt {
constexpr std::uint8_t kCmdSendBrd = 0x42;
constexpr std::uint8_t kCmdUpdateNice = 0x4b;
constexpr std::uint8_t kCmdReturnSerialNr = 0x45;
constexpr std::uint8_t kCmdReturnVersion = 0x4d;

constexpr std::uint8_t kMsgBoardDump = 0x86;     // 3-byte header + 64-byte board = 67 bytes
constexpr std::uint8_t kMsgFieldUpdate = 0x8e;   // 3-byte header + 2 bytes (sq, piece) = 5 bytes
constexpr std::uint8_t kMsgSerialNr = 0x91;
constexpr std::uint8_t kMsgVersion = 0x93;

// Maps DGT piece codes (0x00..0x0C) to FEN piece characters ('.' for empty).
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
    pkt.append(static_cast<char>(0x00)); // MSB of 67
    pkt.append(static_cast<char>(67));   // LSB of 67
    for (const char ch : state.squares) {
        const auto code = encodePieceChar(ch).value_or(0x00);
        pkt.append(static_cast<char>(code));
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

// Incremental stream parser for DGT serial packets (handles fragmented & coalesced serial reads).
class DgtStreamParser final {
public:
    std::function<void(const DgtBoardState&)> onBoardStateChanged;

    void reset() {
        buffer_.clear();
        hasDump_ = false;
        state_ = DgtBoardState{};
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
                // Resynchronize to next message header byte (MSB set)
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
            if (buffer_.size() < msgLen) break; // Wait for remaining bytes

            const QByteArray packet = buffer_.left(msgLen);
            buffer_.remove(0, msgLen);
            processPacket(msgType, packet);
        }
    }

    [[nodiscard]] bool hasBoardDump() const { return hasDump_; }
    [[nodiscard]] const DgtBoardState& state() const { return state_; }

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
        }
    }

    QByteArray buffer_;
    DgtBoardState state_;
    bool hasDump_ = false;
};

} // namespace dgt
} // namespace zelyrachess::hardware
