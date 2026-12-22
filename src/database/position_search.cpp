#include "database/position_search.h"

#include "core/chess/position.h"
#include "core/notation/pgn.h"
#include "core/notation/uci.h"
#include "database/game_search.h"
#include "database/position_index_internal.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <charconv>
#include <exception>
#include <deque>
#include <limits>
#include <string_view>
#include <utility>

namespace zelyrachess::database {
namespace {

class Statement final {
public:
    Statement(sqlite3* db, const std::string& sql) : db_(db) {
        code_ = sqlite3_prepare_v3(db, sql.c_str(), static_cast<int>(sql.size()),
                                   SQLITE_PREPARE_PERSISTENT, &statement_, nullptr);
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    [[nodiscard]] bool ready() const { return code_ == SQLITE_OK && statement_; }
    [[nodiscard]] sqlite3_stmt* get() const { return statement_; }
    [[nodiscard]] DatabaseError error(std::string action) const {
        action += ": ";
        action += db_ ? sqlite3_errmsg(db_) : "SQLite operation failed";
        return {ErrorCode::Sqlite, db_ ? sqlite3_errcode(db_) : SQLITE_ERROR, std::move(action)};
    }
    void reset() { sqlite3_reset(statement_); sqlite3_clear_bindings(statement_); }
private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* statement_ = nullptr;
    int code_ = SQLITE_ERROR;
};

std::optional<DatabaseError> execute(sqlite3* db, const char* sql) {
    char* message = nullptr;
    const int code = sqlite3_exec(db, sql, nullptr, nullptr, &message);
    if (code == SQLITE_OK) return std::nullopt;
    std::string detail = message ? message : sqlite3_errmsg(db);
    sqlite3_free(message);
    return DatabaseError{ErrorCode::Sqlite, code, std::move(detail)};
}

bool bindText(Statement& statement, int index, std::string_view text) {
    return sqlite3_bind_text64(statement.get(), index, text.data(), text.size(), SQLITE_TRANSIENT, SQLITE_UTF8) == SQLITE_OK;
}

std::string columnText(sqlite3_stmt* statement, int column) {
    const auto* text = sqlite3_column_text(statement, column);
    const int size = sqlite3_column_bytes(statement, column);
    if (!text || size <= 0) return {};
    return {reinterpret_cast<const char*>(text), static_cast<std::size_t>(size)};
}

std::optional<std::string> optionalText(sqlite3_stmt* statement, int column) {
    if (sqlite3_column_type(statement, column) == SQLITE_NULL) return std::nullopt;
    return columnText(statement, column);
}

bool bindPagination(Statement& statement, int index, std::size_t limit, std::size_t offset) {
    return sqlite3_bind_int64(statement.get(), index, static_cast<sqlite3_int64>(limit)) == SQLITE_OK &&
           sqlite3_bind_int64(statement.get(), index + 1, static_cast<sqlite3_int64>(offset)) == SQLITE_OK;
}

bool validPagination(std::size_t limit, std::size_t offset) {
    return limit > 0 && limit <= 10'000 && offset <= static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());
}

std::optional<std::string> validateMaterial(const MaterialSearchOptions& options) {
    if (!validPagination(options.limit, options.offset)) return "Search limit or offset is outside supported bounds.";
    bool hasFilter = options.exactSignature.has_value();
    if (options.exactSignature) {
        if (options.exactSignature->size() != 24 ||
            !std::all_of(options.exactSignature->begin(), options.exactSignature->end(), [](unsigned char ch) { return std::isxdigit(ch); }))
            return "Exact material signature must be 24 hexadecimal characters.";
    }
    for (std::size_t i = 0; i < options.minimum.size(); ++i) {
        const auto min = options.minimum[i];
        const auto max = options.maximum[i];
        if (min || max) hasFilter = true;
        if ((min && *min > 64) || (max && *max > 64) || (min && max && *min > *max))
            return "Material counts must be ordered values between 0 and 64.";
    }
    if (!hasFilter) return "At least one material filter is required.";
    return std::nullopt;
}

std::string bytePair(std::uint8_t value) {
    static constexpr char hex[] = "0123456789abcdef";
    return {hex[value >> 4], hex[value & 0x0f]};
}

std::string buildMaterialWhere(const MaterialSearchOptions& options, std::vector<std::string>& values) {
    std::string where = " WHERE 1=1";
    if (options.exactSignature) {
        where += " AND gp.material_signature=?";
        auto signature = *options.exactSignature;
        std::transform(signature.begin(), signature.end(), signature.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        values.push_back(std::move(signature));
    }
    for (std::size_t i = 0; i < options.minimum.size(); ++i) {
        const auto offset = static_cast<int>(i * 2 + 1);
        if (options.minimum[i]) {
            where += " AND substr(gp.material_signature," + std::to_string(offset) + ",2)>=?";
            values.push_back(bytePair(*options.minimum[i]));
        }
        if (options.maximum[i]) {
            where += " AND substr(gp.material_signature," + std::to_string(offset) + ",2)<=?";
            values.push_back(bytePair(*options.maximum[i]));
        }
    }
    return where;
}

std::optional<DatabaseError> bindStrings(Statement& statement, const std::vector<std::string>& values) {
    int index = 1;
    for (const auto& value : values) {
        if (!bindText(statement, index++, value)) return statement.error("Could not bind position search filter");
    }
    return std::nullopt;
}

void readPositionRows(PositionSearchReport& report, Statement& statement) {
    while (true) {
        const int code = sqlite3_step(statement.get());
        if (code == SQLITE_DONE) return;
        if (code != SQLITE_ROW) {
            report.error = statement.error("Could not read position matches");
            report.games.clear();
            return;
        }
        PositionMatch match;
        match.gameId = sqlite3_column_int64(statement.get(), 0);
        match.playedOn = optionalText(statement.get(), 1);
        match.white = optionalText(statement.get(), 2);
        match.black = optionalText(statement.get(), 3);
        if (sqlite3_column_type(statement.get(), 4) != SQLITE_NULL) match.whiteElo = sqlite3_column_int(statement.get(), 4);
        if (sqlite3_column_type(statement.get(), 5) != SQLITE_NULL) match.blackElo = sqlite3_column_int(statement.get(), 5);
        match.eco = optionalText(statement.get(), 6);
        match.event = optionalText(statement.get(), 7);
        match.round = optionalText(statement.get(), 8);
        match.result = columnText(statement.get(), 9);
        match.firstPly = static_cast<std::size_t>(sqlite3_column_int64(statement.get(), 10));
        report.games.push_back(std::move(match));
    }
}

std::string matchSelect(std::string_view where) {
    return "SELECT g.id,g.played_on,wp.name,bp.name,g.white_elo,g.black_elo,g.eco,e.name,g.round,g.result,MIN(gp.first_ply) "
           "FROM game_positions gp JOIN games g ON g.id=gp.game_id "
           "LEFT JOIN players wp ON wp.id=g.white_player_id LEFT JOIN players bp ON bp.id=g.black_player_id "
           "LEFT JOIN events e ON e.id=g.event_id" + std::string(where) +
           " GROUP BY g.id ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC LIMIT ? OFFSET ?";
}

std::string exactPositionSelect(std::string_view where) {
    return "WITH page AS MATERIALIZED (SELECT gp.game_id,gp.first_ply FROM game_positions gp "
           "JOIN games g ON g.id=gp.game_id" + std::string(where) +
           " ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC LIMIT ? OFFSET ?) "
           "SELECT g.id,g.played_on,wp.name,bp.name,g.white_elo,g.black_elo,g.eco,e.name,g.round,g.result,page.first_ply "
           "FROM page JOIN games g ON g.id=page.game_id "
           "LEFT JOIN players wp ON wp.id=g.white_player_id LEFT JOIN players bp ON bp.id=g.black_player_id "
           "LEFT JOIN events e ON e.id=g.event_id "
           "ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC";
}

bool insertPosition(Statement& statement, std::int64_t gameId, const chess::PositionKey& key,
                    const chess::MaterialSignature& material, std::size_t ply) {
    const auto hash = detail::positionHashHex(key.zobrist);
    if (sqlite3_bind_int64(statement.get(), 1, gameId) != SQLITE_OK || !bindText(statement, 2, hash) ||
        !bindText(statement, 3, key.canonical) || !bindText(statement, 4, material.toString()) ||
        sqlite3_bind_int64(statement.get(), 5, static_cast<sqlite3_int64>(ply)) != SQLITE_OK) return false;
    const int code = sqlite3_step(statement.get());
    statement.reset();
    return code == SQLITE_DONE;
}

} // namespace

namespace detail {

std::string positionHashHex(std::uint64_t hash) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string result(16, '0');
    for (std::size_t i = 0; i < result.size(); ++i) {
        result[result.size() - i - 1] = digits[hash & 0x0f];
        hash >>= 4;
    }
    return result;
}

bool visitGamePositions(const notation::PgnGame& game, const PositionVisitor& visitor, std::string& error) {
    const auto visit = [&](const chess::Position& position, std::size_t ply) {
        const auto key = chess::makePositionKey(position);
        if (!key) { error = "Could not make a canonical position key."; return false; }
        return visitor(*key, chess::materialSignature(position), ply);
    };
    if (!visit(game.initialPosition, 0)) return false;
    std::function<bool(const notation::PgnLine&, chess::Position, std::size_t)> visitLine;
    visitLine = [&](const notation::PgnLine& line, chess::Position position, std::size_t ply) {
        for (const auto& pgnPly : line.plies) {
            for (const auto& variation : pgnPly.variations)
                if (!visitLine(variation, position, ply)) return false;
            const auto next = position.played(pgnPly.move);
            if (!next) { error = "PGN game tree contains an illegal move while indexing positions."; return false; }
            ++ply;
            if (!visit(*next, ply)) return false;
            position = *next;
        }
        return true;
    };
    return visitLine(game.mainline, game.initialPosition, 0);
}

} // namespace detail

PositionIndexReport Database::rebuildPositionIndex(const PositionIndexOptions& options) {
    PositionIndexReport report;
    if (!handle_) { report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."}; return report; }
    if (options.batchSize == 0 || options.batchSize > 1000) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Position-index batch size must be between 1 and 1000."};
        return report;
    }

    Statement pending(handle_, "SELECT game_id FROM pending_position_index ORDER BY game_id LIMIT ?1");
    Statement readGame(handle_, "SELECT pgn FROM games WHERE id=?1");
    Statement insert(handle_, "INSERT OR IGNORE INTO game_positions(game_id,position_hash,position_key,material_signature,first_ply) VALUES (?1,?2,?3,?4,?5)");
    Statement finishBatch(handle_, "DELETE FROM pending_position_index WHERE game_id<=?1");
    for (const auto* statement : {&pending, &readGame, &insert, &finishBatch}) {
        if (!statement->ready()) { report.error = statement->error("Could not prepare position index"); return report; }
    }

    std::vector<std::int64_t> ids;
    ids.reserve(options.batchSize);
    const auto rollback = [&] { (void)execute(handle_, "ROLLBACK"); };
    while (true) {
        // Select under the same lock used to write the index. A concurrent
        // writer cannot change or remove these PGNs before the batch commits.
        if (const auto failure = execute(handle_, "BEGIN IMMEDIATE")) { report.error = failure; return report; }
        if (sqlite3_bind_int64(pending.get(), 1, static_cast<sqlite3_int64>(options.batchSize)) != SQLITE_OK) {
            report.error = pending.error("Could not bind the position-index batch size");
            rollback();
            return report;
        }
        ids.clear();
        while (true) {
            const int code = sqlite3_step(pending.get());
            if (code == SQLITE_DONE) break;
            if (code != SQLITE_ROW) {
                report.error = pending.error("Could not enumerate unindexed games");
                pending.reset();
                rollback();
                return report;
            }
            ids.push_back(sqlite3_column_int64(pending.get(), 0));
        }
        pending.reset();
        if (ids.empty()) { rollback(); break; }
        std::size_t rejected = 0;
        for (const auto gameId : ids) {
            if (options.shouldCancel) {
                bool cancel = false;
                try { cancel = options.shouldCancel(report.gamesScanned); }
                catch (...) { report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_ABORT, "Position-index cancellation callback threw an exception."}; rollback(); return report; }
                if (cancel) { report.cancelled = true; rollback(); return report; }
            }
            ++report.gamesScanned;
            readGame.reset();
            if (sqlite3_bind_int64(readGame.get(), 1, gameId) != SQLITE_OK || sqlite3_step(readGame.get()) != SQLITE_ROW) {
                report.error = readGame.error("Could not read PGN for position indexing"); rollback(); return report;
            }
            const auto pgn = columnText(readGame.get(), 0);
            readGame.reset();
            const auto parsed = notation::parsePgn(pgn);
            if (!parsed.game) { ++rejected; continue; }
            std::string indexError;
            const bool indexed = detail::visitGamePositions(*parsed.game, [&](const chess::PositionKey& key,
                const chess::MaterialSignature& material, std::size_t ply) {
                return insertPosition(insert, gameId, key, material, ply);
            }, indexError);
            if (!indexed) {
                report.error = indexError.empty() ? insert.error("Could not store position index row")
                    : DatabaseError{ErrorCode::Sqlite, SQLITE_CORRUPT, std::move(indexError)};
                rollback();
                return report;
            }
        }
        if (sqlite3_bind_int64(finishBatch.get(), 1, ids.back()) != SQLITE_OK ||
            sqlite3_step(finishBatch.get()) != SQLITE_DONE) {
            report.error = finishBatch.error("Could not finish the position-index batch");
            finishBatch.reset();
            rollback();
            return report;
        }
        finishBatch.reset();
        if (const auto failure = execute(handle_, "COMMIT")) { report.error = failure; rollback(); return report; }
        report.gamesIndexed += ids.size() - rejected;
        report.gamesRejected += rejected;
    }
    return report;
}

PositionSearchReport Database::searchPosition(const PositionSearchOptions& options) const {
    PositionSearchReport report;
    if (!handle_) { report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."}; return report; }
    if (!validPagination(options.limit, options.offset) || options.fen.empty() || options.fen.size() > chess::kMaxFenBytes) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Position FEN or page limits are invalid."}; return report;
    }
    const auto position = chess::Position::fromValidatedFen(options.fen, options.chess960);
    const auto key = position ? chess::makePositionKey(*position) : std::nullopt;
    if (!key) { report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Position FEN is invalid."}; return report; }
    const auto hash = detail::positionHashHex(key->zobrist);
    const std::string where = " WHERE gp.position_hash=?1 AND gp.position_key=?2";
    // The primary key (game_id, position_hash, position_key) guarantees at most one exact
    // position row per game, so COUNT(*) avoids a redundant distinct aggregation.
    Statement count(handle_, "SELECT count(*) FROM game_positions gp" + where);
    Statement query(handle_, exactPositionSelect(where));
    if (!count.ready() || !query.ready()) { report.error = !count.ready() ? count.error("Could not prepare position count") : query.error("Could not prepare position query"); return report; }
    if (!bindText(count, 1, hash) || !bindText(count, 2, key->canonical) || sqlite3_step(count.get()) != SQLITE_ROW) {
        report.error = count.error("Could not count matching positions"); return report;
    }
    report.totalMatches = sqlite3_column_int64(count.get(), 0);
    if (!bindText(query, 1, hash) || !bindText(query, 2, key->canonical) ||
        !bindPagination(query, 3, options.limit, options.offset)) { report.error = query.error("Could not bind position query"); return report; }
    readPositionRows(report, query);
    return report;
}

PositionSearchReport Database::searchMaterial(const MaterialSearchOptions& options) const {
    PositionSearchReport report;
    if (!handle_) { report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."}; return report; }
    if (const auto invalid = validateMaterial(options)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid}; return report;
    }
    std::vector<std::string> values;
    const auto where = buildMaterialWhere(options, values);
    Statement count(handle_, "SELECT count(DISTINCT gp.game_id) FROM game_positions gp" + where);
    Statement query(handle_, matchSelect(where));
    if (!count.ready() || !query.ready()) { report.error = !count.ready() ? count.error("Could not prepare material count") : query.error("Could not prepare material search"); return report; }
    if (const auto failure = bindStrings(count, values)) { report.error = failure; return report; }
    if (sqlite3_step(count.get()) != SQLITE_ROW) { report.error = count.error("Could not count material matches"); return report; }
    report.totalMatches = sqlite3_column_int64(count.get(), 0);
    if (const auto failure = bindStrings(query, values)) { report.error = failure; return report; }
    const int paginationIndex = static_cast<int>(values.size()) + 1;
    if (!bindPagination(query, paginationIndex, options.limit, options.offset)) { report.error = query.error("Could not bind material pagination"); return report; }
    readPositionRows(report, query);
    return report;
}

bool matchesEndgameType(const chess::Position& position, EndgameType type) {
    int wQ = 0, bQ = 0, wR = 0, bR = 0, wB = 0, bB = 0, wN = 0, bN = 0, wP = 0, bP = 0;
    int wBishopColor = -1, bBishopColor = -1;
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char piece = position.at(file, rank);
            const int sqColor = (file + rank) & 1;
            switch (piece) {
                case 'Q': ++wQ; break;
                case 'q': ++bQ; break;
                case 'R': ++wR; break;
                case 'r': ++bR; break;
                case 'B': ++wB; wBishopColor = sqColor; break;
                case 'b': ++bB; bBishopColor = sqColor; break;
                case 'N': ++wN; break;
                case 'n': ++bN; break;
                case 'P': ++wP; break;
                case 'p': ++bP; break;
                default: break;
            }
        }
    }
    const int totalQ = wQ + bQ;
    const int totalR = wR + bR;
    const int totalB = wB + bB;
    const int totalN = wN + bN;
    const int totalMinors = totalB + totalN;
    const int totalP = wP + bP;

    switch (type) {
        case EndgameType::PawnEndgame:
            return totalQ == 0 && totalR == 0 && totalMinors == 0 && totalP > 0;
        case EndgameType::RookEndgame:
            return totalQ == 0 && totalMinors == 0 && totalR > 0;
        case EndgameType::QueenEndgame:
            return totalR == 0 && totalMinors == 0 && totalQ > 0;
        case EndgameType::KnightEndgame:
            return totalQ == 0 && totalR == 0 && totalB == 0 && totalN > 0;
        case EndgameType::SameColoredBishops:
            return totalQ == 0 && totalR == 0 && totalN == 0 && wB == 1 && bB == 1 && wBishopColor == bBishopColor;
        case EndgameType::OppositeColoredBishops:
            return totalQ == 0 && totalR == 0 && totalN == 0 && wB == 1 && bB == 1 && wBishopColor != bBishopColor;
        case EndgameType::BishopVsKnight:
            return totalQ == 0 && totalR == 0 &&
                   ((wB > 0 && wN == 0 && bN > 0 && bB == 0) || (bB > 0 && bN == 0 && wN > 0 && wB == 0));
        case EndgameType::MinorPieceEndgame:
            return totalQ == 0 && totalR == 0 && totalMinors > 0;
        case EndgameType::RookAndMinor:
            return totalQ == 0 && totalR > 0 && totalMinors > 0;
        case EndgameType::QueenVsRook:
            return totalMinors == 0 &&
                   ((wQ > 0 && wR == 0 && bR > 0 && bQ == 0) || (bQ > 0 && bR == 0 && wR > 0 && wQ == 0));
    }
    return false;
}

PgnPatternReport searchPgnPatterns(const Database& database, const PgnPatternOptions& options,
                                  const std::atomic_bool& stop) {
    PgnPatternReport report;
    const auto invalid = [&](std::string message) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, std::move(message)};
        return report;
    };
    if (!validPagination(options.limit, options.offset)) return invalid("Position search page limits are invalid.");
    if (options.sideToMove && *options.sideToMove != 'w' && *options.sideToMove != 'b')
        return invalid("Select White, Black, or either side.");
    std::optional<chess::PositionKey> wantedPosition;
    std::optional<std::string> wantedPlacement;
    std::optional<std::string> wantedPawnStructure;
    std::optional<chess::MaterialSignature> wantedMaterial;
    std::vector<std::string> mirroredMoves;

    const auto fenPlacementOnly = [](const chess::Position& pos) {
        const auto full = pos.toFen();
        const auto sp = full.find(' ');
        return sp == std::string::npos ? full : full.substr(0, sp);
    };
    const auto pawnSignature = [](const chess::Position& pos) {
        std::string sig(64, '.');
        const auto full = pos.toFen();
        const auto sp = full.find(' ');
        const std::string_view board = sp == std::string_view::npos ? std::string_view(full) : std::string_view(full).substr(0, sp);
        std::size_t idx = 0;
        for (char ch : board) {
            if (ch == '/') continue;
            if (ch >= '1' && ch <= '8') { idx += static_cast<std::size_t>(ch - '0'); continue; }
            if (idx < 64 && (ch == 'P' || ch == 'p')) sig[idx] = ch;
            ++idx;
        }
        return sig;
    };
    const auto mirrorUciMove = [](const std::string& uci) {
        std::string m = uci;
        if (m.size() >= 4) {
            m[1] = static_cast<char>('1' + ('8' - m[1]));
            m[3] = static_cast<char>('1' + ('8' - m[3]));
        }
        return m;
    };
    const auto validUci = [](std::string_view move) {
        const auto square = [](char file, char rank) { return file >= 'a' && file <= 'h' && rank >= '1' && rank <= '8'; };
        return (move.size() == 4 || (move.size() == 5 && std::string_view("qrbn").contains(move[4]))) &&
            square(move[0], move[1]) && square(move[2], move[3]);
    };

    if (!options.followingMoves.empty() &&
        (options.followingMoves.size() > 32 || !std::ranges::all_of(options.followingMoves, validUci))) {
        return invalid("Following UCI moves must be 1 to 32 valid UCI moves.");
    }

    if (options.kind == PgnPatternKind::Moves || options.kind == PgnPatternKind::ColorIndependentMoves) {
        if (options.moves.empty() || options.moves.size() > 64 || !std::ranges::all_of(options.moves, validUci))
            return invalid("Enter 1 to 64 UCI moves, for example e2e4 e7e5.");
        if (options.kind == PgnPatternKind::ColorIndependentMoves) {
            mirroredMoves.reserve(options.moves.size());
            for (const auto& mv : options.moves) mirroredMoves.push_back(mirrorUciMove(mv));
        }
    } else if (options.kind != PgnPatternKind::EndgameType) {
        const auto position = chess::Position::fromValidatedFen(options.fen, options.chess960);
        if (!position) return invalid("The search FEN is invalid.");
        if (options.kind == PgnPatternKind::Position) {
            wantedPosition = chess::makePositionKey(*position);
            if (!wantedPosition) return invalid("Could not normalize the search position.");
        } else if (options.kind == PgnPatternKind::PlacementOnly) {
            wantedPlacement = fenPlacementOnly(*position);
        } else if (options.kind == PgnPatternKind::PawnStructure) {
            wantedPawnStructure = pawnSignature(*position);
        } else {
            wantedMaterial = chess::materialSignature(*position);
        }
    }

    using Moves = std::deque<std::string>;
    const auto matches = [&](const chess::Position& position, const Moves& moves) {
        if (options.sideToMove && position.sideToMove() != *options.sideToMove) return false;
        if (options.kind == PgnPatternKind::EndgameType) return matchesEndgameType(position, options.endgameType);
        if (wantedPosition) return chess::makePositionKey(position) == wantedPosition;
        if (wantedPlacement) return fenPlacementOnly(position) == *wantedPlacement;
        if (wantedPawnStructure) return pawnSignature(position) == *wantedPawnStructure;
        if (wantedMaterial) return chess::materialSignature(position) == *wantedMaterial;
        if (std::ranges::equal(moves, options.moves)) return true;
        if (options.kind == PgnPatternKind::ColorIndependentMoves && std::ranges::equal(moves, mirroredMoves)) return true;
        return false;
    };
    const auto matchesFollowing = [&](const notation::PgnLine& line, std::size_t nextIndex, chess::Position pos) {
        if (options.followingMoves.empty()) return true;
        if (nextIndex + options.followingMoves.size() > line.plies.size()) return false;
        for (std::size_t k = 0; k < options.followingMoves.size(); ++k) {
            const auto uci = notation::formatUci(pos, line.plies[nextIndex + k].move);
            if (!uci || *uci != options.followingMoves[k]) return false;
            const auto nextPos = pos.played(line.plies[nextIndex + k].move);
            if (!nextPos) return false;
            pos = *nextPos;
        }
        return true;
    };
    const auto visit = database.visitGamePgns({}, [&](std::int64_t id, std::string_view pgn) {
        if (stop.load(std::memory_order_relaxed)) return false;
        const auto parsed = notation::parsePgn(pgn);
        if (!parsed) { ++report.unreadableGames; return true; }
        const auto& game = *parsed.game;
        std::optional<PgnPatternMatch> hit;
        const auto record = [&](const chess::Position& position, std::size_t ply, bool variation) {
            const auto name = [&](std::string_view tag) {
                const auto it = std::ranges::find(game.tags, tag, &notation::PgnTag::name);
                return it == game.tags.end() ? std::string{} : it->value;
            };
            hit.emplace(PgnPatternMatch{id, ply, variation, position, name("White"), name("Black")});
        };
        const auto scan = [&](const auto& self, const notation::PgnLine& line, chess::Position position,
                              std::size_t ply, Moves moves, bool variation) -> bool {
            for (std::size_t idx = 0; idx < line.plies.size(); ++idx) {
                const auto& item = line.plies[idx];
                if (stop.load(std::memory_order_relaxed)) return true;
                if (options.includeVariations) {
                    for (const auto& branch : item.variations)
                        if (self(self, branch, position, ply, moves, true)) return true;
                }
                if (options.kind == PgnPatternKind::Moves || options.kind == PgnPatternKind::ColorIndependentMoves) {
                    const auto uci = notation::formatUci(position, item.move);
                    if (!uci) return false;
                    if (moves.size() == options.moves.size()) moves.pop_front();
                    moves.push_back(*uci);
                }
                const auto next = position.played(item.move);
                if (!next) return false;
                position = *next;
                ++ply;
                if (matches(position, moves) && matchesFollowing(line, idx + 1, position)) {
                    record(position, ply, variation);
                    return true;
                }
            }
            return false;
        };
        if (matches(game.initialPosition, {}) && matchesFollowing(game.mainline, 0, game.initialPosition)) record(game.initialPosition, 0, false);
        else (void)scan(scan, game.mainline, game.initialPosition, 0, {}, false);
        if (hit && report.totalMatches++ >= options.offset && report.matches.size() < options.limit)
            report.matches.push_back(std::move(*hit));
        return !stop.load(std::memory_order_relaxed);
    }, &stop);
    report.error = visit.error;
    report.cancelled = visit.cancelled || stop.load(std::memory_order_relaxed);
    if (report.error || report.cancelled) report.matches.clear();
    return report;
}

} // namespace zelyrachess::database
