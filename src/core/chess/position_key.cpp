#include "core/chess/position_key.h"

#include <array>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string_view>

namespace zelyrachess::chess {
namespace {

constexpr std::uint64_t splitmix64(std::uint64_t& state) {
    std::uint64_t value = (state += 0x9e3779b97f4a7c15ULL);
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}

struct ZobristTable {
    std::array<std::array<std::uint64_t, 64>, 12> piece{};
    std::uint64_t blackToMove = 0;
    std::array<std::uint64_t, 128> castling{};
    std::array<std::uint64_t, 64> enPassant{};
    std::uint64_t chess960 = 0;

    ZobristTable() {
        std::uint64_t state = 0x5a656c7972614368ULL;
        for (auto& pieceKeys : piece) for (auto& key : pieceKeys) key = splitmix64(state);
        blackToMove = splitmix64(state);
        for (auto& key : castling) key = splitmix64(state);
        for (auto& key : enPassant) key = splitmix64(state);
        chess960 = splitmix64(state);
    }
};

const ZobristTable& table() {
    static const ZobristTable instance;
    return instance;
}

int pieceIndex(char piece) {
    constexpr std::string_view order = "pnbrqkPNBRQK";
    const auto index = order.find(piece);
    return index == std::string_view::npos ? -1 : static_cast<int>(index);
}

std::array<std::string_view, 5> splitFen(std::string_view fen, bool& ok) {
    std::array<std::string_view, 5> fields{};
    std::size_t count = 0;
    while (!fen.empty()) {
        while (!fen.empty() && std::isspace(static_cast<unsigned char>(fen.front()))) fen.remove_prefix(1);
        if (fen.empty()) break;
        const auto end = fen.find_first_of(" \t\r\n");
        if (count == fields.size()) { ok = false; return fields; }
        fields[count++] = fen.substr(0, end);
        if (end == std::string_view::npos) break;
        fen.remove_prefix(end);
    }
    ok = count == 4 || (count == 5 && fields[4] == "chess960");
    return fields;
}

} // namespace

std::optional<PositionKey> makePositionKey(const Position& position) {
    PositionKey result;
    result.canonical = position.repetitionKey();
    bool valid = false;
    const auto fields = splitFen(result.canonical, valid);
    if (!valid) return std::nullopt;

    const auto& keys = table();
    std::uint64_t hash = 0;
    int rank = 7;
    int file = 0;
    for (const char token : fields[0]) {
        if (token == '/') {
            if (file != 8 || rank == 0) return std::nullopt;
            --rank;
            file = 0;
            continue;
        }
        if (token >= '1' && token <= '8') {
            file += token - '0';
            if (file > 8) return std::nullopt;
            continue;
        }
        const int index = pieceIndex(token);
        if (index < 0 || file >= 8 || rank < 0) return std::nullopt;
        hash ^= keys.piece[static_cast<std::size_t>(index)][static_cast<std::size_t>(rank * 8 + file)];
        ++file;
    }
    if (rank != 0 || file != 8) return std::nullopt;

    if (fields[1] == "b") hash ^= keys.blackToMove;
    for (const unsigned char right : fields[2]) {
        if (right == '-') break;
        if (right >= keys.castling.size()) return std::nullopt;
        hash ^= keys.castling[right];
    }
    if (fields[3] != "-") {
        if (fields[3].size() != 2 || fields[3][0] < 'a' || fields[3][0] > 'h' ||
            fields[3][1] < '1' || fields[3][1] > '8') return std::nullopt;
        const auto square = static_cast<std::size_t>((fields[3][1] - '1') * 8 + fields[3][0] - 'a');
        hash ^= keys.enPassant[square];
    }
    if (position.isChess960()) hash ^= keys.chess960;
    result.zobrist = hash;

    std::string castling(fields[2]);
    std::sort(castling.begin(), castling.end());
    result.canonical = std::string(fields[0]) + " " + std::string(fields[1]) + " " + castling + " " +
                       std::string(fields[3]);
    if (position.isChess960()) result.canonical += " chess960";
    return result;
}

std::string MaterialSignature::toString() const {
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(pieces.size());
    for (const auto count : pieces) {
        result.push_back(hex[count >> 4]);
        result.push_back(hex[count & 0x0f]);
    }
    return result;
}

MaterialSignature materialSignature(const Position& position) {
    MaterialSignature signature;
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char piece = position.at(file, rank);
            const int index = pieceIndex(piece);
            if (index >= 0 && signature.pieces[static_cast<std::size_t>(index)] < 64)
                ++signature.pieces[static_cast<std::size_t>(index)];
        }
    }
    return signature;
}

} // namespace zelyrachess::chess
