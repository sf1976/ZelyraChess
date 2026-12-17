#include "database/database.h"
#include "database/game_search.h"

#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <unistd.h>

using zelyrachess::database::Database;
using zelyrachess::database::GameSearchOptions;

namespace {
class TemporaryDirectory final {
public:
    TemporaryDirectory() {
        path_ = std::filesystem::temp_directory_path() /
                ("zelyra-game-search-" + std::to_string(static_cast<long long>(::getpid())));
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
        std::filesystem::create_directories(path_);
    }
    ~TemporaryDirectory() { std::error_code ec; std::filesystem::remove_all(path_, ec); }
    const std::filesystem::path& path() const { return path_; }
private:
    std::filesystem::path path_;
};

int failures = 0;
void check(const char* label, bool condition, const std::string& detail = {}) {
    if (condition) std::cout << "PASS: " << label << '\n';
    else { std::cerr << "FAIL: " << label << (detail.empty() ? "" : ": " + detail) << '\n'; ++failures; }
}
}

int main() {
    TemporaryDirectory temporary;
    Database db;
    const auto opened = db.open(temporary.path() / "games.sqlite");
    check("database opens", !opened, opened ? opened->message : "");
    if (opened) return 1;

    const auto seeded = db.executeSql(R"SQL(
INSERT INTO players(id,name) VALUES (1,'Alice Example'),(2,'Bob Example'),(3,'Carol Example');
INSERT INTO events(id,name,site,start_date) VALUES
 (1,'Spring Open','Berlin','2024-01-01'),(2,'Winter Open','Hamburg','2023-12-01');
INSERT INTO games(id,event_id,white_player_id,black_player_id,played_on,result,white_elo,black_elo,eco,round)
 VALUES (1,1,1,2,'2024-01-10','1-0',2100,1900,'C50','1'),
        (2,1,3,1,'2024-01-12','0-1',2300,2100,'D10','2'),
        (3,2,2,3,'2023-12-01','1/2-1/2',1900,2300,'C50','3'),
        (4,NULL,NULL,NULL,NULL,'*',NULL,NULL,NULL,NULL);
)SQL");
    check("search fixture inserted", !seeded, seeded ? seeded->message : "");
    if (seeded) return 1;

    auto result = db.searchGames({});
    check("unfiltered search returns stable paged rows and total", !result.error && result.totalMatches == 4 &&
          result.games.size() == 4 && result.games[0].id == 2 && result.games[1].id == 1 &&
          result.games[2].id == 3 && result.games[3].id == 4,
          result.error ? result.error->message : "ordering, total or row count differs");

    GameSearchOptions player;
    player.playerName = "alice example";
    result = db.searchGames(player);
    check("case-insensitive player filter searches both colors", !result.error && result.totalMatches == 2 &&
          result.games[0].id == 2 && result.games[1].id == 1);

    GameSearchOptions elo;
    elo.minimumElo = 2000;
    elo.maximumElo = 2200;
    result = db.searchGames(elo);
    check("Elo range matches either player without mixing bounds across players", !result.error &&
          result.totalMatches == 2 && result.games[0].id == 2 && result.games[1].id == 1);

    GameSearchOptions dates;
    dates.dateFrom = "2024-01-10";
    dates.dateTo = "2024-01-12";
    result = db.searchGames(dates);
    check("inclusive ISO date range excludes unknown dates", !result.error && result.totalMatches == 2);

    GameSearchOptions combined;
    combined.playerName = "Alice Example";
    combined.eco = "c50";
    combined.eventName = "spring open";
    combined.result = "1-0";
    result = db.searchGames(combined);
    check("combined player ECO event and result filters intersect", !result.error && result.totalMatches == 1 &&
          result.games.size() == 1 && result.games.front().id == 1);

    GameSearchOptions page;
    page.limit = 1;
    page.offset = 1;
    result = db.searchGames(page);
    check("pagination keeps total count and deterministic ordering", !result.error && result.totalMatches == 4 &&
          result.games.size() == 1 && result.games.front().id == 1);

    GameSearchOptions injection;
    injection.playerName = "Alice' OR 1=1 --";
    result = db.searchGames(injection);
    check("filter content is treated as data, not SQL", !result.error && result.totalMatches == 0);

    GameSearchOptions invalid;
    invalid.dateFrom = "2024-02-31";
    result = db.searchGames(invalid);
    check("invalid calendar date is rejected", result.error.has_value() && result.games.empty());
    invalid = {};
    invalid.minimumElo = 2400;
    invalid.maximumElo = 1000;
    result = db.searchGames(invalid);
    check("inverted Elo interval is rejected", result.error.has_value());
    invalid = {};
    invalid.result = "1-0' OR 1=1";
    result = db.searchGames(invalid);
    check("unsupported result token is rejected", result.error.has_value());
    invalid = {};
    invalid.eco = "A-1";
    result = db.searchGames(invalid);
    check("malformed ECO filter is rejected", result.error.has_value());
    invalid = {};
    invalid.limit = 0;
    result = db.searchGames(invalid);
    check("empty page size is rejected", result.error.has_value());
    invalid = {};
    invalid.offset = std::numeric_limits<std::size_t>::max();
    result = db.searchGames(invalid);
    check("offset outside SQLite integer range is rejected", result.error.has_value());

    Database closed;
    result = closed.searchGames({});
    check("closed database returns a typed error", result.error.has_value() &&
          result.error->code == zelyrachess::database::ErrorCode::InvalidState);

    return failures == 0 ? 0 : 1;
}
