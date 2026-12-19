#include "engine/uci/database_analysis_plan.h"

#include "core/notation/pgn.h"
#include "core/notation/uci.h"
#include "database/database.h"

#include <limits>
#include <utility>

namespace zelyrachess::engine {

DatabaseAnalysisPlan buildDatabaseAnalysisPlan(const std::string& databasePath,
    const zelyrachess::database::GameSearchOptions& filter,
    const DatabaseAnalysisPlanOptions& options) {
    DatabaseAnalysisPlan plan;
    if (options.maximumPositions == 0 || options.maximumPositions > 100'000 ||
        options.maximumTotalMoves == 0 || options.maximumTotalMoves > 2'000'000) {
        plan.error = "Analysis-plan limits are outside the supported range.";
        return plan;
    }
    zelyrachess::database::Database database;
    if (const auto failure = database.open(databasePath)) {
        plan.error = "Could not open database for batch analysis: " + failure->message;
        return plan;
    }

    std::size_t totalMoves = 0;
    const auto visit = database.visitGamePgns(filter, [&](std::int64_t gameId, std::string_view pgn) {
        if (options.shouldCancel && options.shouldCancel()) {
            plan.cancelled = true;
            return false;
        }
        const auto parsed = zelyrachess::notation::parsePgn(pgn);
        if (!parsed || !parsed.game) {
            ++plan.gamesRejected;
            return true;
        }

        const auto& game = *parsed.game;
        const auto gameStartJobs = plan.jobs.size();
        const auto gameStartMoves = totalMoves;
        if (gameStartJobs >= options.maximumPositions) {
            plan.error = "Filtered database exceeds the configured batch-analysis limits; no partial queue was created.";
            return false;
        }
        const std::string rootFen = game.initialPosition.toFen();
        auto position = game.initialPosition;
        std::vector<std::string> moves;
        moves.reserve(game.mainline.plies.size());
        std::size_t ply = 0;
        AnalysisQueueJob rootJob;
        rootJob.nodeId = plan.jobs.size();
        rootJob.rootFen = QString::fromStdString(rootFen);
        rootJob.fen = rootJob.rootFen;
        rootJob.chess960 = game.initialPosition.isChess960();
        rootJob.sourceGameId = gameId;
        plan.jobs.push_back(std::move(rootJob));
        for (const auto& gamePly : game.mainline.plies) {
            if (options.shouldCancel && options.shouldCancel()) {
                plan.cancelled = true;
                return false;
            }
            if (plan.jobs.size() >= options.maximumPositions ||
                moves.size() > 20'000 || moves.size() + 1 > options.maximumTotalMoves - totalMoves) {
                plan.error = "Filtered database exceeds the configured batch-analysis limits; no partial queue was created.";
                return false;
            }
            const auto uci = zelyrachess::notation::formatUci(position, gamePly.move);
            const auto next = position.played(gamePly.move);
            if (!uci || !next) {
                plan.jobs.resize(gameStartJobs);
                totalMoves = gameStartMoves;
                ++plan.gamesRejected;
                return true;
            }
            moves.push_back(*uci);
            AnalysisQueueJob job;
            job.nodeId = plan.jobs.size();
            job.ply = ++ply;
            job.rootFen = QString::fromStdString(rootFen);
            job.fen = QString::fromStdString(next->toFen());
            job.chess960 = game.initialPosition.isChess960();
            job.sourceGameId = gameId;
            job.moves.reserve(static_cast<qsizetype>(moves.size()));
            for (const auto& move : moves) job.moves.push_back(QString::fromStdString(move));
            totalMoves += moves.size();
            plan.jobs.push_back(std::move(job));
            position = *next;
        }
        return true;
    });
    plan.gamesVisited = visit.gamesVisited;
    if (visit.cancelled) plan.cancelled = true;
    if (visit.error) plan.error = visit.error->message;
    if (plan.cancelled || !plan.error.empty()) plan.jobs.clear();
    if (plan.error.empty() && !plan.cancelled && plan.jobs.empty() && plan.gamesRejected == 0)
        plan.error = "The selected games contain no analyzable mainline positions.";
    return plan;
}

} // namespace zelyrachess::engine
