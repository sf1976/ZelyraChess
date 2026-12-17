#include "database/game_search.h"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <limits>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace zelyrachess::database {
namespace {

using Parameter = std::variant<std::string, std::int64_t>;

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
    [[nodiscard]] DatabaseError error(std::string action) const {
        action += ": ";
        action += db_ ? sqlite3_errmsg(db_) : "SQLite operation failed";
        return {ErrorCode::Sqlite, db_ ? sqlite3_errcode(db_) : SQLITE_ERROR, std::move(action)};
    }
    [[nodiscard]] sqlite3_stmt* get() const { return statement_; }
private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* statement_ = nullptr;
    int code_ = SQLITE_ERROR;
};

std::optional<DatabaseError> bind(Statement& statement, const std::vector<Parameter>& parameters) {
    int index = 1;
    for (const auto& parameter : parameters) {
        const int result = std::visit([&](const auto& value) {
            using Value = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<Value, std::string>)
                return sqlite3_bind_text64(statement.get(), index, value.data(), value.size(), SQLITE_TRANSIENT, SQLITE_UTF8);
            else
                return sqlite3_bind_int64(statement.get(), index, value);
        }, parameter);
        if (result != SQLITE_OK) return statement.error("Could not bind game search filter");
        ++index;
    }
    return std::nullopt;
}

std::string columnText(sqlite3_stmt* statement, int column) {
    const auto* text = sqlite3_column_text(statement, column);
    const int bytes = sqlite3_column_bytes(statement, column);
    if (!text || bytes <= 0) return {};
    return {reinterpret_cast<const char*>(text), static_cast<std::size_t>(bytes)};
}

std::optional<std::string> optionalText(sqlite3_stmt* statement, int column) {
    if (sqlite3_column_type(statement, column) == SQLITE_NULL) return std::nullopt;
    return columnText(statement, column);
}

bool validDate(const std::string& value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') return false;
    int year = 0, month = 0, day = 0;
    auto digits = [](std::string_view text, int& number) {
        if (!std::all_of(text.begin(), text.end(), [](unsigned char ch) { return std::isdigit(ch); })) return false;
        number = 0;
        for (const char digit : text) number = number * 10 + (digit - '0');
        return true;
    };
    if (!digits(std::string_view(value).substr(0, 4), year) ||
        !digits(std::string_view(value).substr(5, 2), month) ||
        !digits(std::string_view(value).substr(8, 2), day)) return false;
    return std::chrono::year_month_day{std::chrono::year{year},
        std::chrono::month{static_cast<unsigned>(month)}, std::chrono::day{static_cast<unsigned>(day)}}.ok();
}

std::optional<std::string> validate(const GameSearchOptions& options) {
    if (options.limit == 0 || options.limit > 10'000 || options.offset > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
        return "Search limit or offset is outside supported bounds.";
    if (options.playerName && (options.playerName->empty() || options.playerName->size() > 512))
        return "Player name must contain 1 to 512 bytes.";
    if (options.eventName && (options.eventName->empty() || options.eventName->size() > 512))
        return "Event name must contain 1 to 512 bytes.";
    if ((options.minimumElo && (*options.minimumElo < 0 || *options.minimumElo > 4000)) ||
        (options.maximumElo && (*options.maximumElo < 0 || *options.maximumElo > 4000)) ||
        (options.minimumElo && options.maximumElo && *options.minimumElo > *options.maximumElo))
        return "Elo range must be between 0 and 4000 and ordered from low to high.";
    if (options.eco && (options.eco->size() < 3 || options.eco->size() > 4 ||
        !std::all_of(options.eco->begin(), options.eco->end(), [](unsigned char ch) { return std::isalnum(ch); })))
        return "ECO code must contain three or four alphanumeric characters.";
    if ((options.dateFrom && !validDate(*options.dateFrom)) || (options.dateTo && !validDate(*options.dateTo)) ||
        (options.dateFrom && options.dateTo && *options.dateFrom > *options.dateTo))
        return "Date range must contain valid ordered ISO dates (YYYY-MM-DD).";
    if (options.result && *options.result != "1-0" && *options.result != "0-1" &&
        *options.result != "1/2-1/2" && *options.result != "*")
        return "Result must be 1-0, 0-1, 1/2-1/2, or *.";
    return std::nullopt;
}

std::string makeWhere(const GameSearchOptions& options, std::vector<Parameter>& parameters) {
    std::string where = " WHERE 1=1";
    if (options.playerName) {
        where += " AND (g.white_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE)"
                 " OR g.black_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE))";
        parameters.emplace_back(*options.playerName);
        parameters.emplace_back(*options.playerName);
    }
    if (options.minimumElo || options.maximumElo) {
        where += " AND ((g.white_elo IS NOT NULL AND 1=1";
        if (options.minimumElo) { where += " AND g.white_elo>=?"; parameters.emplace_back(static_cast<std::int64_t>(*options.minimumElo)); }
        if (options.maximumElo) { where += " AND g.white_elo<=?"; parameters.emplace_back(static_cast<std::int64_t>(*options.maximumElo)); }
        where += ") OR (g.black_elo IS NOT NULL AND 1=1";
        if (options.minimumElo) { where += " AND g.black_elo>=?"; parameters.emplace_back(static_cast<std::int64_t>(*options.minimumElo)); }
        if (options.maximumElo) { where += " AND g.black_elo<=?"; parameters.emplace_back(static_cast<std::int64_t>(*options.maximumElo)); }
        where += "))";
    }
    if (options.eco) {
        where += " AND g.eco=?";
        auto eco = *options.eco;
        std::transform(eco.begin(), eco.end(), eco.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        parameters.emplace_back(std::move(eco));
    }
    if (options.dateFrom) { where += " AND g.played_on>=?"; parameters.emplace_back(*options.dateFrom); }
    if (options.dateTo) { where += " AND g.played_on<=?"; parameters.emplace_back(*options.dateTo); }
    if (options.result) { where += " AND g.result=?"; parameters.emplace_back(*options.result); }
    if (options.eventName) {
        where += " AND g.event_id IN (SELECT e.id FROM events e WHERE e.name=? COLLATE NOCASE)";
        parameters.emplace_back(*options.eventName);
    }
    return where;
}

} // namespace

GameSearchReport Database::searchGames(const GameSearchOptions& options) const {
    GameSearchReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (const auto invalid = validate(options)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid};
        return report;
    }

    std::vector<Parameter> parameters;
    const auto where = makeWhere(options, parameters);
    Statement count(handle_, "SELECT count(*) FROM games g" + where);
    if (!count.ready()) { report.error = count.error("Could not prepare game count query"); return report; }
    if (const auto failure = bind(count, parameters)) { report.error = failure; return report; }
    if (sqlite3_step(count.get()) != SQLITE_ROW) { report.error = count.error("Could not count matching games"); return report; }
    report.totalMatches = sqlite3_column_int64(count.get(), 0);

    std::string sql =
        "SELECT g.id,g.played_on,wp.name,bp.name,g.white_elo,g.black_elo,g.eco,e.name,g.round,g.result "
        "FROM games g LEFT JOIN players wp ON wp.id=g.white_player_id "
        "LEFT JOIN players bp ON bp.id=g.black_player_id LEFT JOIN events e ON e.id=g.event_id" + where +
        " ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC LIMIT ? OFFSET ?";
    Statement query(handle_, sql);
    if (!query.ready()) { report.error = query.error("Could not prepare game search"); return report; }
    if (const auto failure = bind(query, parameters)) { report.error = failure; return report; }
    const int firstPaginationIndex = static_cast<int>(parameters.size()) + 1;
    if (sqlite3_bind_int64(query.get(), firstPaginationIndex, static_cast<sqlite3_int64>(options.limit)) != SQLITE_OK ||
        sqlite3_bind_int64(query.get(), firstPaginationIndex + 1, static_cast<sqlite3_int64>(options.offset)) != SQLITE_OK) {
        report.error = query.error("Could not bind game search pagination");
        return report;
    }
    while (true) {
        const int code = sqlite3_step(query.get());
        if (code == SQLITE_DONE) break;
        if (code != SQLITE_ROW) { report.error = query.error("Could not read matching games"); report.games.clear(); return report; }
        GameSummary game;
        game.id = sqlite3_column_int64(query.get(), 0);
        game.playedOn = optionalText(query.get(), 1);
        game.white = optionalText(query.get(), 2);
        game.black = optionalText(query.get(), 3);
        if (sqlite3_column_type(query.get(), 4) != SQLITE_NULL) game.whiteElo = sqlite3_column_int(query.get(), 4);
        if (sqlite3_column_type(query.get(), 5) != SQLITE_NULL) game.blackElo = sqlite3_column_int(query.get(), 5);
        game.eco = optionalText(query.get(), 6);
        game.event = optionalText(query.get(), 7);
        game.round = optionalText(query.get(), 8);
        game.result = columnText(query.get(), 9);
        report.games.push_back(std::move(game));
    }
    return report;
}

} // namespace zelyrachess::database
