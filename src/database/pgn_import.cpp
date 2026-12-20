#include "database/pgn_import.h"

#include "core/notation/pgn.h"
#include "database/position_index_internal.h"

#include <openssl/evp.h>
#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cerrno>
#include <cctype>
#include <fstream>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace zelyrachess::database {
namespace {
constexpr std::size_t kParserMaximumGameBytes = 8U * 1024U * 1024U;
constexpr std::size_t kMaximumBatchSize = 10'000;
constexpr std::size_t kMaximumErrorEntries = 100'000;
constexpr std::string_view kStartFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

DatabaseError sqliteFailure(sqlite3* db, std::string action) {
    action += ": ";
    action += db ? sqlite3_errmsg(db) : "SQLite operation failed";
    return {ErrorCode::Sqlite, db ? sqlite3_errcode(db) : SQLITE_ERROR, std::move(action)};
}

std::optional<DatabaseError> exec(sqlite3* db, const char* sql) {
    char* message = nullptr;
    const int code = sqlite3_exec(db, sql, nullptr, nullptr, &message);
    if (code == SQLITE_OK) return std::nullopt;
    std::string detail = message ? message : sqlite3_errmsg(db);
    sqlite3_free(message);
    return DatabaseError{ErrorCode::Sqlite, code, std::move(detail)};
}

class Statement final {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        code_ = sqlite3_prepare_v3(db, sql, -1, SQLITE_PREPARE_PERSISTENT, &statement_, nullptr);
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    [[nodiscard]] bool ready() const { return code_ == SQLITE_OK && statement_; }
    [[nodiscard]] DatabaseError error(std::string action) const {
        return sqliteFailure(db_, std::move(action));
    }
    [[nodiscard]] sqlite3_stmt* get() const { return statement_; }
    void reset() {
        sqlite3_reset(statement_);
        sqlite3_clear_bindings(statement_);
    }
private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* statement_ = nullptr;
    int code_ = SQLITE_ERROR;
};

bool bindText(Statement& statement, int index, std::string_view text) {
    return sqlite3_bind_text64(statement.get(), index, text.data(), text.size(), SQLITE_TRANSIENT, SQLITE_UTF8) == SQLITE_OK;
}

std::string_view trim(std::string_view value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) value.remove_prefix(1);
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) value.remove_suffix(1);
    return value;
}

const std::string* tagValue(const notation::PgnGame& game, std::string_view name) {
    const auto it = std::find_if(game.tags.begin(), game.tags.end(), [&](const notation::PgnTag& tag) {
        return tag.name == name;
    });
    return it == game.tags.end() ? nullptr : &it->value;
}

std::optional<std::string> entityName(const std::string* value) {
    if (!value) return std::nullopt;
    const auto cleaned = trim(*value);
    if (cleaned.empty() || cleaned == "?" || cleaned == "Unknown" || cleaned == "unknown") return std::nullopt;
    return std::string(cleaned);
}

using PlayerCache = std::unordered_map<std::string, std::int64_t>;

std::optional<std::int64_t> playerId(sqlite3* db, Statement& findPlayer, Statement& insertPlayer, PlayerCache& cached,
                                    const std::optional<std::string>& name,
                                    std::optional<DatabaseError>& failure) {
    if (!name) return std::nullopt;
    constexpr std::size_t cacheLimit = 512;
    constexpr std::size_t cachedNameLimit = 256;
    if (name->size() <= cachedNameLimit) {
        if (const auto found = cached.find(*name); found != cached.end()) return found->second;
    }
    const auto remember = [&](std::int64_t id) {
        if (cached.size() < cacheLimit && name->size() <= cachedNameLimit) cached.emplace(*name, id);
        return id;
    };
    if (!bindText(findPlayer, 1, *name)) {
        failure = findPlayer.error("Could not bind player lookup");
        return std::nullopt;
    }
    int code = sqlite3_step(findPlayer.get());
    if (code == SQLITE_ROW) {
        const auto id = sqlite3_column_int64(findPlayer.get(), 0);
        findPlayer.reset();
        return remember(id);
    }
    findPlayer.reset();
    if (code != SQLITE_DONE) {
        failure = sqliteFailure(db, "Could not find player");
        return std::nullopt;
    }
    if (!bindText(insertPlayer, 1, *name) || sqlite3_step(insertPlayer.get()) != SQLITE_DONE) {
        failure = insertPlayer.error("Could not insert player");
        insertPlayer.reset();
        return std::nullopt;
    }
    insertPlayer.reset();
    return remember(sqlite3_last_insert_rowid(db));
}

std::optional<std::int64_t> eventId(sqlite3* db, Statement& findEvent, Statement& insertEvent,
                                  const std::optional<std::string>& name,
                                  const std::optional<std::string>& site,
                                  const std::optional<std::string>& date,
                                  const notation::PgnGame& game,
                                  std::optional<DatabaseError>& failure) {
    if (!name) return std::nullopt;
    if (!bindText(findEvent, 1, *name) ||
        (site ? !bindText(findEvent, 2, *site) : sqlite3_bind_null(findEvent.get(), 2) != SQLITE_OK) ||
        (date ? !bindText(findEvent, 3, *date) : sqlite3_bind_null(findEvent.get(), 3) != SQLITE_OK)) {
        failure = findEvent.error("Could not bind event lookup");
        return std::nullopt;
    }
    int code = sqlite3_step(findEvent.get());
    if (code == SQLITE_ROW) {
        const auto id = sqlite3_column_int64(findEvent.get(), 0);
        findEvent.reset();
        return id;
    }
    findEvent.reset();
    if (code != SQLITE_DONE) {
        failure = sqliteFailure(db, "Could not find event");
        return std::nullopt;
    }
    const auto* eventType = tagValue(game, "EventType");
    if (!bindText(insertEvent, 1, *name) ||
        (site ? !bindText(insertEvent, 2, *site) : sqlite3_bind_null(insertEvent.get(), 2) != SQLITE_OK) ||
        (date ? !bindText(insertEvent, 3, *date) : sqlite3_bind_null(insertEvent.get(), 3) != SQLITE_OK) ||
        (eventType ? !bindText(insertEvent, 4, *eventType) : sqlite3_bind_null(insertEvent.get(), 4) != SQLITE_OK) ||
        sqlite3_step(insertEvent.get()) != SQLITE_DONE) {
        failure = insertEvent.error("Could not insert event");
        insertEvent.reset();
        return std::nullopt;
    }
    insertEvent.reset();
    return sqlite3_last_insert_rowid(db);
}

std::optional<std::string> normalizedDate(const std::string* value) {
    if (!value || value->size() != 10 || (*value)[4] != '.' || (*value)[7] != '.') return std::nullopt;
    int year = 0, month = 0, day = 0;
    auto parse = [](std::string_view text, int& output) {
        const auto [end, code] = std::from_chars(text.data(), text.data() + text.size(), output);
        return code == std::errc{} && end == text.data() + text.size();
    };
    if (!parse(std::string_view(*value).substr(0, 4), year) ||
        !parse(std::string_view(*value).substr(5, 2), month) ||
        !parse(std::string_view(*value).substr(8, 2), day)) return std::nullopt;
    const std::chrono::year_month_day date{std::chrono::year{year}, std::chrono::month{static_cast<unsigned>(month)},
                                           std::chrono::day{static_cast<unsigned>(day)}};
    if (!date.ok()) return std::nullopt;
    std::string result = *value;
    result[4] = '-'; result[7] = '-';
    return result;
}

std::optional<int> normalizedElo(const std::string* value) {
    if (!value || value->empty()) return std::nullopt;
    int elo = 0;
    const auto [end, code] = std::from_chars(value->data(), value->data() + value->size(), elo);
    if (code != std::errc{} || end != value->data() + value->size() || elo < 0 || elo > 4000) return std::nullopt;
    return elo;
}

std::optional<std::string> normalizedEco(const std::string* value) {
    if (!value || value->size() < 3 || value->size() > 4) return std::nullopt;
    const auto letter = static_cast<unsigned char>(std::toupper(static_cast<unsigned char>((*value)[0])));
    if (letter < 'A' || letter > 'E' || !std::isdigit(static_cast<unsigned char>((*value)[1])) ||
        !std::isdigit(static_cast<unsigned char>((*value)[2])) ||
        (value->size() == 4 && (std::toupper(static_cast<unsigned char>((*value)[3])) < 'A' ||
                                std::toupper(static_cast<unsigned char>((*value)[3])) > 'Z'))) return std::nullopt;
    std::string result = *value;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return result;
}

std::string digestHex(const unsigned char* digest, unsigned int length) {
    static constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(length * 2);
    for (unsigned int i = 0; i < length; ++i) {
        result.push_back(hex[digest[i] >> 4]);
        result.push_back(hex[digest[i] & 0x0f]);
    }
    return result;
}

std::optional<std::string> fingerprint(std::string_view content) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    if (EVP_Digest(content.data(), content.size(), digest.data(), &length, EVP_sha256(), nullptr) != 1 || length != 32)
        return std::nullopt;
    return digestHex(digest.data(), length);
}

std::optional<std::string> fingerprintFile(std::istream& input, const std::function<bool()>& stop) {
    const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> digest(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!digest || EVP_DigestInit_ex(digest.get(), EVP_sha256(), nullptr) != 1) return std::nullopt;
    std::array<char, 64U * 1024U> bytes;
    while (input) {
        if (stop()) return std::nullopt;
        input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        if (EVP_DigestUpdate(digest.get(), bytes.data(), static_cast<std::size_t>(input.gcount())) != 1)
            return std::nullopt;
    }
    std::array<unsigned char, EVP_MAX_MD_SIZE> hash{};
    unsigned int length = 0;
    if (input.bad() || EVP_DigestFinal_ex(digest.get(), hash.data(), &length) != 1 || length != 32)
        return std::nullopt;
    return digestHex(hash.data(), length);
}

std::optional<std::size_t> invalidUtf8(std::string_view text) {
    for (std::size_t offset = 0; offset < text.size();) {
        const auto first = static_cast<unsigned char>(text[offset]);
        if (first < 0x80) { ++offset; continue; }
        const std::size_t length = first < 0xc2 || first > 0xf4 ? 0 : first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
        if (length == 0 || length > text.size() - offset) return offset;
        const auto second = static_cast<unsigned char>(text[offset + 1]);
        if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0) ||
            (first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90)) return offset;
        for (std::size_t i = 1; i < length; ++i)
            if ((static_cast<unsigned char>(text[offset + i]) & 0xc0) != 0x80) return offset + i;
        offset += length;
    }
    return std::nullopt;
}

bool isHeaderLine(std::string_view line) {
    line = trim(line);
    if (line.size() < 2 || line.front() != '[') return false;
    const auto first = static_cast<unsigned char>(line[1]);
    return std::isalpha(first) || first == '_';
}

struct BoundaryScanner {
    bool inBraceComment = false;
    bool inSemicolonComment = false;
    bool sawMovetext = false;

    void reset() { inBraceComment = false; inSemicolonComment = false; sawMovetext = false; }
    void scan(std::string_view line) {
        inSemicolonComment = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            const char ch = line[i];
            if (inBraceComment) {
                if (ch == '\\' && i + 1 < line.size() && line[i + 1] == '}') { ++i; continue; }
                if (ch == '}') inBraceComment = false;
                continue;
            }
            if (inSemicolonComment) continue;
            if (ch == ';') { inSemicolonComment = true; continue; }
            if (ch == '{') { inBraceComment = true; continue; }
            if (std::isspace(static_cast<unsigned char>(ch))) continue;
            sawMovetext = true;
        }
    }
};

struct InputLine {
    std::string text;
    std::uint64_t startOffset = 0;
    bool newline = false;
    bool tooLong = false;
};

class PgnInput final {
public:
    PgnInput(std::istream& input, std::uint64_t offset) : input_(input), offset_(offset) {}

    bool readLine(InputLine& line, std::size_t limit, const std::function<bool()>& shouldCancel, bool& cancelled) {
        line.text.clear();
        line.startOffset = offset_;
        line.newline = line.tooLong = false;
        std::size_t untilPoll = buffer_.size();
        for (;;) {
            if (cursor_ == available_) {
                input_.read(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
                cursor_ = 0;
                available_ = static_cast<std::size_t>(input_.gcount());
                if (available_ == 0) return offset_ != line.startOffset;
                if (offset_ == 0) {
                    const std::string_view prefix(buffer_.data(), available_);
                    if (prefix.starts_with("\xFF\xFE") || prefix.starts_with("\xFE\xFF") ||
                        prefix.starts_with(std::string_view("\0\0\xFE\xFF", 4))) {
                        unsupportedEncoding_ = true;
                        return false;
                    }
                    if (prefix.starts_with("\xEF\xBB\xBF")) {
                        cursor_ = 3;
                        offset_ = line.startOffset = 3;
                        if (cursor_ == available_) continue;
                    }
                }
            }
            const std::string_view block(buffer_.data() + cursor_, std::min(available_ - cursor_, untilPoll));
            const auto newline = block.find('\n');
            const auto bytes = newline == std::string_view::npos ? block.size() : newline;
            const auto retained = std::min(bytes, limit - line.text.size());
            line.text.append(block.substr(0, retained));
            line.tooLong = line.tooLong || retained != bytes;
            cursor_ += bytes;
            offset_ += bytes;
            if (newline != std::string_view::npos) {
                ++cursor_;
                ++offset_;
                line.newline = true;
                return true;
            }
            untilPoll -= bytes;
            if (untilPoll == 0) {
                if (shouldCancel()) { cancelled = true; return false; }
                untilPoll = buffer_.size();
            }
        }
    }

    [[nodiscard]] bool unsupportedEncoding() const { return unsupportedEncoding_; }
    [[nodiscard]] std::uint64_t offset() const { return offset_; }

private:
    std::istream& input_;
    std::array<char, 64U * 1024U> buffer_;
    std::size_t cursor_ = 0;
    std::size_t available_ = 0;
    std::uint64_t offset_ = 0;
    bool unsupportedEncoding_ = false;
};

void addError(PgnImportReport& report, const PgnImportOptions& options,
              std::size_t gameNumber, std::uint64_t offset, std::string message) {
    if (report.errors.size() < options.maxErrorEntries)
        report.errors.push_back({gameNumber, offset, std::move(message)});
    else ++report.omittedErrors;
}

} // namespace

PgnImportReport Database::importPgnFile(const std::filesystem::path& path, const PgnImportOptions& options) {
    PgnImportReport report;
    if (!handle_) {
        report.fatalError = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (path.empty() || options.batchSize == 0 || options.batchSize > kMaximumBatchSize ||
        options.maxErrorEntries > kMaximumErrorEntries || options.maximumGameBytes == 0 ||
        options.maximumGameBytes > kParserMaximumGameBytes) {
        report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_MISUSE, "PGN import path or limits are invalid."};
        return report;
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        report.fatalError = DatabaseError{ErrorCode::InvalidPath, errno, "Could not open PGN input file: " + path.string()};
        return report;
    }
    auto cancellationRequested = [&]() {
        if (!options.shouldCancel) return false;
        try {
            report.cancelled = options.shouldCancel(report.gamesSeen);
            return report.cancelled;
        } catch (...) {
            report.fatalError = DatabaseError{ErrorCode::InvalidState, SQLITE_ABORT, "PGN cancellation callback threw an exception."};
            return true;
        }
    };
    std::error_code fileError;
    const auto sourceSize = (options.resume || options.progress) ? std::filesystem::file_size(path, fileError) : 0;
    const auto writeTime = options.resume && !fileError ? std::filesystem::last_write_time(path, fileError)
                                                       : std::filesystem::file_time_type{};
    if (fileError || sourceSize > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) ||
        (options.resume && options.maximumGames > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))) {
        report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_IOERR, "Could not read the PGN source size or timestamp."};
        return report;
    }
    const auto sourceChanged = [&] {
        std::error_code ec;
        return std::filesystem::file_size(path, ec) != sourceSize || ec ||
            std::filesystem::last_write_time(path, ec) != writeTime || ec;
    };
    std::string sourcePath;
    std::string sourceHash;
    constexpr int parserRevision = 2;
    std::optional<Statement> checkpoint;
    if (options.resume) {
        sourcePath = std::filesystem::canonical(path, fileError).string();
        if (fileError) {
            report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_IOERR, "Could not resolve the PGN source path."};
            return report;
        }
        auto digest = fingerprintFile(input, cancellationRequested);
        if (report.fatalError || report.cancelled) return report;
        if (!digest || sourceChanged()) {
            report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_IOERR, "Could not fingerprint an unchanged PGN source."};
            return report;
        }
        sourceHash = std::move(*digest);
        Statement existing(handle_, "SELECT next_offset,processed_games,completed,parser_revision FROM pgn_import_progress"
                                     " WHERE source_path=?1 AND source_sha256=?2 AND record_limit=?3");
        if (!existing.ready() || !bindText(existing, 1, sourcePath) || !bindText(existing, 2, sourceHash) ||
            sqlite3_bind_int64(existing.get(), 3, static_cast<sqlite3_int64>(options.maximumGames)) != SQLITE_OK) {
            report.fatalError = existing.error("Could not read PGN import progress");
            return report;
        }
        const int row = sqlite3_step(existing.get());
        // Rescan old checkpoints once so previously rejected games can be recovered.
        // Previously stored games are matched by the normal duplicate lookup.
        if (row == SQLITE_ROW && sqlite3_column_int(existing.get(), 3) == parserRevision) {
            report.committedBytes = static_cast<std::uint64_t>(sqlite3_column_int64(existing.get(), 0));
            report.resumedGames = static_cast<std::size_t>(sqlite3_column_int64(existing.get(), 1));
            if (report.committedBytes > sourceSize || (options.maximumGames && report.resumedGames > options.maximumGames)) {
                report.fatalError = DatabaseError{ErrorCode::CorruptDatabase, SQLITE_CORRUPT, "Invalid stored PGN import progress."};
                return report;
            }
            if (sqlite3_column_int(existing.get(), 2) != 0) return report;
        } else if (row != SQLITE_ROW && row != SQLITE_DONE) {
            report.fatalError = existing.error("Could not read PGN import progress");
            return report;
        }
        input.clear();
        input.seekg(static_cast<std::streamoff>(report.committedBytes));
        if (!input) {
            report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_IOERR, "Could not seek to the committed PGN offset."};
            return report;
        }
        checkpoint.emplace(handle_, "INSERT INTO pgn_import_progress"
            "(source_path,source_sha256,record_limit,source_size,next_offset,processed_games,completed,parser_revision)"
            " VALUES(?1,?2,?3,?4,?5,?6,?7,?9)"
            " ON CONFLICT(source_path,source_sha256,record_limit) DO UPDATE SET"
            " next_offset=excluded.next_offset,processed_games=excluded.processed_games,completed=excluded.completed,"
            " updated_at=strftime('%Y-%m-%dT%H:%M:%fZ','now'),parser_revision=excluded.parser_revision"
            " WHERE pgn_import_progress.parser_revision<excluded.parser_revision OR"
            " (pgn_import_progress.parser_revision=excluded.parser_revision AND"
            " pgn_import_progress.next_offset=?8 AND pgn_import_progress.completed=0)");
        if (!checkpoint->ready()) {
            report.fatalError = checkpoint->error("Could not prepare PGN import progress");
            return report;
        }
    }

    Statement findPlayer(handle_, "SELECT id FROM players WHERE name=?1 COLLATE NOCASE ORDER BY id LIMIT 1");
    Statement insertPlayer(handle_, "INSERT INTO players(name) VALUES (?1)");
    Statement findEvent(handle_, "SELECT id FROM events WHERE name=?1 COLLATE NOCASE AND site IS ?2 AND start_date IS ?3 ORDER BY id LIMIT 1");
    Statement insertEvent(handle_, "INSERT INTO events(name,site,start_date,event_type) VALUES (?1,?2,?3,?4)");
    Statement findGame(handle_, "SELECT pgn FROM games WHERE source_sha256=?1");
    Statement findExactGame(handle_, "SELECT 1 FROM games WHERE pgn=?1 LIMIT 1");
    // The positions are written in this same transaction. Only callers that
    // defer indexing need an entry in pending_position_index.
    Statement insertGame(handle_, "INSERT INTO games(event_id,white_player_id,black_player_id,played_on,round,result,white_elo,black_elo,eco,variant,start_fen,ply_count,pgn,source_sha256,inline_position_index) VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,1)");
    Statement insertPosition(handle_, "INSERT OR IGNORE INTO game_positions(game_id,position_hash,position_key,material_signature,first_ply) VALUES (?1,?2,?3,?4,?5)");
    for (const auto* statement : {&findPlayer, &insertPlayer, &findEvent, &insertEvent, &findGame, &findExactGame,
                                  &insertGame, &insertPosition}) {
        if (!statement->ready()) {
            report.fatalError = statement->error("Could not prepare PGN import statement");
            return report;
        }
    }

    std::string gameText;
    gameText.reserve(std::min<std::size_t>(options.maximumGameBytes, 64U * 1024U));
    std::uint64_t gameOffset = 0;
    std::size_t batchRecords = 0;
    std::size_t pendingImported = 0;
    bool transaction = false;
    bool gameOversized = false;
    BoundaryScanner scanner;
    PgnInput reader(input, report.committedBytes);
    PlayerCache cachedPlayers;

    auto rollback = [&] {
        if (transaction) (void)exec(handle_, "ROLLBACK");
        transaction = false;
        pendingImported = 0;
        cachedPlayers.clear();
    };
    auto beginTransaction = [&]() -> bool {
        if (transaction) return true;
        if (auto failure = exec(handle_, "BEGIN IMMEDIATE")) {
            report.fatalError = std::move(failure);
            return false;
        }
        transaction = true;
        return true;
    };
    bool checkpointComplete = false;
    auto commitBatch = [&](std::uint64_t nextOffset, bool complete) -> bool {
        if (checkpoint && !checkpointComplete) {
            if (sourceChanged()) {
                report.fatalError = DatabaseError{ErrorCode::InvalidPath, SQLITE_IOERR, "The PGN source changed during import."};
                rollback();
                return false;
            }
            if (!beginTransaction()) return false;
            auto* sql = checkpoint->get();
            const auto bind = [&](int index, std::uint64_t value) {
                return sqlite3_bind_int64(sql, index, static_cast<sqlite3_int64>(value)) == SQLITE_OK;
            };
            const bool saved = bindText(*checkpoint, 1, sourcePath) && bindText(*checkpoint, 2, sourceHash) &&
                bind(3, options.maximumGames) && bind(4, sourceSize) && bind(5, nextOffset) &&
                bind(6, report.resumedGames + report.gamesSeen) && bind(7, complete) &&
                bind(8, report.committedBytes) && bind(9, parserRevision) && sqlite3_step(sql) == SQLITE_DONE;
            if (!saved) report.fatalError = checkpoint->error("Could not save PGN import progress");
            else if (sqlite3_changes(handle_) != 1)
                report.fatalError = DatabaseError{ErrorCode::InvalidState, SQLITE_BUSY, "Another process advanced this PGN import."};
            checkpoint->reset();
            if (report.fatalError) { rollback(); return false; }
        }
        if (transaction) {
            if (auto failure = exec(handle_, "COMMIT")) {
                report.fatalError = std::move(failure);
                rollback();
                return false;
            }
            report.gamesImported += pendingImported;
        }
        transaction = false;
        pendingImported = 0;
        batchRecords = 0;
        cachedPlayers.clear();
        checkpointComplete = complete;
        report.committedBytes = nextOffset;
        if (options.progress) {
            try { options.progress(nextOffset, sourceSize); }
            catch (...) {
                report.fatalError = DatabaseError{ErrorCode::InvalidState, SQLITE_ABORT, "PGN progress callback threw an exception."};
                return false;
            }
        }
        return true;
    };

    auto storeGame = [&](const notation::PgnGame& parsed, std::string_view canonical) -> bool {
        const auto hash = fingerprint(canonical);
        if (!hash) {
            report.fatalError = DatabaseError{ErrorCode::Sqlite, SQLITE_ERROR, "Could not compute the PGN SHA-256 fingerprint."};
            return false;
        }
        if (!beginTransaction()) return false;
        if (!bindText(findGame, 1, *hash)) {
            report.fatalError = findGame.error("Could not bind duplicate lookup");
            return false;
        }
        const int duplicateCode = sqlite3_step(findGame.get());
        bool collision = false;
        if (duplicateCode == SQLITE_ROW) {
            const auto* existing = sqlite3_column_text(findGame.get(), 0);
            const auto existingBytes = sqlite3_column_bytes(findGame.get(), 0);
            const bool exact = existing && existingBytes >= 0 &&
                std::string_view(reinterpret_cast<const char*>(existing), static_cast<std::size_t>(existingBytes)) == canonical;
            collision = !exact;
            findGame.reset();
            if (exact) { ++report.duplicates; return true; }
            if (!bindText(findExactGame, 1, canonical)) {
                report.fatalError = findExactGame.error("Could not bind collision verification");
                return false;
            }
            const int exactCode = sqlite3_step(findExactGame.get());
            findExactGame.reset();
            if (exactCode == SQLITE_ROW) { ++report.duplicates; return true; }
            if (exactCode != SQLITE_DONE) {
                report.fatalError = sqliteFailure(handle_, "Could not verify fingerprint collision");
                return false;
            }
        } else {
            findGame.reset();
            if (duplicateCode != SQLITE_DONE) {
                report.fatalError = sqliteFailure(handle_, "Could not check for duplicate game");
                return false;
            }
        }

        std::optional<DatabaseError> failure;
        const auto white = playerId(handle_, findPlayer, insertPlayer, cachedPlayers, entityName(tagValue(parsed, "White")), failure);
        if (failure) { report.fatalError = std::move(failure); return false; }
        const auto black = playerId(handle_, findPlayer, insertPlayer, cachedPlayers, entityName(tagValue(parsed, "Black")), failure);
        if (failure) { report.fatalError = std::move(failure); return false; }
        const auto playedOn = normalizedDate(tagValue(parsed, "Date"));
        const auto event = eventId(handle_, findEvent, insertEvent, entityName(tagValue(parsed, "Event")),
                                   entityName(tagValue(parsed, "Site")), playedOn, parsed, failure);
        if (failure) { report.fatalError = std::move(failure); return false; }

        auto* statement = insertGame.get();
        int index = 1;
        const auto bindId = [&](const std::optional<std::int64_t>& value) {
            return value ? sqlite3_bind_int64(statement, index++, *value) == SQLITE_OK
                         : sqlite3_bind_null(statement, index++) == SQLITE_OK;
        };
        const auto bindString = [&](const std::optional<std::string>& value) {
            return value ? bindText(insertGame, index++, *value) : sqlite3_bind_null(statement, index++) == SQLITE_OK;
        };
        const auto* roundTag = tagValue(parsed, "Round");
        const std::optional<std::string> round = roundTag ? std::optional<std::string>(*roundTag) : std::nullopt;
        const auto whiteElo = normalizedElo(tagValue(parsed, "WhiteElo"));
        const auto blackElo = normalizedElo(tagValue(parsed, "BlackElo"));
        auto eco = normalizedEco(tagValue(parsed, "ECO"));
        if (!eco && options.classifyEco) {
            std::vector<chess::Move> mainlineMoves;
            mainlineMoves.reserve(parsed.mainline.plies.size());
            for (const auto& ply : parsed.mainline.plies) mainlineMoves.push_back(ply.move);
            if (const auto inferred = options.classifyEco(parsed.initialPosition, mainlineMoves)) {
                eco = normalizedEco(&*inferred);
                if (eco) ++report.gamesClassifiedEco;
            }
        }
        const std::optional<std::string> variant = parsed.initialPosition.isChess960() ? "chess960" : "standard";
        auto startFen = std::optional(parsed.initialPosition.toFen());
        if (*startFen == kStartFen) startFen.reset();
        bool bound = bindId(event) && bindId(white) && bindId(black) && bindString(playedOn) && bindString(round) &&
            bindText(insertGame, index++, parsed.result) &&
            (whiteElo ? sqlite3_bind_int(statement, index++, *whiteElo) == SQLITE_OK : sqlite3_bind_null(statement, index++) == SQLITE_OK) &&
            (blackElo ? sqlite3_bind_int(statement, index++, *blackElo) == SQLITE_OK : sqlite3_bind_null(statement, index++) == SQLITE_OK) &&
            bindString(eco) && bindString(variant) && bindString(startFen) &&
            sqlite3_bind_int64(statement, index++, static_cast<sqlite3_int64>(parsed.mainline.plies.size())) == SQLITE_OK &&
            bindText(insertGame, index++, canonical) &&
            (collision ? sqlite3_bind_null(statement, index++) == SQLITE_OK : bindText(insertGame, index++, *hash));
        if (!bound || sqlite3_step(statement) != SQLITE_DONE) {
            report.fatalError = insertGame.error("Could not insert imported game");
            insertGame.reset();
            return false;
        }
        const auto gameId = sqlite3_last_insert_rowid(handle_);
        insertGame.reset();
        std::string positionError;
        const bool positionsIndexed = detail::visitGamePositions(parsed, [&](const chess::PositionKey& key,
            const chess::MaterialSignature& material, std::size_t ply) {
            const auto positionHash = detail::positionHashHex(key.zobrist);
            if (sqlite3_bind_int64(insertPosition.get(), 1, gameId) != SQLITE_OK ||
                !bindText(insertPosition, 2, positionHash) || !bindText(insertPosition, 3, key.canonical) ||
                !bindText(insertPosition, 4, material.toString()) ||
                sqlite3_bind_int64(insertPosition.get(), 5, static_cast<sqlite3_int64>(ply)) != SQLITE_OK) {
                report.fatalError = insertPosition.error("Could not bind indexed PGN position");
                insertPosition.reset();
                return false;
            }
            if (sqlite3_step(insertPosition.get()) != SQLITE_DONE) {
                report.fatalError = insertPosition.error("Could not store indexed PGN position");
                insertPosition.reset();
                return false;
            }
            insertPosition.reset();
            return true;
        }, positionError);
        if (!positionsIndexed) {
            if (!report.fatalError)
                report.fatalError = DatabaseError{ErrorCode::Sqlite, SQLITE_CORRUPT,
                    "Could not index a validated imported game: " + positionError};
            return false;
        }
        ++pendingImported;
        if (collision) {
            ++report.fingerprintCollisions;
            addError(report, options, report.resumedGames + report.gamesSeen, gameOffset,
                     "SHA-256 collision: game retained without a deduplication fingerprint");
        }
        return true;
    };

    auto finalizeGame = [&](std::uint64_t nextOffset, bool endOfFile) -> bool {
        if (trim(gameText).empty() && !gameOversized) {
            gameText.clear();
            return true;
        }
        ++report.gamesSeen;
        ++batchRecords;
        const auto number = report.resumedGames + report.gamesSeen;
        if (gameOversized) {
            ++report.gamesRejected;
            addError(report, options, number, gameOffset, "PGN game exceeds the configured per-game byte limit");
        } else if (const auto invalid = invalidUtf8(gameText)) {
            ++report.gamesRejected;
            addError(report, options, number, gameOffset + *invalid, "Invalid UTF-8 in the PGN game");
        } else {
            auto parsed = notation::parsePgn(gameText);
            if (!parsed) {
                ++report.gamesRejected;
                addError(report, options, number, gameOffset + parsed.error->byteOffset, parsed.error->message);
            } else if (!parsed.game->hasExplicitResult) {
                ++report.gamesRejected;
                addError(report, options, number, gameOffset, "PGN game has no explicit termination marker");
            } else {
                auto& canonicalGame = *parsed.game;
                std::sort(canonicalGame.tags.begin(), canonicalGame.tags.end(), [](const auto& left, const auto& right) {
                    return left.name < right.name;
                });
                notation::PgnError formattingError;
                const auto canonical = notation::formatPgn(canonicalGame, &formattingError);
                if (!canonical) {
                    ++report.gamesRejected;
                    addError(report, options, number, gameOffset + formattingError.byteOffset,
                             formattingError.message.empty() ? "Could not normalize PGN game" : formattingError.message);
                } else if (!storeGame(canonicalGame, *canonical)) {
                    rollback();
                    return false;
                }
            }
        }
        gameText.clear();
        gameOversized = false;
        const bool finished = endOfFile || (options.maximumGames && number >= options.maximumGames);
        if ((batchRecords >= options.batchSize || finished) && !commitBatch(nextOffset, finished)) return false;
        return true;
    };

    InputLine line;
    bool haveCurrent = false;
    bool readerCancelled = false;
    while (true) {
        if (cancellationRequested()) {
            if (!report.fatalError) report.cancelled = true;
            rollback();
            return report;
        }
        if (!reader.readLine(line, options.maximumGameBytes, cancellationRequested, readerCancelled)) {
            if (report.fatalError) { rollback(); return report; }
            if (readerCancelled) { report.cancelled = true; rollback(); return report; }
            if (reader.unsupportedEncoding()) {
                report.fatalError = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISMATCH,
                    "This PGN uses UTF-16 or UTF-32. Save a UTF-8 copy and import that file."};
                return report;
            }
            break;
        }

        if (haveCurrent && scanner.sawMovetext && !scanner.inBraceComment && isHeaderLine(line.text)) {
            if (!finalizeGame(line.startOffset, false)) return report;
            if (checkpointComplete) return report;
            scanner.reset();
            haveCurrent = false;
        }
        if (!haveCurrent) {
            gameOffset = line.startOffset;
            haveCurrent = true;
        }
        const bool headerBeforeMoves = !scanner.sawMovetext && !scanner.inBraceComment && isHeaderLine(line.text);
        if (line.tooLong) gameOversized = true;
        if (!gameOversized) {
            const std::size_t addition = line.text.size() + (line.newline ? 1U : 0U);
            if (addition > options.maximumGameBytes - std::min(options.maximumGameBytes, gameText.size())) {
                gameOversized = true;
                gameText.clear();
            } else {
                gameText.append(line.text);
                if (line.newline) gameText.push_back('\n');
                report.maximumBufferedGameBytes = std::max(report.maximumBufferedGameBytes, gameText.size());
            }
        }
        if (!headerBeforeMoves) scanner.scan(line.text);
    }
    if (input.bad()) {
        report.fatalError = DatabaseError{ErrorCode::InvalidPath, errno, "I/O error while reading PGN input file."};
        rollback();
        return report;
    }
    if (haveCurrent && !finalizeGame(reader.offset(), true)) return report;
    if (!checkpointComplete) (void)commitBatch(reader.offset(), true);
    return report;
}

PgnImportSourcesReport Database::recentPgnImportSources() const {
    PgnImportSourcesReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (schemaVersion_ < 6) return report;
    Statement query(handle_, "SELECT source_path,source_sha256,updated_at,completed FROM pgn_import_progress"
                             " ORDER BY updated_at DESC,source_path,source_sha256,record_limit LIMIT 20");
    if (!query.ready()) {
        report.error = query.error("Could not read the provenance of PGN imports");
        return report;
    }
    for (int step = sqlite3_step(query.get()); step != SQLITE_DONE; step = sqlite3_step(query.get())) {
        if (step != SQLITE_ROW) {
            report.sources.clear();
            report.error = query.error("Could not read the provenance of PGN imports");
            break;
        }
        const auto text = [&](int column) {
            const auto* value = sqlite3_column_text(query.get(), column);
            return value ? std::string(reinterpret_cast<const char*>(value),
                                       static_cast<std::size_t>(sqlite3_column_bytes(query.get(), column))) : std::string{};
        };
        report.sources.push_back({text(0), text(1), text(2), sqlite3_column_int(query.get(), 3) != 0});
    }
    return report;
}

} // namespace zelyrachess::database

