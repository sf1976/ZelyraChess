#include "database/game_search.h"
#include "core/notation/pgn.h"

#include <sqlite3.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <fcntl.h>
#include <limits>
#include <memory>
#include <new>
#include <queue>
#include <system_error>
#include <string_view>
#include <unistd.h>
#include <utility>
#include <type_traits>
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

std::optional<DatabaseError> bindParameters(Statement& statement, const std::vector<Parameter>& parameters) {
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

bool samePath(const std::filesystem::path& left, const std::filesystem::path& right) {
    std::error_code ec;
    if (std::filesystem::exists(left, ec) && !ec && std::filesystem::exists(right, ec) && !ec)
        return std::filesystem::equivalent(left, right, ec) && !ec;
    const auto absoluteLeft = std::filesystem::absolute(left, ec).lexically_normal();
    if (ec) return left.lexically_normal() == right.lexically_normal();
    const auto absoluteRight = std::filesystem::absolute(right, ec).lexically_normal();
    return ec ? absoluteLeft == right.lexically_normal() : absoluteLeft == absoluteRight;
}

std::string readOnlyUri(const std::filesystem::path& absolutePath) {
    std::string uri = "file:";
    constexpr char hex[] = "0123456789ABCDEF";
    for (const unsigned char byte : absolutePath.native()) {
        if ((byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
            (byte >= '0' && byte <= '9') || byte == '/' || byte == '-' || byte == '_' || byte == '.') {
            uri += static_cast<char>(byte);
        } else {
            uri += '%';
            uri += hex[byte >> 4];
            uri += hex[byte & 15];
        }
    }
    return uri + "?mode=ro";
}

struct StagedExport final {
    std::filesystem::path path;
    int descriptor = -1;

    ~StagedExport() { discard(); }
    void discard() noexcept {
        if (descriptor >= 0) {
            ::close(descriptor);
            descriptor = -1;
        }
        if (!path.empty()) {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
            path.clear();
        }
    }
};

bool needsPgnFilter(const GameSearchCriteria& options) {
    return options.hasComments || options.hasVariations || options.tagName;
}

bool needsSiteDecoder(const GameSearchOptions& options) {
    return options.site || options.sort == GameSearchSort::Site || std::ranges::any_of(options.rules, [](const auto& rule) {
        return rule.field == GameSearchField::Site;
    });
}

bool hasPgnComments(const notation::PgnLine& line) {
    if (!line.leadingComments.empty()) return true;
    return std::ranges::any_of(line.plies, [](const auto& ply) {
        return !ply.comments.empty() || std::ranges::any_of(ply.variations, hasPgnComments);
    });
}

std::string_view valueText(sqlite3_value* value) {
    const auto* text = sqlite3_value_text(value);
    if (!text) return {};
    return {reinterpret_cast<const char*>(text), static_cast<std::size_t>(sqlite3_value_bytes(value))};
}

// Optional PGN criteria decode each candidate once, using the same parser as import.
void matchesPgn(sqlite3_context* context, int, sqlite3_value** arguments) noexcept {
    try {
        const auto parsed = notation::parsePgn(valueText(arguments[0]));
        if (!parsed) return sqlite3_result_null(context);
        const auto& game = *parsed.game;
        const int comments = sqlite3_value_int(arguments[1]);
        const int variations = sqlite3_value_int(arguments[2]);
        const auto tagName = valueText(arguments[3]);
        if (comments >= 0 && hasPgnComments(game.mainline) != (comments == 1))
            return sqlite3_result_int(context, 0);
        if (variations >= 0 && std::ranges::any_of(game.mainline.plies,
                [](const auto& ply) { return !ply.variations.empty(); }) != (variations == 1))
            return sqlite3_result_int(context, 0);
        if (tagName.empty()) return sqlite3_result_int(context, 1);
        const bool compareValue = sqlite3_value_type(arguments[4]) != SQLITE_NULL;
        const auto tagValue = valueText(arguments[4]);
        sqlite3_result_int(context, std::ranges::any_of(game.tags, [&](const auto& tag) {
            return tag.name == tagName && (!compareValue || tag.value == tagValue);
        }));
    } catch (const std::bad_alloc&) {
        sqlite3_result_error_nomem(context);
    } catch (...) {
        sqlite3_result_error(context, "Could not inspect stored PGN", -1);
    }
}

// Some older or partial PGNs have a Site tag but no Event row.
void pgnSite(sqlite3_context* context, int, sqlite3_value** arguments) noexcept {
    try {
        const auto parsed = notation::parsePgn(valueText(arguments[0]));
        if (!parsed) return sqlite3_result_null(context);
        const auto& tags = parsed.game->tags;
        const auto site = std::ranges::find(tags, "Site", &notation::PgnTag::name);
        if (site == tags.end()) return sqlite3_result_null(context);
        sqlite3_result_text64(context, site->value.data(), site->value.size(), SQLITE_TRANSIENT, SQLITE_UTF8);
    } catch (const std::bad_alloc&) {
        sqlite3_result_error_nomem(context);
    } catch (...) {
        sqlite3_result_error(context, "Could not inspect stored PGN site", -1);
    }
}

std::optional<DatabaseError> preparePgnFilter(sqlite3* db, const GameSearchOptions& options) {
    constexpr int flags = SQLITE_UTF8 | SQLITE_DETERMINISTIC | SQLITE_DIRECTONLY;
    int code = SQLITE_OK;
    if (needsPgnFilter(options) || std::ranges::any_of(options.rules, [](const auto& rule) {
            return rule.field == GameSearchField::Tag || rule.field == GameSearchField::Comments || rule.field == GameSearchField::Variations;
        })) code = sqlite3_create_function_v2(db, "zelyra_matches_pgn", 5,
        flags, nullptr, matchesPgn, nullptr, nullptr, nullptr);
    if (code == SQLITE_OK && needsSiteDecoder(options)) code = sqlite3_create_function_v2(db, "zelyra_pgn_site", 1,
        flags, nullptr, pgnSite, nullptr, nullptr, nullptr);
    if (code == SQLITE_OK) return std::nullopt;
    return DatabaseError{ErrorCode::Sqlite, code, "Could not initialize PGN search: " + std::string(sqlite3_errmsg(db))};
}

class SearchProgress final {
public:
    SearchProgress(sqlite3* db, const std::atomic_bool* stop) : db_(stop ? db : nullptr), stop_(stop) {
        if (db_) sqlite3_progress_handler(db_, 1000, [](void* data) -> int {
            return static_cast<const SearchProgress*>(data)->stop_->load(std::memory_order_relaxed);
        }, this);
    }
    ~SearchProgress() { if (db_) sqlite3_progress_handler(db_, 0, nullptr, nullptr); }
    SearchProgress(const SearchProgress&) = delete;
    SearchProgress& operator=(const SearchProgress&) = delete;
private:
    sqlite3* db_;
    const std::atomic_bool* stop_;
};

std::optional<std::string> validateCriteria(const GameSearchCriteria& options) {
    if (options.playerName && (options.playerName->empty() || options.playerName->size() > 512))
        return "Player name must contain 1 to 512 bytes.";
    if (options.eventName && (options.eventName->empty() || options.eventName->size() > 512))
        return "Event name must contain 1 to 512 bytes.";
    const auto validText = [](const std::optional<std::string>& text) {
        return !text || (!text->empty() && text->size() <= 512 && text->find('\0') == std::string::npos);
    };
    if (!validText(options.site) || !validText(options.round)) return "Site and round must contain 1 to 512 bytes.";
    if ((options.minimumPlies && *options.minimumPlies < 0) || (options.maximumPlies && *options.maximumPlies < 0) ||
        (options.minimumPlies && options.maximumPlies && *options.minimumPlies > *options.maximumPlies))
        return "Main line length must be a nonnegative ordered range.";
    if (!validText(options.tagName) || (options.tagValue && (!options.tagName || options.tagValue->size() > 65536 ||
            options.tagValue->find('\0') != std::string::npos)))
        return "PGN tag search requires a tag name and supports values up to 64 KiB.";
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

std::optional<GameSearchCriteria> criteriaForRule(const GameSearchRule& rule) {
    using Field = GameSearchField;
    if (rule.value.empty() || rule.value.size() > 65536 || rule.value.find('\0') != std::string::npos) return std::nullopt;
    GameSearchCriteria filter;
    switch (rule.field) {
    case Field::Player: filter.playerName = rule.value; break;
    case Field::Event: filter.eventName = rule.value; break;
    case Field::Site: filter.site = rule.value; break;
    case Field::Round: filter.round = rule.value; break;
    case Field::Eco: filter.eco = rule.value; break;
    case Field::DateFrom: filter.dateFrom = rule.value; break;
    case Field::DateTo: filter.dateTo = rule.value; break;
    case Field::Result: filter.result = rule.value; break;
    case Field::MinimumElo: case Field::MaximumElo: case Field::MinimumPlies: case Field::MaximumPlies: {
        int number = 0;
        const auto* end = rule.value.data() + rule.value.size();
        const auto parsed = std::from_chars(rule.value.data(), end, number);
        if (parsed.ec != std::errc{} || parsed.ptr != end) return std::nullopt;
        if (rule.field == Field::MinimumElo) filter.minimumElo = number;
        else if (rule.field == Field::MaximumElo) filter.maximumElo = number;
        else if (rule.field == Field::MinimumPlies) filter.minimumPlies = number;
        else filter.maximumPlies = number;
        break;
    }
    case Field::Comments: case Field::Variations:
        if (rule.value != "1" && rule.value != "0") return std::nullopt;
        if (rule.field == Field::Comments) filter.hasComments = rule.value == "1";
        else filter.hasVariations = rule.value == "1";
        break;
    case Field::Tag: {
        const auto equals = rule.value.find('=');
        filter.tagName = rule.value.substr(0, equals);
        if (equals != std::string::npos) filter.tagValue = rule.value.substr(equals + 1);
        break;
    }
    default: return std::nullopt;
    }
    return filter;
}

std::optional<std::string> validate(const GameSearchOptions& options) {
    if (options.limit == 0 || options.limit > 10'000 || options.offset > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
        return "Search limit or offset is outside supported bounds.";
    if (options.rules.size() > 16 || options.sort < GameSearchSort::Source || options.sort > GameSearchSort::Length)
        return "The sort column or number of filter rules is unsupported.";
    if (const auto invalid = validateCriteria(options)) return invalid;
    for (std::size_t index = 0; index < options.rules.size(); ++index) {
        const auto& rule = options.rules[index];
        const auto criteria = criteriaForRule(rule);
        const auto prefix = "Rule " + std::to_string(index + 1) + ": ";
        if (!criteria || rule.join < GameSearchJoin::And || rule.join > GameSearchJoin::AndNot)
            return prefix + "invalid rule or value.";
        if (const auto invalid = validateCriteria(*criteria)) return prefix + *invalid;
    }
    return std::nullopt;
}

std::string makePredicate(const GameSearchCriteria& options, std::vector<Parameter>& parameters) {
    std::string where = "1=1";
    const auto playerCond = [&](const std::string& col, const std::string& name) {
        if (options.playerSubstringMatch) {
            where += " AND " + col + " IN (SELECT p.id FROM players p WHERE p.name LIKE ? COLLATE NOCASE)";
            parameters.emplace_back("%" + name + "%");
        } else {
            where += " AND " + col + " IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE)";
            parameters.emplace_back(name);
        }
    };
    if (options.playerName) {
        if (options.playerSubstringMatch) {
            where += " AND (g.white_player_id IN (SELECT p.id FROM players p WHERE p.name LIKE ? COLLATE NOCASE)"
                     " OR g.black_player_id IN (SELECT p.id FROM players p WHERE p.name LIKE ? COLLATE NOCASE))";
            parameters.emplace_back("%" + *options.playerName + "%");
            parameters.emplace_back("%" + *options.playerName + "%");
        } else {
            where += " AND (g.white_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE)"
                     " OR g.black_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE))";
            parameters.emplace_back(*options.playerName);
            parameters.emplace_back(*options.playerName);
        }
    }
    if (options.whitePlayerName) playerCond("g.white_player_id", *options.whitePlayerName);
    if (options.blackPlayerName) playerCond("g.black_player_id", *options.blackPlayerName);
    if (options.opponentName) {
        if (options.playerSubstringMatch) {
            where += " AND (g.white_player_id IN (SELECT p.id FROM players p WHERE p.name LIKE ? COLLATE NOCASE)"
                     " OR g.black_player_id IN (SELECT p.id FROM players p WHERE p.name LIKE ? COLLATE NOCASE))";
            parameters.emplace_back("%" + *options.opponentName + "%");
            parameters.emplace_back("%" + *options.opponentName + "%");
        } else {
            where += " AND (g.white_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE)"
                     " OR g.black_player_id IN (SELECT p.id FROM players p WHERE p.name=? COLLATE NOCASE))";
            parameters.emplace_back(*options.opponentName);
            parameters.emplace_back(*options.opponentName);
        }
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
    if (options.minimumTournamentCategory || options.maximumTournamentCategory) {
        where += " AND g.white_elo IS NOT NULL AND g.black_elo IS NOT NULL";
        if (options.minimumTournamentCategory) {
            const int minAvg = 2251 + (std::max(1, *options.minimumTournamentCategory) - 1) * 25;
            where += " AND ((g.white_elo + g.black_elo) / 2.0) >= ?";
            parameters.emplace_back(static_cast<std::int64_t>(minAvg));
        }
        if (options.maximumTournamentCategory) {
            const int maxAvg = 2275 + (std::max(1, *options.maximumTournamentCategory) - 1) * 25;
            where += " AND ((g.white_elo + g.black_elo) / 2.0) <= ?";
            parameters.emplace_back(static_cast<std::int64_t>(maxAvg));
        }
    }
    if (options.eco) {
        where += " AND g.eco=?";
        auto eco = *options.eco;
        std::transform(eco.begin(), eco.end(), eco.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        parameters.emplace_back(std::move(eco));
    }
    if (options.ecoPrefix && !options.ecoPrefix->empty()) {
        where += " AND g.eco LIKE ?";
        auto prefix = *options.ecoPrefix;
        std::transform(prefix.begin(), prefix.end(), prefix.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        parameters.emplace_back(prefix + "%");
    }
    if (options.dateFrom) { where += " AND g.played_on>=?"; parameters.emplace_back(*options.dateFrom); }
    if (options.dateTo) { where += " AND g.played_on<=?"; parameters.emplace_back(*options.dateTo); }
    if (options.result) { where += " AND g.result=?"; parameters.emplace_back(*options.result); }
    if (options.eventName) {
        where += " AND g.event_id IN (SELECT e.id FROM events e WHERE e.name=? COLLATE NOCASE)";
        parameters.emplace_back(*options.eventName);
    }
    if (options.site) {
        where += " AND (g.event_id IN (SELECT e.id FROM events e WHERE e.site=? COLLATE NOCASE)"
                 " OR (NOT EXISTS (SELECT 1 FROM events e WHERE e.id=g.event_id AND e.site IS NOT NULL)"
                 " AND zelyra_pgn_site(g.pgn)=? COLLATE NOCASE))";
        parameters.emplace_back(*options.site);
        parameters.emplace_back(*options.site);
    }
    if (options.round) { where += " AND g.round=? COLLATE NOCASE"; parameters.emplace_back(*options.round); }
    if (options.minimumPlies) { where += " AND g.ply_count>=?"; parameters.emplace_back(*options.minimumPlies); }
    if (options.maximumPlies) { where += " AND g.ply_count<=?"; parameters.emplace_back(*options.maximumPlies); }
    if (needsPgnFilter(options)) {
        where += options.tagValue ? " AND zelyra_matches_pgn(g.pgn,?,?,?,?)" : " AND zelyra_matches_pgn(g.pgn,?,?,?,NULL)";
        parameters.emplace_back(static_cast<std::int64_t>(options.hasComments ? *options.hasComments : -1));
        parameters.emplace_back(static_cast<std::int64_t>(options.hasVariations ? *options.hasVariations : -1));
        parameters.emplace_back(options.tagName.value_or(""));
        if (options.tagValue) parameters.emplace_back(*options.tagValue);
    }
    return where;
}

std::string makeWhere(const GameSearchOptions& options, std::vector<Parameter>& parameters, int schemaVersion) {
    auto expression = makePredicate(options, parameters);
    for (const auto& rule : options.rules) {
        // All callers validate the rules before compiling a predicate.
        auto predicate = makePredicate(*criteriaForRule(rule), parameters);
        if (rule.join == GameSearchJoin::AndNot) predicate = "NOT COALESCE((" + predicate + "),0)";
        if (expression == "1=1") expression = std::move(predicate);
        else expression = "(" + expression + ")" + (rule.join == GameSearchJoin::Or ? " OR (" : " AND (") + predicate + ")";
        expression = "(" + expression + ")";
    }
    if (schemaVersion >= 8 && !options.includeDeleted) {
        expression = "(g.deleted_at IS NULL) AND (" + expression + ")";
    }
    return " WHERE " + expression;
}

std::string sortColumn(GameSearchSort sort, const std::string& siteColumn) {
    switch (sort) {
    case GameSearchSort::White: return "wp.name";
    case GameSearchSort::Black: return "bp.name";
    case GameSearchSort::Result: return "g.result";
    case GameSearchSort::Event: return "e.name";
    case GameSearchSort::Site: return siteColumn;
    case GameSearchSort::Round: return "g.round";
    case GameSearchSort::Eco: return "g.eco";
    case GameSearchSort::Length: return "g.ply_count";
    case GameSearchSort::Source: case GameSearchSort::Date: return "g.played_on";
    }
    return "g.played_on";
}

template<class Value>
int compareKnown(const std::optional<Value>& a, const std::optional<Value>& b, bool descending) {
    if (!a || !b) return a.has_value() ? -1 : (b.has_value() ? 1 : 0);
    if (*a == *b) return 0;
    return (*a < *b) != descending ? -1 : 1;
}

int compareGames(const GameSummary& a, const GameSummary& b, const GameSearchOptions& options) {
    const bool desc = options.descending;
    switch (options.sort) {
    case GameSearchSort::White: return compareKnown(a.white, b.white, desc);
    case GameSearchSort::Black: return compareKnown(a.black, b.black, desc);
    case GameSearchSort::Result: return a.result == b.result ? 0 : ((a.result < b.result) != desc ? -1 : 1);
    case GameSearchSort::Event: return compareKnown(a.event, b.event, desc);
    case GameSearchSort::Site: return compareKnown(a.site, b.site, desc);
    case GameSearchSort::Round: return compareKnown(a.round, b.round, desc);
    case GameSearchSort::Eco: return compareKnown(a.eco, b.eco, desc);
    case GameSearchSort::Length: return a.plyCount == b.plyCount ? 0 : ((a.plyCount < b.plyCount) != desc ? -1 : 1);
    case GameSearchSort::Source: return compareKnown(a.playedOn, b.playedOn, true);
    case GameSearchSort::Date: return compareKnown(a.playedOn, b.playedOn, desc);
    }
    return 0;
}

} // namespace

std::optional<DatabaseError> Database::saveGameFilter(std::string_view name, const GameSearchOptions& options) {
    if (!handle_) return DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
    if (name.empty() || name.size() > 128 || name.find('\0') != std::string_view::npos)
        return DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Filter name must contain 1 to 128 bytes."};
    if (const auto invalid = validate(options))
        return DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid};
    if (needsPgnFilter(options) || options.site || options.round || options.minimumPlies || options.maximumPlies || !options.rules.empty())
        return DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Saved filters do not yet support these criteria."};
    constexpr const char* sql =
        "INSERT INTO saved_game_filters(name,player_name,minimum_elo,maximum_elo,eco,date_from,date_to,result,event_name) "
        "VALUES(?,?,?,?,?,?,?,?,?) ON CONFLICT(name) DO UPDATE SET player_name=excluded.player_name,"
        "minimum_elo=excluded.minimum_elo,maximum_elo=excluded.maximum_elo,eco=excluded.eco,"
        "date_from=excluded.date_from,date_to=excluded.date_to,result=excluded.result,event_name=excluded.event_name";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(handle_, sql, -1, &statement, nullptr) != SQLITE_OK)
        return DatabaseError{ErrorCode::Sqlite, sqlite3_errcode(handle_), "Could not prepare saved-filter update: " + std::string(sqlite3_errmsg(handle_))};
    const auto bindText = [&](int index, const std::optional<std::string>& value) {
        return value ? sqlite3_bind_text64(statement, index, value->data(), value->size(), SQLITE_TRANSIENT, SQLITE_UTF8)
                     : sqlite3_bind_null(statement, index);
    };
    const auto bindInt = [&](int index, const std::optional<int>& value) {
        return value ? sqlite3_bind_int(statement, index, *value) : sqlite3_bind_null(statement, index);
    };
    std::string ownedName(name);
    int code = sqlite3_bind_text64(statement, 1, ownedName.data(), ownedName.size(), SQLITE_TRANSIENT, SQLITE_UTF8);
    if (code == SQLITE_OK) code = bindText(2, options.playerName);
    if (code == SQLITE_OK) code = bindInt(3, options.minimumElo);
    if (code == SQLITE_OK) code = bindInt(4, options.maximumElo);
    if (code == SQLITE_OK) code = bindText(5, options.eco);
    if (code == SQLITE_OK) code = bindText(6, options.dateFrom);
    if (code == SQLITE_OK) code = bindText(7, options.dateTo);
    if (code == SQLITE_OK) code = bindText(8, options.result);
    if (code == SQLITE_OK) code = bindText(9, options.eventName);
    if (code == SQLITE_OK) code = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (code != SQLITE_DONE)
        return DatabaseError{ErrorCode::Sqlite, code, "Could not save search filter: " + std::string(sqlite3_errmsg(handle_))};
    return std::nullopt;
}

SavedGameFilterReport Database::savedGameFilters() const {
    SavedGameFilterReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    constexpr const char* sql = "SELECT id,name,player_name,minimum_elo,maximum_elo,eco,date_from,date_to,result,event_name "
                                "FROM saved_game_filters ORDER BY name COLLATE NOCASE,id";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(handle_, sql, -1, &statement, nullptr) != SQLITE_OK) {
        report.error = DatabaseError{ErrorCode::Sqlite, sqlite3_errcode(handle_), "Could not read saved filters: " + std::string(sqlite3_errmsg(handle_))};
        return report;
    }
    auto text = [statement](int index) -> std::optional<std::string> {
        if (sqlite3_column_type(statement, index) == SQLITE_NULL) return std::nullopt;
        const auto* value = sqlite3_column_text(statement, index);
        const int length = sqlite3_column_bytes(statement, index);
        return std::string(reinterpret_cast<const char*>(value), static_cast<std::size_t>(std::max(length, 0)));
    };
    while (true) {
        const int code = sqlite3_step(statement);
        if (code == SQLITE_DONE) break;
        if (code != SQLITE_ROW) {
            report.filters.clear();
            report.error = DatabaseError{ErrorCode::Sqlite, code, "Could not read saved filters: " + std::string(sqlite3_errmsg(handle_))};
            break;
        }
        SavedGameFilter filter;
        filter.id = sqlite3_column_int64(statement, 0);
        const auto filterName = text(1);
        filter.name = filterName.value_or("");
        filter.options.playerName = text(2);
        if (sqlite3_column_type(statement, 3) != SQLITE_NULL) filter.options.minimumElo = sqlite3_column_int(statement, 3);
        if (sqlite3_column_type(statement, 4) != SQLITE_NULL) filter.options.maximumElo = sqlite3_column_int(statement, 4);
        filter.options.eco = text(5);
        filter.options.dateFrom = text(6);
        filter.options.dateTo = text(7);
        filter.options.result = text(8);
        filter.options.eventName = text(9);
        if (const auto invalid = validate(filter.options); invalid || filter.id <= 0 || filter.name.empty()) {
            report.filters.clear();
            report.error = DatabaseError{ErrorCode::CorruptDatabase, SQLITE_CORRUPT, "Saved filter contains invalid criteria."};
            break;
        }
        report.filters.push_back(std::move(filter));
    }
    sqlite3_finalize(statement);
    return report;
}

std::optional<DatabaseError> Database::deleteGameFilter(std::int64_t id) {
    if (!handle_) return DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
    if (id <= 0) return DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Saved-filter ID must be positive."};
    Statement statement(handle_, "DELETE FROM saved_game_filters WHERE id=?");
    if (!statement.ready()) return statement.error("Could not prepare saved-filter deletion");
    if (sqlite3_bind_int64(statement.get(), 1, id) != SQLITE_OK || sqlite3_step(statement.get()) != SQLITE_DONE)
        return statement.error("Could not delete saved filter");
    if (sqlite3_changes(handle_) == 0)
        return DatabaseError{ErrorCode::InvalidArgument, SQLITE_NOTFOUND, "Saved filter does not exist."};
    return std::nullopt;
}

PgnExportReport Database::exportPgnFile(const std::filesystem::path& destination,
                                        const GameSearchOptions& options,
                                        const PgnExportOptions& exportOptions) {
    PgnExportReport report;
    const auto fail = [&](ErrorCode code, int sqliteCode, std::string message) {
        report.error = DatabaseError{code, sqliteCode, std::move(message)};
    };
    if (!handle_) { fail(ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."); return report; }
    if (destination.empty() || samePath(path_, destination)) {
        fail(ErrorCode::InvalidPath, SQLITE_MISUSE, "PGN export destination must be a non-empty path distinct from the database.");
        return report;
    }
    if (exportOptions.maximumOutputBytes == 0) {
        fail(ErrorCode::InvalidArgument, SQLITE_MISUSE, "PGN export size limit must be positive.");
        return report;
    }
    if (const auto invalid = validate(options)) { fail(ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid); return report; }
    if (const auto failure = preparePgnFilter(handle_, options)) { report.error = failure; return report; }

    std::vector<Parameter> parameters;
    const auto where = makeWhere(options, parameters, schemaVersion_);
    Statement query(handle_, "SELECT g.pgn FROM games g LEFT JOIN players wp ON wp.id=g.white_player_id "
                             "LEFT JOIN players bp ON bp.id=g.black_player_id LEFT JOIN events e ON e.id=g.event_id" + where +
                             " ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC");
    if (!query.ready()) { fail(ErrorCode::Sqlite, sqlite3_errcode(handle_), "Could not prepare PGN export query: " + std::string(sqlite3_errmsg(handle_))); return report; }
    if (const auto bindError = bindParameters(query, parameters)) { report.error = bindError; return report; }

    const auto parent = destination.has_parent_path() ? destination.parent_path() : std::filesystem::current_path();
    std::error_code fsError;
    if (!std::filesystem::is_directory(parent, fsError) || fsError) {
        fail(ErrorCode::InvalidPath, fsError.value(), "PGN export directory does not exist."); return report;
    }
    static std::atomic<std::uint64_t> temporarySequence{0};
    StagedExport staged;
    for (int attempt = 0; attempt < 100; ++attempt) {
        auto temporary = destination;
        temporary += ".zelyra-export-" + std::to_string(static_cast<long long>(::getpid())) + "-" +
                     std::to_string(temporarySequence.fetch_add(1, std::memory_order_relaxed));
        const int descriptor = ::open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (descriptor >= 0) {
            staged.path = std::move(temporary);
            staged.descriptor = descriptor;
            break;
        }
        if (errno != EEXIST) break;
    }
    if (staged.descriptor < 0) { fail(ErrorCode::Backup, errno, "Could not create a private temporary PGN file."); return report; }
    const auto writeAll = [&](std::string_view bytes) -> bool {
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            const auto written = ::write(staged.descriptor, bytes.data() + offset, bytes.size() - offset);
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) return false;
            offset += static_cast<std::size_t>(written);
        }
        return true;
    };
    std::uint64_t total = 0;
    bool previousEndsWithNewline = false;
    while (true) {
        bool cancel = false;
        try {
            cancel = exportOptions.shouldCancel && exportOptions.shouldCancel(report.gamesWritten);
        } catch (...) {
            fail(ErrorCode::InvalidArgument, SQLITE_ABORT, "PGN export cancellation callback failed.");
            return report;
        }
        if (cancel) {
            report.cancelled = true;
            return report;
        }
        const int code = sqlite3_step(query.get());
        if (code == SQLITE_DONE) break;
        if (code != SQLITE_ROW) {
            fail(ErrorCode::Sqlite, code, "Could not read PGN export data: " + std::string(sqlite3_errmsg(handle_)));
            return report;
        }
        const auto* data = sqlite3_column_text(query.get(), 0);
        const int length = sqlite3_column_bytes(query.get(), 0);
        if (!data || length <= 0) continue;
        const std::string_view pgn(reinterpret_cast<const char*>(data), static_cast<std::size_t>(length));
        const std::uint64_t separatorBytes = report.gamesWritten == 0 ? 0 : (previousEndsWithNewline ? 1 : 2);
        if (pgn.size() > exportOptions.maximumOutputBytes - total ||
            separatorBytes > exportOptions.maximumOutputBytes - total - pgn.size()) {
            fail(ErrorCode::InvalidArgument, SQLITE_TOOBIG, "PGN export exceeds the configured output size limit.");
            return report;
        }
        if (report.gamesWritten > 0) {
            const std::string_view separator = previousEndsWithNewline ? "\n" : "\n\n";
            if (!writeAll(separator)) { fail(ErrorCode::Backup, errno, "Could not write PGN export separator."); return report; }
            total += separator.size();
        }
        if (!writeAll(pgn)) { fail(ErrorCode::Backup, errno, "Could not write PGN export data."); return report; }
        total += pgn.size();
        previousEndsWithNewline = pgn.back() == '\n';
        ++report.gamesWritten;
    }
    if (report.gamesWritten > 0 && !previousEndsWithNewline) {
        if (total >= exportOptions.maximumOutputBytes || !writeAll("\n")) {
            fail(total >= exportOptions.maximumOutputBytes ? ErrorCode::InvalidArgument : ErrorCode::Backup,
                 total >= exportOptions.maximumOutputBytes ? SQLITE_TOOBIG : errno,
                 total >= exportOptions.maximumOutputBytes ? "PGN export exceeds the configured output size limit."
                                                           : "Could not terminate final PGN record.");
            return report;
        }
        ++total;
    }
    if (::fsync(staged.descriptor) != 0) { fail(ErrorCode::Backup, errno, "Could not flush PGN export data."); return report; }
    if (::close(staged.descriptor) != 0) { staged.descriptor = -1; fail(ErrorCode::Backup, errno, "Could not close PGN export data."); return report; }
    staged.descriptor = -1;
    if (::rename(staged.path.c_str(), destination.c_str()) != 0) {
        fail(ErrorCode::Backup, errno, "Could not atomically install PGN export."); return report;
    }
    staged.path.clear();
    report.bytesWritten = total;
    return report;
}

PgnVisitReport Database::visitGamePgns(const GameSearchOptions& options,
    const std::function<bool(std::int64_t gameId, std::string_view pgn)>& visitor, const std::atomic_bool* stop) const {
    PgnVisitReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (!visitor) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "PGN visitor callback is empty."};
        return report;
    }
    if (const auto invalid = validate(options)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid};
        return report;
    }
    if (const auto failure = preparePgnFilter(handle_, options)) { report.error = failure; return report; }
    const SearchProgress progress(handle_, stop);
    std::vector<Parameter> parameters;
    const auto where = makeWhere(options, parameters, schemaVersion_);
    Statement query(handle_, "SELECT g.id,g.pgn FROM games g LEFT JOIN players wp ON wp.id=g.white_player_id "
                             "LEFT JOIN players bp ON bp.id=g.black_player_id LEFT JOIN events e ON e.id=g.event_id" + where +
                             " ORDER BY g.played_on IS NULL ASC,g.played_on DESC,g.id DESC");
    if (!query.ready()) {
        report.error = query.error("Could not prepare PGN visitor query");
        return report;
    }
    if (const auto failure = bindParameters(query, parameters)) {
        report.error = failure;
        return report;
    }
    while (true) {
        const int code = sqlite3_step(query.get());
        if (code == SQLITE_DONE) break;
        if (code != SQLITE_ROW) {
            if (stop && stop->load(std::memory_order_relaxed)) report.cancelled = true;
            else report.error = query.error("Could not read PGN visitor result");
            return report;
        }
        const auto* data = sqlite3_column_text(query.get(), 1);
        const int length = sqlite3_column_bytes(query.get(), 1);
        const std::string_view pgn = data && length > 0
            ? std::string_view(reinterpret_cast<const char*>(data), static_cast<std::size_t>(length))
            : std::string_view{};
        bool keepGoing = false;
        try {
            keepGoing = visitor(sqlite3_column_int64(query.get(), 0), pgn);
        } catch (...) {
            report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_ABORT, "PGN visitor callback failed."};
            return report;
        }
        if (!keepGoing) {
            report.cancelled = true;
            return report;
        }
        ++report.gamesVisited;
    }
    return report;
}

GameSearchReport Database::searchGames(const GameSearchOptions& options, const std::atomic_bool* stop, bool countMatches) const {
    GameSearchReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (const auto invalid = validate(options)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid};
        return report;
    }
    if (const auto failure = preparePgnFilter(handle_, options)) { report.error = failure; return report; }
    const SearchProgress progress(handle_, stop);

    std::vector<Parameter> parameters;
    const auto where = makeWhere(options, parameters, schemaVersion_);
    std::optional<Statement> count;
    if (countMatches) {
        count.emplace(handle_, "SELECT count(*) FROM games g" + where);
        if (!count->ready()) { report.error = count->error("Could not prepare game count query"); return report; }
        if (const auto failure = bindParameters(*count, parameters)) { report.error = failure; return report; }
        if (sqlite3_step(count->get()) != SQLITE_ROW) { report.error = count->error("Could not count matching games"); return report; }
        report.totalMatches = sqlite3_column_int64(count->get(), 0);
    }

    const std::string siteColumn = needsSiteDecoder(options) ? "COALESCE(e.site,zelyra_pgn_site(g.pgn))" : "e.site";
    const std::string select =
        " SELECT g.id,g.played_on,wp.name,bp.name,g.white_elo,g.black_elo,g.eco,e.name,g.round,g.result," + siteColumn + ",g.ply_count";
    const std::string joins = " LEFT JOIN players wp ON wp.id=g.white_player_id"
        " LEFT JOIN players bp ON bp.id=g.black_player_id LEFT JOIN events e ON e.id=g.event_id";
    const auto column = sortColumn(options.sort, siteColumn);
    const bool desc = options.sort == GameSearchSort::Source || options.descending;
    const auto order = " ORDER BY " + column + " IS NULL ASC," + column + (desc ? " DESC" : " ASC") + ",g.id DESC";
    // Date and source order can select the page before looking up display metadata.
    const std::string sql = options.sort == GameSearchSort::Date || options.sort == GameSearchSort::Source
        ? "WITH page AS MATERIALIZED (SELECT g.id FROM games g" + where + order + " LIMIT ? OFFSET ?)" + select +
            " FROM page JOIN games g ON g.id=page.id" + joins + order
        : select + " FROM games g" + joins + where + order + " LIMIT ? OFFSET ?";
    Statement query(handle_, sql);
    if (!query.ready()) { report.error = query.error("Could not prepare game search"); return report; }
    if (const auto failure = bindParameters(query, parameters)) { report.error = failure; return report; }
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
        game.site = optionalText(query.get(), 10);
        game.plyCount = sqlite3_column_int64(query.get(), 11);
        report.games.push_back(std::move(game));
    }
    return report;
}

MultiDatabaseGameSearchReport searchGameDatabases(const std::vector<std::filesystem::path>& paths,
    const GameSearchOptions& options, const std::atomic_bool& stop) {
    MultiDatabaseGameSearchReport report;
    if (const auto invalid = validate(options)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, *invalid};
        return report;
    }
    if (paths.empty()) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Select at least one search source."};
        return report;
    }
    struct Cursor {
        Database database;
        std::size_t sourceIndex = 0;
        std::size_t position = 0;
        std::size_t fetched = 0;
        std::int64_t total = 0;
        std::vector<GameSummary> games;
    };
    std::vector<Cursor> cursors;
    auto batchOptions = options;
    const bool single = paths.size() == 1;
    if (!single) {
        batchOptions.offset = 0;
        batchOptions.limit = std::clamp(options.limit, std::size_t{50}, std::size_t{250});
    }
    for (std::size_t index = 0; index < paths.size() && !stop.load(std::memory_order_relaxed); ++index) {
        const auto& path = paths[index];
        if (std::ranges::any_of(cursors, [&](const auto& previous) { return samePath(previous.database.path(), path); })) continue;
        Database database;
        if (auto failure = database.openReadOnly(path)) {
            report.sourceErrors.push_back({index, std::move(*failure)});
            continue;
        }
        auto source = database.searchGames(batchOptions, &stop);
        if (stop.load(std::memory_order_relaxed)) break;
        if (source.error) {
            report.sourceErrors.push_back({index, std::move(*source.error)});
            continue;
        }
        report.totalMatches += source.totalMatches;
        cursors.push_back({std::move(database), index, 0, batchOptions.offset + source.games.size(),
                           source.totalMatches, std::move(source.games)});
    }

    // Merge sorted source batches. Deep pages may take longer, but memory is bounded by the batch size per source.
    const auto later = [&](std::size_t left, std::size_t right) {
        const auto& a = cursors[left];
        const auto& b = cursors[right];
        if (options.sort == GameSearchSort::Source && a.sourceIndex != b.sourceIndex)
            return options.descending ? a.sourceIndex < b.sourceIndex : a.sourceIndex > b.sourceIndex;
        const auto& leftGame = a.games[a.position];
        const auto& rightGame = b.games[b.position];
        const int cmp = compareGames(leftGame, rightGame, options);
        if (cmp != 0) return cmp > 0;
        if (a.sourceIndex != b.sourceIndex) return a.sourceIndex > b.sourceIndex;
        return leftGame.id < rightGame.id;
    };
    std::priority_queue<std::size_t, std::vector<std::size_t>, decltype(later)> queue(later);
    for (std::size_t index = 0; index < cursors.size(); ++index)
        if (!cursors[index].games.empty()) queue.push(index);
    std::size_t skip = single ? 0 : options.offset;
    while (!queue.empty() && report.games.size() < options.limit && !stop.load(std::memory_order_relaxed)) {
        const auto index = queue.top();
        queue.pop();
        auto& current = cursors[index];
        if (skip > 0) --skip;
        else report.games.push_back({current.sourceIndex, std::move(current.games[current.position])});
        ++current.position;
        if (report.games.size() == options.limit) break;
        if (current.position == current.games.size() && current.fetched < static_cast<std::size_t>(current.total)) {
            batchOptions.offset = current.fetched;
            auto next = current.database.searchGames(batchOptions, &stop, false);
            if (next.error) {
                report.sourceErrors.push_back({current.sourceIndex, std::move(*next.error)});
                continue;
            }
            current.games = std::move(next.games);
            current.position = 0;
            current.fetched += current.games.size();
        }
        if (current.position < current.games.size()) queue.push(index);
    }
    if (stop.load(std::memory_order_relaxed)) {
        report = {};
        report.cancelled = true;
    }
    return report;
}

GamePgnReport Database::gamePgn(std::int64_t gameId) const {
    GamePgnReport report;
    if (!handle_) {
        report.error = DatabaseError{ErrorCode::InvalidState, SQLITE_MISUSE, "Database is not open."};
        return report;
    }
    if (gameId <= 0) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Game ID must be positive."};
        return report;
    }
    Statement query(handle_, "SELECT pgn FROM games WHERE id=?1");
    if (!query.ready()) {
        report.error = query.error("Could not prepare PGN lookup");
        return report;
    }
    if (sqlite3_bind_int64(query.get(), 1, gameId) != SQLITE_OK) {
        report.error = query.error("Could not bind PGN lookup");
        return report;
    }
    const int code = sqlite3_step(query.get());
    if (code == SQLITE_DONE) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_NOTFOUND, "Game was not found."};
        return report;
    }
    if (code != SQLITE_ROW) {
        report.error = query.error("Could not read game PGN");
        return report;
    }
    const auto* data = sqlite3_column_text(query.get(), 0);
    const int bytes = sqlite3_column_bytes(query.get(), 0);
    if (!data || bytes <= 0) {
        report.error = DatabaseError{ErrorCode::CorruptDatabase, SQLITE_CORRUPT, "Game PGN is empty or corrupt."};
        return report;
    }
    report.pgn.assign(reinterpret_cast<const char*>(data), static_cast<std::size_t>(bytes));
    return report;
}

DatabaseComparisonReport compareGameDatabases(const std::filesystem::path& left,
    const std::filesystem::path& right, const std::atomic_bool& stop) {
    DatabaseComparisonReport report;
    std::error_code ec;
    const auto leftPath = std::filesystem::canonical(left, ec);
    if (ec) { report.error = DatabaseError{ErrorCode::InvalidPath, ec.value(), ec.message()}; return report; }
    const auto rightPath = std::filesystem::canonical(right, ec);
    if (ec) { report.error = DatabaseError{ErrorCode::InvalidPath, ec.value(), ec.message()}; return report; }
    if (samePath(leftPath, rightPath)) {
        report.error = DatabaseError{ErrorCode::InvalidArgument, SQLITE_MISUSE, "Choose two different databases."};
        return report;
    }
    Database check;
    if (auto failure = check.openReadOnly(leftPath)) { report.error = std::move(failure); return report; }
    if (auto failure = check.openReadOnly(rightPath)) { report.error = std::move(failure); return report; }
    check.close();

    sqlite3* handle = nullptr;
    const int opened = sqlite3_open_v2(readOnlyUri(leftPath).c_str(), &handle,
                                      SQLITE_OPEN_READONLY | SQLITE_OPEN_URI, nullptr);
    const std::unique_ptr<sqlite3, decltype(&sqlite3_close_v2)> db(handle, sqlite3_close_v2);
    if (opened != SQLITE_OK) {
        report.error = DatabaseError{ErrorCode::Sqlite, opened, "Could not open the first comparison database."};
        return report;
    }
    sqlite3_busy_timeout(handle, 5000);
    if (sqlite3_exec(handle, "PRAGMA trusted_schema=OFF; PRAGMA query_only=ON", nullptr, nullptr, nullptr) != SQLITE_OK) {
        report.error = DatabaseError{ErrorCode::Sqlite, sqlite3_errcode(handle), sqlite3_errmsg(handle)};
        return report;
    }
    Statement attach(handle, "ATTACH DATABASE ? AS comparison");
    const auto source = readOnlyUri(rightPath);
    if (!attach.ready() || sqlite3_bind_text64(attach.get(), 1, source.data(), source.size(), SQLITE_TRANSIENT, SQLITE_UTF8) != SQLITE_OK ||
        sqlite3_step(attach.get()) != SQLITE_DONE) {
        report.error = attach.error("Could not open the second comparison database");
        return report;
    }
    SearchProgress progress(handle, &stop);
    Statement counts(handle, "SELECT (SELECT count(*) FROM main.games),(SELECT count(*) FROM comparison.games)");
    if (!counts.ready() || sqlite3_step(counts.get()) != SQLITE_ROW) {
        if (stop.load(std::memory_order_relaxed)) report.cancelled = true;
        else report.error = counts.error("Could not count the games in each database");
        return report;
    }
    report.leftGames = sqlite3_column_int64(counts.get(), 0);
    report.rightGames = sqlite3_column_int64(counts.get(), 1);
    constexpr int limit = 250;
    // Narrow the conflict candidates by player names and date before comparing their PGNs.
    // Matching metadata can still describe separate games, so these rows are advisory.
    Statement pairs(handle,
        "SELECT a.id,b.id,1 FROM main.games a JOIN comparison.games b"
        " ON a.source_sha256=b.source_sha256 AND a.pgn=b.pgn"
        " UNION ALL"
        " SELECT a.id,b.id,a.pgn=b.pgn FROM main.games a"
        " JOIN main.players aw ON aw.id=a.white_player_id JOIN main.players ab ON ab.id=a.black_player_id"
        " JOIN comparison.players bw ON bw.name=aw.name COLLATE NOCASE"
        " JOIN comparison.games b ON b.white_player_id=bw.id AND b.played_on=a.played_on"
        " JOIN comparison.players bb ON bb.id=b.black_player_id AND bb.name=ab.name COLLATE NOCASE"
        " WHERE a.round IS b.round"
        " AND (SELECT e.name FROM main.events e WHERE e.id=a.event_id)"
        " IS (SELECT e.name FROM comparison.events e WHERE e.id=b.event_id) COLLATE NOCASE"
        " AND NOT COALESCE(a.source_sha256=b.source_sha256 AND a.pgn=b.pgn,0)"
        " LIMIT ?");
    if (!pairs.ready() || sqlite3_bind_int(pairs.get(), 1, limit + 1) != SQLITE_OK) {
        report.error = pairs.error("Could not prepare database comparison");
        return report;
    }
    for (int step = sqlite3_step(pairs.get()); step != SQLITE_DONE; step = sqlite3_step(pairs.get())) {
        if (step != SQLITE_ROW) {
            if (stop.load(std::memory_order_relaxed)) report.cancelled = true;
            else report.error = pairs.error("Could not compare the databases");
            report.matches.clear();
            break;
        }
        if (report.matches.size() == limit) { report.truncated = true; break; }
        report.matches.push_back({sqlite3_column_int64(pairs.get(), 0), sqlite3_column_int64(pairs.get(), 1),
                                  sqlite3_column_int(pairs.get(), 2) != 0});
    }
    return report;
}

} // namespace zelyrachess::database
