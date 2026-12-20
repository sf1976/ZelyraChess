#include "training/coach_engine.h"

#include "core/notation/uci.h"
#include "engine/uci/uci_info.h"
#include "engine/uci/uci_process.h"

#include <QEventLoop>
#include <QTimer>

#include <algorithm>
#include <functional>
#include <map>

namespace zelyrachess::training {
namespace {
constexpr int depth = 11;
constexpr int startupMs = 5500;
constexpr int searchMs = 9000;

bool waitFor(const std::atomic_bool& stop, int limit, const std::function<bool()>& done) {
    if (stop.load() || done()) return !stop.load() && done();
    QEventLoop loop;
    QTimer poll;
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.setTimerType(Qt::PreciseTimer);
    QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
        if (stop.load() || done()) loop.quit();
    });
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    poll.start(10);
    timeout.start(limit);
    loop.exec();
    return !stop.load() && done();
}

QString tidy(QString text) {
    text = text.simplified();
    if (text.isEmpty()) return QStringLiteral("UCI");
    return text.left(200);
}

std::optional<analysis::Evaluation> rulesScore(const chess::Position& position) {
    const auto legal = position.legalMoves();
    if (!legal.empty()) return std::nullopt;
    if (position.inCheck(position.sideToMove()))
        return analysis::Evaluation{analysis::EvaluationType::Mate, position.sideToMove() == 'w' ? -1 : 1};
    return analysis::Evaluation{analysis::EvaluationType::Centipawns, 0};
}

class Worker {
public:
    explicit Worker(const std::atomic_bool& stop) : stop_(stop) {
        QObject::connect(&engine_, &engine::UciProcess::searchFinished, &engine_,
                         [this](quint64 ticket, const QString& move, const QString&) {
            if (ticket == ticket_) best_ = move;
        });
        QObject::connect(&engine_, &engine::UciProcess::analysisInfo, &engine_,
                         [this](quint64 ticket, const QString& line) {
            if (ticket != ticket_) return;
            const auto info = engine::parseUciInfo(line.toStdString());
            if (!info || info->pvUci.empty() || !info->depth || !info->scoreType ||
                info->bound != engine::ScoreBound::Exact || info->multiPv < 1 || info->multiPv > 4) return;
            const auto existing = lines_.find(info->multiPv);
            if (existing == lines_.end() || *info->depth >= *existing->second.depth) lines_[info->multiPv] = *info;
        });
    }

    bool start(const engine::EngineProfile& profile) {
        const QFileInfo program(profile.program);
        if (!program.isAbsolute() || !program.isFile() || !program.isExecutable() || stop_.load()) return false;
        return engine_.start(profile.program, profile.arguments, startupMs) && ready();
    }

    QString name() const { return tidy(engine_.engineName()); }

    std::expected<Probe, QString> search(const chess::Position& position, int lines, std::optional<int> elo) {
        Probe result;
        result.engine = name();
        if (position.isChess960()) return std::unexpected(QStringLiteral("Training expects standard chess"));
        if (const auto terminal = rulesScore(position)) { result.score = terminal; return result; }
        if (!setSpin(QStringLiteral("MultiPV"), lines) || !setSpin(QStringLiteral("Threads"), 1)
            || !setSpin(QStringLiteral("Hash"), 64))
            return std::unexpected(QStringLiteral("Engine rejected supported analysis options"));

        const auto limit = option(QStringLiteral("UCI_LimitStrength"));
        const auto rating = option(QStringLiteral("UCI_Elo"));
        if (elo) {
            if (!limit || limit->type != engine::UciOption::Type::Check ||
                !rating || rating->type != engine::UciOption::Type::Spin)
                return std::unexpected(QStringLiteral("This engine does not advertise UCI_Elo and UCI_LimitStrength"));
            bool loOk = false, hiOk = false;
            const auto lo = rating->minimum.toInt(&loOk);
            const auto hi = rating->maximum.toInt(&hiOk);
            if (!loOk || !hiOk || lo > hi || lo < 100 || hi > 10000)
                return std::unexpected(QStringLiteral("Engine advertised invalid Elo limits"));
            const auto applied = std::clamp(*elo, lo, hi);
            if (!engine_.setOption(limit->name, QStringLiteral("true"))
                || !engine_.setOption(rating->name, QString::number(applied)))
                return std::unexpected(QStringLiteral("Engine rejected Elo settings"));
            result.appliedElo = applied;
        } else if (limit && limit->type == engine::UciOption::Type::Check
                   && !engine_.setOption(limit->name, QStringLiteral("false"))) {
            return std::unexpected(QStringLiteral("Engine rejected full-strength analysis"));
        }
        if (!engine_.isReady(startupMs) || !ready()) return std::unexpected(QStringLiteral("Engine is not ready"));

        best_.reset();
        lines_.clear();
        if (stop_.load() || !engine_.sendPosition(QString::fromStdString(position.toFen())) || !engine_.goDepth(depth))
            return std::unexpected(QStringLiteral("Could not start the analysis"));
        ticket_ = engine_.searchGeneration();
        const auto complete = waitFor(stop_, searchMs, [this] { return best_.has_value() || failed(); });
        if (!complete || failed() || !best_) return std::unexpected(QStringLiteral("Engine search interrupted or timed out"));
        result.best = notation::parseUci(position, best_->toStdString());
        if (!result.best) return std::unexpected(QStringLiteral("Engine returned an illegal move"));

        std::optional<int> highest;
        for (const auto& [rank, line] : lines_) {
            if (rank == 1) highest = line.depth;
        }
        for (const auto& [rank, line] : lines_) {
            if (!highest || line.depth != highest) continue;
            const auto move = notation::parseUci(position, line.pvUci.front());
            if (!move) continue;
            if (rank == 1 && move != result.best) continue;
            const auto white = engine::toWhitePerspective(*line.scoreType, line.scoreValue,
                                                          line.bound, position.sideToMove());
            const analysis::Evaluation eval{white.type == engine::ScoreType::Mate ?
                analysis::EvaluationType::Mate : analysis::EvaluationType::Centipawns,
                white.value, analysis::EvaluationBound::Exact};
            result.candidates.push_back({*move, eval});
            if (rank == 1) result.score = eval;
        }
        return result;
    }

private:
    bool failed() const { return engine_.state() == engine::UciProcess::State::Failed; }
    bool ready() {
        return waitFor(stop_, startupMs, [this] {
            return engine_.state() == engine::UciProcess::State::Ready || failed();
        }) && !failed();
    }
    std::optional<engine::UciOption> option(const QString& name) const {
        for (const auto& option : engine_.options())
            if (option.name.compare(name, Qt::CaseInsensitive) == 0) return option;
        return std::nullopt;
    }
    bool setSpin(const QString& name, int value) {
        const auto spin = option(name);
        if (!spin) return true;
        bool loOk = false, hiOk = false;
        const auto lo = spin->minimum.toInt(&loOk);
        const auto hi = spin->maximum.toInt(&hiOk);
        return spin->type == engine::UciOption::Type::Spin && loOk && hiOk && lo <= hi
            && engine_.setOption(spin->name, QString::number(std::clamp(value, lo, hi)));
    }

    const std::atomic_bool& stop_;
    engine::UciProcess engine_;
    quint64 ticket_ = 0;
    std::optional<QString> best_;
    std::map<int, engine::UciInfo> lines_;
};
} // namespace

std::expected<Probe, QString> analyzeForTraining(const engine::EngineProfile& profile,
    const chess::Position& position, const std::atomic_bool& stop) {
    Worker worker(stop);
    if (!worker.start(profile)) return std::unexpected(QStringLiteral("Could not start the configured engine"));
    return worker.search(position, 4, std::nullopt);
}

std::expected<Exercise, QString> reviewGameMove(const engine::EngineProfile& profile,
    const chess::Position& before, const chess::Move& move, unsigned ply, const std::atomic_bool& stop) {
    const auto after = before.played(move);
    if (!after) return std::unexpected(QStringLiteral("The recorded move is illegal"));
    Worker worker(stop);
    if (!worker.start(profile)) return std::unexpected(QStringLiteral("Could not start the configured engine"));
    const auto rootProbe = worker.search(before, 4, std::nullopt);
    if (!rootProbe) return std::unexpected(rootProbe.error());
    const auto postMove = worker.search(*after, 1, std::nullopt);
    if (!postMove) return std::unexpected(postMove.error());
    if (!rootProbe->score || !postMove->score)
        return std::unexpected(QStringLiteral("The engine did not provide comparable exact scores"));
    const auto provenance = QStringLiteral("%1 · UCI · depth %2").arg(worker.name()).arg(depth).toStdString();
    auto result = reviewedExercise(before, ply, move, rootProbe->candidates, *postMove->score, provenance);
    if (!result) return std::unexpected(QStringLiteral("No clear, verified improvement for this move"));
    return std::move(*result);
}

std::expected<PracticeAnswer, QString> practiceTurn(const engine::EngineProfile& profile,
    const chess::Position& position, std::optional<chess::Position> before,
    std::optional<int> elo, const std::atomic_bool& stop, bool evaluateOnly) {
    Worker worker(stop);
    if (!worker.start(profile)) return std::unexpected(QStringLiteral("Could not start the configured engine"));
    PracticeAnswer result;
    if (before) {
        const auto root = worker.search(*before, 1, std::nullopt);
        const auto next = worker.search(position, 1, std::nullopt);
        if (root && next && root->score && next->score) {
            result.suggestion = root->best;
            result.quality = analysis::classifyMove(*root->score, *next->score, before->sideToMove());
        }
    }
    if (evaluateOnly) return result;
    const auto response = worker.search(position, 1, elo);
    if (!response) return std::unexpected(response.error());
    result.response = *response;
    return result;
}

} // namespace zelyrachess::training
