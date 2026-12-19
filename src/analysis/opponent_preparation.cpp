#include "analysis/opponent_preparation.h"

#include "core/notation/pgn.h"
#include "database/database.h"
#include "database/game_search.h"

#include <filesystem>
#include <algorithm>

namespace zelyrachess::analysis {

OpponentPreparationTaskReport analyzeOpponentDatabase(const std::filesystem::path& databasePath,
    const opening::Repertoire& repertoire, std::string opponent,
    const std::function<bool()>& shouldCancel) {
    OpponentPreparationTaskReport result;
    std::error_code fileError;
    if (!std::filesystem::is_regular_file(databasePath, fileError) || fileError) {
        result.error = "The selected chess database file does not exist or is not a regular file.";
        return result;
    }
    database::Database database;
    if (const auto failure = database.open(databasePath)) {
        result.error = failure->message;
        return result;
    }
    database::GameSearchOptions search;
    search.playerName = opponent;
    const auto visit = database.visitGamePgns(search,
        [&](std::int64_t, std::string_view pgn) {
            if (shouldCancel && shouldCancel()) return false;
            ++result.gamesVisited;
            const auto parsed = notation::parsePgn(pgn);
            if (!parsed) {
                ++result.invalidPgn;
                return true;
            }
            (void)repertoire.addOpponentGame(result.preparation, *parsed.game, opponent);
            return !(shouldCancel && shouldCancel());
        });
    result.cancelled = visit.cancelled || (shouldCancel && shouldCancel());
    if (visit.error) result.error = visit.error->message;
    std::stable_sort(result.preparation.gaps.begin(), result.preparation.gaps.end(),
        [](const opening::RepertoireGap& left, const opening::RepertoireGap& right) {
            if (left.games != right.games) return left.games > right.games;
            if (left.positionKey != right.positionKey) return left.positionKey < right.positionKey;
            return left.move.from < right.move.from ||
                (left.move.from == right.move.from && left.move.to < right.move.to);
        });
    return result;
}

} // namespace zelyrachess::analysis
