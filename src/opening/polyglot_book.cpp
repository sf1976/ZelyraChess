#include "opening/polyglot_book.h"

#include "core/notation/pgn.h"
#include "opening/polyglot_random.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <limits>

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
void put16(std::ostream& out, std::uint16_t v) {
    out.put(static_cast<char>(v >> 8)); out.put(static_cast<char>(v));
}
void put32(std::ostream& out, std::uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8) out.put(static_cast<char>(v >> shift));
}
void put64(std::ostream& out, std::uint64_t v) {
    for (int shift = 56; shift >= 0; shift -= 8) out.put(static_cast<char>(v >> shift));
}

std::optional<std::uint16_t> encodeLegalMove(const chess::Position& position, const chess::Move& move) {
    if (position.isChess960() || !position.played(move)) return std::nullopt;
    int to = move.to;
    if (move.castle) {
        const auto rook = position.castlingRookFrom(move);
        if (!rook) return std::nullopt;
        to = *rook;
    }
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

std::optional<chess::Move> decodeMove(std::uint16_t raw, const chess::Position& position) {
    if (raw == 0) return std::nullopt;
    const int to = ((raw >> 3) & 7) * 8 + (raw & 7);
    const int from = ((raw >> 9) & 7) * 8 + ((raw >> 6) & 7);
    const unsigned promotionCode = (raw >> 12) & 7;
    if (promotionCode > 4) return std::nullopt;
    constexpr std::array<char, 5> promotions{0, 'n', 'b', 'r', 'q'};
    const char promotion = promotions[promotionCode];
    for (const auto& move : position.legalMoves()) {
        if (move.from != from || move.promotion != promotion) continue;
        if (move.castle) {
            if (const auto rook = position.castlingRookFrom(move); rook && *rook == to) return move;
        } else if (move.to == to) {
            return move;
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<std::uint64_t> PolyglotBook::hash(const chess::Position& position,
                                                PolyglotError* error) {
    if (position.isChess960()) {
        setError(error, "standard Polyglot hashing does not represent Chess960 castling rights");
        return std::nullopt;
    }
    bool fieldsOk = false;
    const auto fields = fenFields(position.toFen(), fieldsOk);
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
                                               PolyglotError* error) {
    std::error_code ec;
    const auto bytes = std::filesystem::file_size(path, ec);
    if (ec) { setError(error, "cannot read Polyglot book size: " + ec.message()); return std::nullopt; }
    if (bytes % 16 != 0) { setError(error, "Polyglot book length is not a multiple of 16 bytes"); return std::nullopt; }
    if (bytes > kMaxBytes) { setError(error, "Polyglot book exceeds the 512 MiB safety limit"); return std::nullopt; }
    std::ifstream in(path, std::ios::binary);
    if (!in) { setError(error, "cannot open Polyglot book"); return std::nullopt; }
    PolyglotBook book;
    book.entries_.reserve(static_cast<std::size_t>(bytes / 16));
    std::array<unsigned char, 16> raw{};
    std::uint64_t previous = 0;
    bool first = true;
    while (in.read(reinterpret_cast<char*>(raw.data()), static_cast<std::streamsize>(raw.size()))) {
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
    if (!in.eof()) { setError(error, "I/O error while reading Polyglot book"); return std::nullopt; }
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
    auto temporary = path; temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) { setError(error, "cannot create temporary Polyglot book"); return false; }
        for (const auto& entry : sorted) {
            put64(out, entry.key); put16(out, entry.move); put16(out, entry.weight); put32(out, entry.learn);
        }
        out.flush();
        if (!out) { setError(error, "failed while writing temporary Polyglot book"); out.close(); std::filesystem::remove(temporary); return false; }
    }
    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::filesystem::remove(temporary);
        setError(error, "cannot atomically replace Polyglot book: " + ec.message());
        return false;
    }
    return true;
}

std::span<const PolyglotEntry> PolyglotBook::lookup(std::uint64_t key) const {
    const auto begin = std::lower_bound(entries_.begin(), entries_.end(), key,
        [](const PolyglotEntry& entry, std::uint64_t value) { return entry.key < value; });
    const auto end = std::upper_bound(begin, entries_.end(), key,
        [](std::uint64_t value, const PolyglotEntry& entry) { return value < entry.key; });
    return {begin, end};
}

std::vector<std::pair<chess::Move, PolyglotEntry>> PolyglotBook::legalMoves(
    const chess::Position& position) const {
    const auto key = hash(position);
    if (!key) return {};
    std::vector<std::pair<chess::Move, PolyglotEntry>> result;
    for (const auto& entry : lookup(*key)) {
        const auto move = decodeMove(entry.move, position);
        if (move) result.emplace_back(*move, entry);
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
