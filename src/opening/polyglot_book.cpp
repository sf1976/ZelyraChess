#include "opening/polyglot_book.h"

#include "core/notation/pgn.h"
#include "opening/polyglot_random.h"
#include "opening/book_workspace.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <unordered_map>
#include <unistd.h>

namespace zelyrachess::opening {
namespace {

void setError(PolyglotError* error, std::string message) {
    if (error) error->message = std::move(message);
}

std::array<std::string_view, 6> fenFields(std::string_view fen, bool& ok) {
    std::array<std::string_view, 6> result{};
    std::size_t count = 0;
    while (!fen.empty()) {
        while (!fen.empty() && fen.front() == ' ') fen.remove_prefix(1);
        if (fen.empty()) break;
        const auto end = fen.find(' ');
        if (count < result.size()) result[count] = fen.substr(0, end);
        ++count;
        if (end == std::string_view::npos) { fen = {}; break; }
        fen.remove_prefix(end + 1);
    }
    ok = count == 6;
    return result;
}

int pieceKind(char piece) {
    const bool white = piece >= 'A' && piece <= 'Z';
    switch (piece >= 'a' && piece <= 'z' ? piece - ('a' - 'A') : piece) {
    case 'P': return white ? 1 : 0;
    case 'N': return white ? 3 : 2;
    case 'B': return white ? 5 : 4;
    case 'R': return white ? 7 : 6;
    case 'Q': return white ? 9 : 8;
    case 'K': return white ? 11 : 10;
    default: return -1;
    }
}

std::uint64_t read64(const unsigned char* p) {
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | p[i];
    return v;
}
std::uint32_t read32(const unsigned char* p) {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v = (v << 8) | p[i];
    return v;
}
std::uint16_t read16(const unsigned char* p) {
    return static_cast<std::uint16_t>((static_cast<unsigned>(p[0]) << 8) | p[1]);
}
bool writeAll(int fd, const unsigned char* data, std::size_t size) {
    std::size_t written = 0;
    while (written < size) {
        const auto count = ::write(fd, data + written, size - written);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
        written += static_cast<std::size_t>(count);
    }
    return true;
}

std::optional<std::uint16_t> encodeLegalMove(const chess::Position& position, const chess::Move& move) {
    if (position.isChess960() || !position.played(move)) return std::nullopt;
    int to = move.to;
    if (const auto rook = position.castlingRookFrom(move)) to = *rook;
    unsigned promotion = 0;
    switch (move.promotion) {
    case 0: break;
    case 'n': case 'N': promotion = 1; break;
    case 'b': case 'B': promotion = 2; break;
    case 'r': case 'R': promotion = 3; break;
    case 'q': case 'Q': promotion = 4; break;
    default: return std::nullopt;
    }
    return static_cast<std::uint16_t>((to % 8) | ((to / 8) << 3) |
        ((move.from % 8) << 6) | ((move.from / 8) << 9) | (promotion << 12));
}

} // namespace

std::optional<std::uint64_t> PolyglotBook::hash(const chess::Position& position,
                                                PolyglotError* error) {
    if (position.isChess960()) {
        setError(error, "standard Polyglot hashing does not represent Chess960 castling rights");
        return std::nullopt;
    }
    const auto fen = position.toFen();
    bool fieldsOk = false;
    const auto fields = fenFields(fen, fieldsOk);
    if (!fieldsOk) { setError(error, "position FEN has an unexpected field count"); return std::nullopt; }
    std::uint64_t key = 0;
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char piece = position.at(file, rank);
            if (piece == 0) continue;
            const int kind = pieceKind(piece);
            if (kind < 0) { setError(error, "position contains an unsupported piece"); return std::nullopt; }
            key ^= detail::kPolyglotRandom[static_cast<std::size_t>(64 * kind + 8 * rank + file)];
        }
    }
    const auto rights = fields[2];
    const auto has = [rights](char flag) { return rights.find(flag) != std::string_view::npos; };
    if (has('K')) key ^= detail::kPolyglotRandom[768];
    if (has('Q')) key ^= detail::kPolyglotRandom[769];
    if (has('k')) key ^= detail::kPolyglotRandom[770];
    if (has('q')) key ^= detail::kPolyglotRandom[771];

    const auto ep = fields[3];
    if (ep.size() == 2 && ep[0] >= 'a' && ep[0] <= 'h' && ep[1] >= '1' && ep[1] <= '8') {
        const int file = ep[0] - 'a';
        const int targetRank = ep[1] - '1';
        const int pawnRank = targetRank + (position.sideToMove() == 'w' ? -1 : 1);
        const char pawn = position.sideToMove() == 'w' ? 'P' : 'p';
        if ((file > 0 && position.at(file - 1, pawnRank) == pawn) ||
            (file < 7 && position.at(file + 1, pawnRank) == pawn)) {
            key ^= detail::kPolyglotRandom[772 + static_cast<std::size_t>(file)];
        }
    }
    if (position.sideToMove() == 'w') key ^= detail::kPolyglotRandom[780];
    return key;
}

std::optional<std::uint16_t> PolyglotBook::encodeMove(const chess::Position& position,
                                                       const chess::Move& move) {
    return encodeLegalMove(position, move);
}

std::optional<PolyglotBook> PolyglotBook::load(const std::filesystem::path& path,
                                               PolyglotError* error, std::uint64_t maximumBytes) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec) {
        setError(error, "Polyglot book must be a regular file"); return std::nullopt;
    }
    const auto bytes = std::filesystem::file_size(path, ec);
    if (ec) { setError(error, "cannot read Polyglot book size: " + ec.message()); return std::nullopt; }
    if (bytes % 16 != 0) { setError(error, "Polyglot book length is not a multiple of 16 bytes"); return std::nullopt; }
    if (bytes > std::min(maximumBytes, kMaxBytes)) { setError(error, "Polyglot book exceeds the configured size limit"); return std::nullopt; }
    std::ifstream in(path, std::ios::binary);
    if (!in) { setError(error, "cannot open Polyglot book"); return std::nullopt; }
    PolyglotBook book;
    book.entries_.reserve(static_cast<std::size_t>(bytes / 16));
    std::array<unsigned char, 16> raw{};
    std::uint64_t previous = 0;
    bool first = true;
    for (std::uint64_t index = 0; index < bytes / raw.size(); ++index) {
        if (!in.read(reinterpret_cast<char*>(raw.data()), static_cast<std::streamsize>(raw.size()))) {
            setError(error, "Polyglot book changed or could not be read"); return std::nullopt;
        }
        PolyglotEntry entry{read64(raw.data()), read16(raw.data() + 8),
            read16(raw.data() + 10), read32(raw.data() + 12)};
        if (!first && entry.key < previous) {
            setError(error, "Polyglot entries are not sorted by key"); return std::nullopt;
        }
        if ((entry.move & 0x8000U) != 0 || ((entry.move >> 12) & 7U) > 4) {
            setError(error, "Polyglot entry contains an invalid move encoding"); return std::nullopt;
        }
        first = false; previous = entry.key;
        book.entries_.push_back(entry);
    }
    if (in.peek() != std::char_traits<char>::eof() || in.bad()) {
        setError(error, "Polyglot book changed or could not be read"); return std::nullopt;
    }
    return book;
}

bool PolyglotBook::write(const std::filesystem::path& path,
                         std::span<const PolyglotEntry> entries, PolyglotError* error) {
    if (entries.size() > kMaxBytes / 16) { setError(error, "too many entries for the configured Polyglot size limit"); return false; }
    std::vector<PolyglotEntry> sorted(entries.begin(), entries.end());
    std::stable_sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.key < b.key; });
    for (const auto& entry : sorted) {
        if ((entry.move & 0x8000U) != 0 || ((entry.move >> 12) & 7U) > 4) {
            setError(error, "cannot write invalid Polyglot move encoding"); return false;
        }
    }
    auto temporary = path.string() + ".tmp.XXXXXX";
    std::vector<char> templatePath(temporary.begin(), temporary.end());
    templatePath.push_back('\0');
    const int fd = ::mkstemp(templatePath.data());
    if (fd < 0) { setError(error, "cannot create private temporary Polyglot book: " + std::string(std::strerror(errno))); return false; }
    const std::string temporaryPath(templatePath.data());
    bool success = true;
    for (const auto& entry : sorted) {
        std::array<unsigned char, 16> raw{};
        for (int i = 0; i < 8; ++i) raw[static_cast<std::size_t>(i)] = static_cast<unsigned char>(entry.key >> (56 - i * 8));
        raw[8] = static_cast<unsigned char>(entry.move >> 8); raw[9] = static_cast<unsigned char>(entry.move);
        raw[10] = static_cast<unsigned char>(entry.weight >> 8); raw[11] = static_cast<unsigned char>(entry.weight);
        for (int i = 0; i < 4; ++i) raw[static_cast<std::size_t>(12 + i)] = static_cast<unsigned char>(entry.learn >> (24 - i * 8));
        if (!writeAll(fd, raw.data(), raw.size())) { success = false; break; }
    }
    if (success && ::fsync(fd) != 0) success = false;
    const int writeError = success ? 0 : errno;
    const bool closeFailed = ::close(fd) != 0;
    if (!success || closeFailed) {
        const int savedError = closeFailed ? errno : writeError;
        ::unlink(temporaryPath.c_str());
        setError(error, "failed while writing temporary Polyglot book: " + std::string(std::strerror(savedError)));
        return false;
    }
    if (::rename(temporaryPath.c_str(), path.c_str()) != 0) {
        const auto renameError = errno;
        ::unlink(temporaryPath.c_str());
        setError(error, "cannot atomically replace Polyglot book: " + std::string(std::strerror(renameError)));
        return false;
    }
    return true;
}

std::span<const PolyglotEntry> PolyglotBook::lookup(std::uint64_t key) const {
    return entriesAt(entries_, key);
}

std::vector<std::pair<chess::Move, PolyglotEntry>> PolyglotBook::legalMoves(
    const chess::Position& position) const {
    const auto key = hash(position);
    if (!key) return {};
    std::unordered_map<std::uint16_t, chess::Move> legalByEncoding;
    for (const auto& move : position.legalMoves()) {
        if (const auto encoded = encodeLegalMove(position, move)) {
            legalByEncoding.emplace(*encoded, move);
            // Earlier releases wrote king-to-destination encodings for standard castling.
            legalByEncoding.emplace(static_cast<std::uint16_t>((*encoded & ~63U) | unsigned(move.to)), move);
        }
    }
    std::vector<std::pair<chess::Move, PolyglotEntry>> result;
    for (const auto& entry : lookup(*key)) {
        const auto move = legalByEncoding.find(entry.move);
        if (move != legalByEncoding.end()) result.emplace_back(move->second, entry);
    }
    return result;
}

void OpeningMoveStatistics::add(GameOutcome outcome) {
    ++games;
    switch (outcome) {
    case GameOutcome::WhiteWin: ++wins; break;
    case GameOutcome::BlackWin: ++losses; break;
    case GameOutcome::Draw: ++draws; break;
    case GameOutcome::Unknown: ++unknown; break;
    }
}

double OpeningMoveStatistics::scorePercent() const {
    const auto decided = wins + draws + losses;
    return decided == 0 ? 0.0 : 100.0 * (static_cast<double>(wins) + 0.5 * static_cast<double>(draws)) /
        static_cast<double>(decided);
}

void OpeningTree::addGame(const chess::Position& initial, std::span<const chess::Move> moves,
                          GameOutcome outcome) {
    std::vector<chess::Position> positions;
    positions.reserve(moves.size());
    auto position = initial;
    for (const auto& move : moves) {
        const auto next = position.played(move);
        if (!next) return;
        positions.push_back(position);
        position = *next;
    }
    for (std::size_t ply = 0; ply < moves.size(); ++ply) {
        position = positions[ply];
        const auto& move = moves[ply];
        const auto key = position.repetitionKey();
        auto node = std::find_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
            return n.position.repetitionKey() == key;
        });
        if (node == nodes_.end()) { nodes_.push_back(Node{position, {}}); node = std::prev(nodes_.end()); }
        auto stat = std::find_if(node->moves.begin(), node->moves.end(), [&](const MoveStat& s) { return s.move == move; });
        if (stat == node->moves.end()) { node->moves.push_back(MoveStat{move, {}}); stat = std::prev(node->moves.end()); }
        auto perspective = outcome;
        if (position.sideToMove() == 'b') {
            if (perspective == GameOutcome::WhiteWin) perspective = GameOutcome::BlackWin;
            else if (perspective == GameOutcome::BlackWin) perspective = GameOutcome::WhiteWin;
        }
        stat->stats.add(perspective);
    }
}

bool OpeningTree::addPgn(std::string_view pgn, std::string* error) {
    const auto parsed = notation::parsePgn(pgn);
    if (!parsed) {
        if (error) *error = parsed.error ? parsed.error->message : "PGN could not be parsed";
        return false;
    }
    if (parsed.game->initialPosition.isChess960()) {
        if (error) *error = "Chess960 PGN cannot be added to the standard opening tree";
        return false;
    }
    std::vector<chess::Move> moves;
    moves.reserve(parsed.game->mainline.plies.size());
    for (const auto& ply : parsed.game->mainline.plies) moves.push_back(ply.move);
    GameOutcome outcome = GameOutcome::Unknown;
    if (parsed.game->result == "1-0") outcome = GameOutcome::WhiteWin;
    else if (parsed.game->result == "0-1") outcome = GameOutcome::BlackWin;
    else if (parsed.game->result == "1/2-1/2") outcome = GameOutcome::Draw;
    addGame(parsed.game->initialPosition, moves, outcome);
    return true;
}

std::vector<std::pair<chess::Move, OpeningMoveStatistics>> OpeningTree::moves(
    const chess::Position& position) const {
    const auto key = position.repetitionKey();
    const auto node = std::find_if(nodes_.begin(), nodes_.end(), [&](const Node& n) {
        return n.position.repetitionKey() == key;
    });
    std::vector<std::pair<chess::Move, OpeningMoveStatistics>> result;
    if (node != nodes_.end()) for (const auto& move : node->moves) result.emplace_back(move.move, move.stats);
    std::stable_sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        if (a.second.games != b.second.games) return a.second.games > b.second.games;
        return a.second.scorePercent() > b.second.scorePercent();
    });
    return result;
}

} // namespace zelyrachess::opening
