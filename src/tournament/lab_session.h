#pragma once

#include "core/game/game.h"
#include "tournament/statistics.h"
#include "tournament/tournament_plan.h"

#include <QString>
#include <QStringList>
#include <QVector>

#include <expected>
#include <optional>
#include <vector>

namespace zelyrachess::tournament {

enum class Protocol { Uci, Cecp };
enum class FailurePolicy { Pause, RetryOnce, Forfeit };

struct LabEngine {
    QString label;
    QString program;
    QStringList arguments;
    Protocol protocol = Protocol::Uci;
};

struct Opening {
    std::string fen;
    std::vector<std::string> moves;
    auto operator<=>(const Opening&) const = default;
};

struct LabSettings {
    QString title;
    Settings plan;
    QVector<LabEngine> engines;
    std::vector<Opening> openings;
    unsigned parallelGames = 1;
    unsigned cpuBudget = 2;
    unsigned memoryBudgetMiB = 1024;
    unsigned memoryPerEngineMiB = 512;
    unsigned depth = 8;
    unsigned initialMs = 0;
    unsigned incrementMs = 0;
    unsigned moveTimeoutMs = 10000;
    unsigned maxPlies = 500;
    unsigned drawWindow = 0;
    unsigned drawMaxCp = 20;
    unsigned winWindow = 0;
    unsigned winMinCp = 650;
    FailurePolicy failures = FailurePolicy::Pause;
};

struct LabRecord {
    GameId id;
    Result result;
    QString whiteVersion;
    QString blackVersion;
    QString termination;
    QByteArray pgn;
};

class LabSession {
public:
    static constexpr qsizetype maxFileBytes = 64 * 1024 * 1024;
    [[nodiscard]] static std::expected<LabSession, QString> create(LabSettings settings);
    [[nodiscard]] static std::expected<LabSession, QString> load(const QString& path);
    [[nodiscard]] std::expected<void, QString> save(const QString& path) const;

    [[nodiscard]] const LabSettings& config() const { return config_; }
    [[nodiscard]] const TournamentPlan& plan() const { return plan_; }
    [[nodiscard]] const std::vector<LabRecord>& records() const { return records_; }

    [[nodiscard]] const LabEngine& engine(ParticipantId id) const;
    [[nodiscard]] Opening opening(const ScheduledGame& game) const;
    [[nodiscard]] std::vector<ScheduledGame> pending(unsigned limit) const;
    [[nodiscard]] const ScheduledGame* find(GameId id) const;
    [[nodiscard]] unsigned roundOf(GameId id) const;
    [[nodiscard]] MatchCounts compare(ParticipantId first, ParticipantId second) const;
    [[nodiscard]] std::vector<MatchOutcome> comparisonHistory(ParticipantId first, ParticipantId second) const;

    [[nodiscard]] std::expected<void, QString> accept(LabRecord record);
    [[nodiscard]] std::expected<void, QString> advance();
    [[nodiscard]] std::expected<void, QString> report(const QString& path, bool csv) const;

private:
    LabSession(LabSettings settings, TournamentPlan plan);
    LabSettings config_;
    TournamentPlan plan_;
    std::vector<LabRecord> records_;
};

[[nodiscard]] std::expected<std::vector<Opening>, QString> readOpenings(const QString& path, unsigned pgnPlies = 12);
[[nodiscard]] std::expected<game::Game, QString> openingGame(const Opening& opening);
[[nodiscard]] QString planErrorText(PlanError error);

} // namespace zelyrachess::tournament
