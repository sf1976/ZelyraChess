#include "database/database.h"

#include "core/chess/position.h"
#include "database/engine_analysis.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <string_view>

namespace zelyrachess::database {
namespace {

class Statement final {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        code_ = sqlite3_prepare_v3(db, sql, -1, SQLITE_PREPARE_PERSISTENT, &statement_, nullptr);
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    [[nodiscard]] bool ready() const { return code_ == SQLITE_OK && statement_; }
    [[nodiscard]] sqlite3_stmt* get() const { return statement_; }
    [[nodiscard]] std::string error(std::string_view action) const {
        return std::string(action) + ": " + (db_ ? sqlite3_errmsg(db_) : "SQLite operation failed");
    }
private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* statement_ = nullptr;
    int code_ = SQLITE_ERROR;
};

bool validFingerprint(std::string_view fingerprint) {
    return fingerprint.size() == 64 && std::all_of(fingerprint.begin(), fingerprint.end(), [](unsigned char ch) {
        return std::isxdigit(ch) != 0;
    });
}

bool validJsonEnvelope(const std::string& value, char open, char close, std::size_t maximum) {
    if (value.size() < 2 || value.size() > maximum) return false;
    const auto first = value.find_first_not_of(" \t\r\n");
    const auto last = value.find_last_not_of(" \t\r\n");
    return first != std::string::npos && value[first] == open && value[last] == close;
}

bool bindText(sqlite3_stmt* statement, int index, const std::string& value) {
    return sqlite3_bind_text64(statement, index, value.data(), value.size(), SQLITE_TRANSIENT, SQLITE_UTF8) == SQLITE_OK;
}

} // namespace

EngineAnalysisWriteReport Database::storeEngineAnalysis(const std::vector<EngineAnalysisRecord>& records) {
    EngineAnalysisWriteReport report;
    if (!handle_) { report.error = "Database is not open."; return report; }
    if (records.empty()) return report;
    if (records.size() > 10'000) { report.error = "An analysis write batch may contain at most 10,000 rows."; return report; }

    for (const auto& record : records) {
        if (record.gameId <= 0 || record.ply > 20'000 || record.depth == 0 || record.depth > 256 ||
            record.multiPv == 0 || record.multiPv > 8 || !validFingerprint(record.engineFingerprint) ||
            record.scoreWhite < -1'000'000 || record.scoreWhite > 1'000'000 ||
            !validJsonEnvelope(record.principalVariationJson, '[', ']', 65'536) ||
            !validJsonEnvelope(record.infoJson, '[', ']', 262'144) ||
            !validJsonEnvelope(record.provenanceJson, '{', '}', 1'048'576)) {
            report.error = "Engine analysis record contains an invalid field or exceeds a size limit.";
            return report;
        }
        const auto position = chess::Position::fromFen(record.positionFen, record.chess960);
        if (!position || position->isChess960() != record.chess960) {
            report.error = "Engine analysis record contains an invalid FEN or chess variant.";
            return report;
        }
    }

    if (sqlite3_exec(handle_, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr) != SQLITE_OK) {
        report.error = "Could not begin engine-analysis transaction: " + std::string(sqlite3_errmsg(handle_));
        return report;
    }
    Statement statement(handle_,
        "INSERT INTO game_analysis(game_id,ply,engine_fingerprint,depth,multipv,position_fen,chess960,score_type,score_white,"
        "pv_uci_json,info_json,provenance_json) VALUES(?,?,?,?,?,?,?,?,?,?,?,?) "
        "ON CONFLICT(game_id,ply,engine_fingerprint,depth,multipv) DO UPDATE SET position_fen=excluded.position_fen,"
        "chess960=excluded.chess960,score_type=excluded.score_type,score_white=excluded.score_white,"
        "pv_uci_json=excluded.pv_uci_json,info_json=excluded.info_json,provenance_json=excluded.provenance_json,"
        "updated_utc=strftime('%Y-%m-%dT%H:%M:%fZ','now')");
    if (!statement.ready()) {
        report.error = statement.error("Could not prepare engine-analysis write");
        (void)sqlite3_exec(handle_, "ROLLBACK", nullptr, nullptr, nullptr);
        return report;
    }

    for (const auto& record : records) {
        sqlite3_reset(statement.get());
        sqlite3_clear_bindings(statement.get());
        int code = sqlite3_bind_int64(statement.get(), 1, record.gameId);
        if (code == SQLITE_OK) code = sqlite3_bind_int64(statement.get(), 2, record.ply);
        if (code == SQLITE_OK && bindText(statement.get(), 3, record.engineFingerprint)) code = SQLITE_OK;
        else if (code == SQLITE_OK) code = SQLITE_ERROR;
        if (code == SQLITE_OK) code = sqlite3_bind_int(statement.get(), 4, record.depth);
        if (code == SQLITE_OK) code = sqlite3_bind_int(statement.get(), 5, record.multiPv);
        if (code == SQLITE_OK && bindText(statement.get(), 6, record.positionFen)) code = SQLITE_OK;
        else if (code == SQLITE_OK) code = SQLITE_ERROR;
        if (code == SQLITE_OK) code = sqlite3_bind_int(statement.get(), 7, record.chess960 ? 1 : 0);
        const char* scoreType = record.scoreType == StoredScoreType::Centipawns ? "cp" : "mate";
        if (code == SQLITE_OK) code = sqlite3_bind_text(statement.get(), 8, scoreType, -1, SQLITE_STATIC);
        if (code == SQLITE_OK) code = sqlite3_bind_int(statement.get(), 9, record.scoreWhite);
        if (code == SQLITE_OK && bindText(statement.get(), 10, record.principalVariationJson)) code = SQLITE_OK;
        else if (code == SQLITE_OK) code = SQLITE_ERROR;
        if (code == SQLITE_OK && bindText(statement.get(), 11, record.infoJson)) code = SQLITE_OK;
        else if (code == SQLITE_OK) code = SQLITE_ERROR;
        if (code == SQLITE_OK && bindText(statement.get(), 12, record.provenanceJson)) code = SQLITE_OK;
        else if (code == SQLITE_OK) code = SQLITE_ERROR;
        if (code == SQLITE_OK) code = sqlite3_step(statement.get());
        if (code != SQLITE_DONE) {
            report.error = statement.error("Could not store engine-analysis record");
            (void)sqlite3_exec(handle_, "ROLLBACK", nullptr, nullptr, nullptr);
            return report;
        }
    }
    if (sqlite3_exec(handle_, "COMMIT", nullptr, nullptr, nullptr) != SQLITE_OK) {
        report.error = "Could not commit engine-analysis transaction: " + std::string(sqlite3_errmsg(handle_));
        (void)sqlite3_exec(handle_, "ROLLBACK", nullptr, nullptr, nullptr);
        return report;
    }
    report.recordsWritten = records.size();
    return report;
}

EngineAnalysisReadReport loadEngineAnalysisForGame(const Database& database, std::int64_t gameId) {
    EngineAnalysisReadReport report;
    sqlite3* db = database.rawHandle();
    if (!db) {
        report.error = "Database is not open.";
        return report;
    }
    const char* sql =
        "SELECT game_id, ply, position_fen, chess960, engine_fingerprint, depth, multipv, "
        "score_type, score_white, pv_uci_json, info_json, provenance_json "
        "FROM game_analysis WHERE game_id=?1 ORDER BY ply ASC, depth DESC, multipv ASC";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        report.error = sqlite3_errmsg(db);
        return report;
    }
    auto colStr = [](sqlite3_stmt* s, int idx) {
        const auto* raw = sqlite3_column_text(s, idx);
        const int len = sqlite3_column_bytes(s, idx);
        return raw ? std::string(reinterpret_cast<const char*>(raw), static_cast<std::size_t>(std::max(len, 0))) : std::string{};
    };
    sqlite3_bind_int64(stmt, 1, gameId);
    while (true) {
        const int rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE) break;
        if (rc != SQLITE_ROW) {
            report.error = sqlite3_errmsg(db);
            report.records.clear();
            break;
        }
        EngineAnalysisRecord rec;
        rec.gameId = sqlite3_column_int64(stmt, 0);
        rec.ply = static_cast<std::uint32_t>(sqlite3_column_int64(stmt, 1));
        rec.positionFen = colStr(stmt, 2);
        rec.chess960 = sqlite3_column_int(stmt, 3) != 0;
        rec.engineFingerprint = colStr(stmt, 4);
        rec.depth = static_cast<std::uint16_t>(sqlite3_column_int(stmt, 5));
        rec.multiPv = static_cast<std::uint8_t>(sqlite3_column_int(stmt, 6));
        rec.scoreType = (colStr(stmt, 7) == "mate") ? StoredScoreType::Mate : StoredScoreType::Centipawns;
        rec.scoreWhite = sqlite3_column_int(stmt, 8);
        rec.principalVariationJson = colStr(stmt, 9);
        rec.infoJson = colStr(stmt, 10);
        rec.provenanceJson = colStr(stmt, 11);
        report.records.push_back(std::move(rec));
    }
    sqlite3_finalize(stmt);
    return report;
}

std::vector<EnginePlyComparison> compareEngineAnalysesForGame(const Database& database, std::int64_t gameId) {
    const auto loaded = loadEngineAnalysisForGame(database, gameId);
    if (!loaded.error.empty()) return {};

    std::vector<EnginePlyComparison> out;
    for (const auto& rec : loaded.records) {
        if (rec.multiPv != 1) continue;
        if (out.empty() || out.back().ply != rec.ply) {
            out.push_back(EnginePlyComparison{rec.ply, {}, 0});
        }
        auto& bucket = out.back().bestPerEngine;
        bool seenEngine = false;
        for (const auto& existing : bucket) {
            if (existing.engineFingerprint == rec.engineFingerprint) {
                seenEngine = true;
                break;
            }
        }
        if (!seenEngine) bucket.push_back(rec);
    }
    for (auto& comp : out) {
        if (comp.bestPerEngine.size() < 2) continue;
        std::int32_t minCp = comp.bestPerEngine.front().scoreWhite;
        std::int32_t maxCp = comp.bestPerEngine.front().scoreWhite;
        for (const auto& r : comp.bestPerEngine) {
            if (r.scoreType == StoredScoreType::Centipawns) {
                minCp = std::min(minCp, r.scoreWhite);
                maxCp = std::max(maxCp, r.scoreWhite);
            }
        }
        comp.maxScoreSpreadCp = maxCp - minCp;
    }
    return out;
}

} // namespace zelyrachess::database
