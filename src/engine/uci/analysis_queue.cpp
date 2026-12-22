#include "engine/uci/analysis_queue.h"

#include "core/chess/position.h"
#include "core/notation/uci.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <algorithm>

namespace zelyrachess::engine {
namespace {
constexpr int kFormatVersion = 5;
constexpr qsizetype kMaxQueueBytes = 32 * 1024 * 1024;
constexpr std::size_t kMaxJobs = 100000;
constexpr std::size_t kMaxMovesPerJob = 20000;
constexpr std::size_t kMaxTotalMoves = 2'000'000;
constexpr qsizetype kMaxFenBytes = 256;

bool valid(const AnalysisQueueJob& job) {
    if (job.rootFen.size() > kMaxFenBytes || job.fen.size() > kMaxFenBytes || job.moves.size() > static_cast<qsizetype>(kMaxMovesPerJob)) return false;
    auto position = chess::Position::fromFen(job.rootFen.toStdString());
    if (!position) return false;
    for (const auto& token : job.moves) {
        const auto move = notation::parseUci(*position, token.toStdString());
        if (!move) return false;
        position = position->played(*move);
        if (!position) return false;
    }
    return position && position->toFen() == job.fen.toStdString();
}
}

AnalysisQueue::AnalysisQueue(QString filePath) : filePath_(std::move(filePath)) {}

bool AnalysisQueue::replace(std::vector<AnalysisQueueJob> jobs) {
    if (jobs.empty() || jobs.size() > kMaxJobs) return false;
    std::size_t totalMoves = 0;
    for (const auto& job : jobs) {
        if (static_cast<std::size_t>(job.moves.size()) > kMaxTotalMoves - totalMoves || !valid(job)) return false;
        totalMoves += static_cast<std::size_t>(job.moves.size());
    }
    const auto oldJobs = std::move(jobs_);
    const auto oldState = state_;
    const auto oldCursor = cursor_;
    jobs_ = std::move(jobs);
    cursor_ = 0;
    state_ = State::Running;
    if (persist()) return true;
    jobs_ = oldJobs;
    state_ = oldState;
    cursor_ = oldCursor;
    return false;
}

bool AnalysisQueue::load() {
    QFile file(filePath_);
    if (!file.exists()) {
        jobs_.clear(); cursor_ = 0; state_ = State::Empty;
        return true;
    }
    if (!file.open(QIODevice::ReadOnly) || file.size() < 0 || file.size() > kMaxQueueBytes) return false;
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) return false;
    const auto root = document.object();
    const int formatVersion = root.value(QStringLiteral("version")).toInt(-1);
    if (formatVersion < 1 || formatVersion > kFormatVersion) return false;
    QString loadedDatabasePath;
    if (formatVersion >= 3) {
        if (!root.value(QStringLiteral("databasePath")).isString()) return false;
        loadedDatabasePath = root.value(QStringLiteral("databasePath")).toString();
        if (loadedDatabasePath.size() > 4096) return false;
    }
    AnalysisJobConfig loadedConfig;
    if (formatVersion >= 4 && root.value(QStringLiteral("jobConfig")).isObject()) {
        const auto cfg = root.value(QStringLiteral("jobConfig")).toObject();
        const auto sideStr = cfg.value(QStringLiteral("side")).toString();
        if (sideStr == QStringLiteral("white")) loadedConfig.side = AnalysisJobConfig::SideFilter::White;
        else if (sideStr == QStringLiteral("black")) loadedConfig.side = AnalysisJobConfig::SideFilter::Black;
        const auto budgetStr = cfg.value(QStringLiteral("budgetMode")).toString();
        if (budgetStr == QStringLiteral("movetime_ms")) loadedConfig.budgetMode = AnalysisJobConfig::BudgetMode::TimeMs;
        loadedConfig.profileName = cfg.value(QStringLiteral("profileName")).toString().left(128);
        loadedConfig.depth = std::clamp(cfg.value(QStringLiteral("depth")).toInt(16), 1, 256);
        loadedConfig.moveTimeMs = std::clamp(cfg.value(QStringLiteral("moveTimeMs")).toInt(1500), 100, 3'600'000);
        loadedConfig.multiPv = std::clamp(cfg.value(QStringLiteral("multiPv")).toInt(1), 1, 8);
        loadedConfig.startPly = static_cast<std::size_t>(std::max(0, cfg.value(QStringLiteral("startPly")).toInt(0)));
        loadedConfig.endPly = static_cast<std::size_t>(std::max(0, cfg.value(QStringLiteral("endPly")).toInt(0)));
        loadedConfig.backward = cfg.value(QStringLiteral("backward")).toBool(false);
        loadedConfig.includeThreatAnalysis = cfg.value(QStringLiteral("includeThreatAnalysis")).toBool(false);
        loadedConfig.shootout = cfg.value(QStringLiteral("shootout")).toBool(false);
        for (const auto& mv : cfg.value(QStringLiteral("excludedMoves")).toArray()) {
            if (mv.isString() && mv.toString().size() <= 8) loadedConfig.excludedMoves.push_back(mv.toString());
        }
        loadedConfig.engineName = cfg.value(QStringLiteral("engineName")).toString().left(256);
        loadedConfig.priority = static_cast<AnalysisJobConfig::JobPriority>(
            std::clamp(cfg.value(QStringLiteral("priority")).toInt(1), 0, 2));
        loadedConfig.maxThreads = std::clamp(cfg.value(QStringLiteral("maxThreads")).toInt(1), 1, 256);
        loadedConfig.maxHashMiB = std::clamp(cfg.value(QStringLiteral("maxHashMiB")).toInt(128), 16, 65536);
        loadedConfig.provenanceJobId = cfg.value(QStringLiteral("provenanceJobId")).toString().left(128);
        loadedConfig.provenanceCreatedAtUtc = cfg.value(QStringLiteral("provenanceCreatedAtUtc")).toString().left(64);
        loadedConfig.provenanceEngineVersion = cfg.value(QStringLiteral("provenanceEngineVersion")).toString().left(128);
    }
    const auto stateValue = root.value(QStringLiteral("state")).toString();
    State loadedState;
    if (stateValue == QStringLiteral("running")) loadedState = State::Paused;
    else if (stateValue == QStringLiteral("paused")) loadedState = State::Paused;
    else if (stateValue == QStringLiteral("completed")) loadedState = State::Completed;
    else if (stateValue == QStringLiteral("cancelled")) loadedState = State::Cancelled;
    else return false;
    const auto array = root.value(QStringLiteral("jobs")).toArray();
    if (array.isEmpty() || static_cast<std::size_t>(array.size()) > kMaxJobs) return false;
    bool cursorOk = false;
    const auto cursorValue = root.value(QStringLiteral("cursor")).toString().toULongLong(&cursorOk);
    if (!cursorOk || cursorValue > static_cast<quint64>(array.size())) return false;
    std::vector<AnalysisQueueJob> loaded;
    loaded.reserve(static_cast<std::size_t>(array.size()));
    std::size_t totalMoves = 0;
    for (const auto& value : array) {
        if (!value.isObject()) return false;
        const auto object = value.toObject();
        if (!object.value(QStringLiteral("node")).isString() ||
            !object.value(QStringLiteral("ply")).isString() ||
            !object.value(QStringLiteral("rootFen")).isString() ||
            !object.value(QStringLiteral("fen")).isString() ||
            !object.value(QStringLiteral("moves")).isArray() ||
            !object.value(QStringLiteral("chess960")).isBool()) return false;
        if (formatVersion >= 2 && !object.value(QStringLiteral("gameId")).isString()) return false;
        bool nodeOk = false, plyOk = false;
        const auto node = object.value(QStringLiteral("node")).toString().toULongLong(&nodeOk);
        const auto ply = object.value(QStringLiteral("ply")).toString().toULongLong(&plyOk);
        const auto moves = object.value(QStringLiteral("moves")).toArray();
        if (!nodeOk || !plyOk || moves.size() > static_cast<qsizetype>(kMaxMovesPerJob) ||
            static_cast<std::size_t>(moves.size()) > kMaxTotalMoves - totalMoves) return false;
        AnalysisQueueJob job;
        job.nodeId = static_cast<std::size_t>(node);
        job.ply = static_cast<std::size_t>(ply);
        job.rootFen = object.value(QStringLiteral("rootFen")).toString();
        job.fen = object.value(QStringLiteral("fen")).toString();
        job.chess960 = object.value(QStringLiteral("chess960")).toBool();
        if (formatVersion >= 2) {
            bool gameIdOk = false;
            const auto gameId = object.value(QStringLiteral("gameId")).toString().toLongLong(&gameIdOk);
            if (!gameIdOk || gameId < 0) return false;
            job.sourceGameId = gameId;
        }
        if (formatVersion >= 5 && object.contains(QStringLiteral("priority"))) {
            job.priority = static_cast<AnalysisJobConfig::JobPriority>(
                std::clamp(object.value(QStringLiteral("priority")).toInt(1), 0, 2));
        }
        for (const auto& move : moves) {
            if (!move.isString() || move.toString().size() > 8) return false;
            job.moves.push_back(move.toString());
        }
        if (!valid(job)) return false;
        totalMoves += static_cast<std::size_t>(job.moves.size());
        loaded.push_back(std::move(job));
    }
    jobs_ = std::move(loaded);
    sourceDatabasePath_ = std::move(loadedDatabasePath);
    jobConfig_ = std::move(loadedConfig);
    cursor_ = static_cast<std::size_t>(cursorValue);
    state_ = loadedState;
    return true;
}

bool AnalysisQueue::pause() {
    if (state_ != State::Running) return false;
    state_ = State::Paused;
    if (persist()) return true;
    state_ = State::Running;
    return false;
}

bool AnalysisQueue::resume() {
    if (state_ != State::Paused || cursor_ >= jobs_.size()) return false;
    state_ = State::Running;
    if (persist()) return true;
    state_ = State::Paused;
    return false;
}

bool AnalysisQueue::completeCurrent() {
    if (state_ != State::Running || cursor_ >= jobs_.size()) return false;
    ++cursor_;
    if (cursor_ == jobs_.size()) state_ = State::Completed;
    if (persist()) return true;
    --cursor_;
    state_ = State::Running;
    return false;
}

bool AnalysisQueue::cancel() {
    const auto oldState = state_;
    state_ = State::Cancelled;
    if (persist()) return true;
    state_ = oldState;
    return false;
}

bool AnalysisQueue::sortPendingByPriority() {
    if (cursor_ >= jobs_.size()) return true;
    auto oldJobs = jobs_;
    std::stable_sort(jobs_.begin() + static_cast<std::ptrdiff_t>(cursor_), jobs_.end(),
        [](const AnalysisQueueJob& a, const AnalysisQueueJob& b) {
            return static_cast<int>(a.priority) > static_cast<int>(b.priority);
        });
    if (state_ == State::Empty || persist()) return true;
    jobs_ = std::move(oldJobs);
    return false;
}

const AnalysisQueueJob* AnalysisQueue::current() const {
    if (cursor_ >= jobs_.size() || (state_ != State::Running && state_ != State::Paused)) return nullptr;
    return &jobs_[cursor_];
}

bool AnalysisQueue::persist() const {
    if (filePath_.isEmpty()) return false;
    QJsonArray jobs;
    for (const auto& job : jobs_) {
        QJsonArray moves;
        for (const auto& move : job.moves) moves.append(move);
        jobs.append(QJsonObject{
            {QStringLiteral("node"), QString::number(static_cast<qulonglong>(job.nodeId))},
            {QStringLiteral("ply"), QString::number(static_cast<qulonglong>(job.ply))},
            {QStringLiteral("rootFen"), job.rootFen},
            {QStringLiteral("fen"), job.fen},
            {QStringLiteral("moves"), moves},
            {QStringLiteral("chess960"), job.chess960},
            {QStringLiteral("gameId"), QString::number(static_cast<qlonglong>(job.sourceGameId))},
            {QStringLiteral("priority"), static_cast<int>(job.priority)}});
    }
    QString state;
    switch (state_) {
    case State::Running: state = QStringLiteral("running"); break;
    case State::Paused: state = QStringLiteral("paused"); break;
    case State::Completed: state = QStringLiteral("completed"); break;
    case State::Cancelled: state = QStringLiteral("cancelled"); break;
    case State::Empty: return false;
    }
    const auto directory = QFileInfo(filePath_).absolutePath();
    if (!QDir().mkpath(directory)) return false;
    QSaveFile file(filePath_);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QString sideStr = QStringLiteral("both");
    if (jobConfig_.side == AnalysisJobConfig::SideFilter::White) sideStr = QStringLiteral("white");
    else if (jobConfig_.side == AnalysisJobConfig::SideFilter::Black) sideStr = QStringLiteral("black");
    QJsonArray excludedArr;
    for (const auto& mv : jobConfig_.excludedMoves) excludedArr.append(mv);
    const QJsonObject cfgObj{
        {QStringLiteral("profileName"), jobConfig_.profileName},
        {QStringLiteral("side"), sideStr},
        {QStringLiteral("budgetMode"), jobConfig_.budgetMode == AnalysisJobConfig::BudgetMode::TimeMs
            ? QStringLiteral("movetime_ms") : QStringLiteral("depth")},
        {QStringLiteral("depth"), jobConfig_.depth},
        {QStringLiteral("moveTimeMs"), jobConfig_.moveTimeMs},
        {QStringLiteral("multiPv"), jobConfig_.multiPv},
        {QStringLiteral("startPly"), static_cast<int>(jobConfig_.startPly)},
        {QStringLiteral("endPly"), static_cast<int>(jobConfig_.endPly)},
        {QStringLiteral("backward"), jobConfig_.backward},
        {QStringLiteral("includeThreatAnalysis"), jobConfig_.includeThreatAnalysis},
        {QStringLiteral("shootout"), jobConfig_.shootout},
        {QStringLiteral("excludedMoves"), excludedArr},
        {QStringLiteral("engineName"), jobConfig_.engineName},
        {QStringLiteral("priority"), static_cast<int>(jobConfig_.priority)},
        {QStringLiteral("maxThreads"), jobConfig_.maxThreads},
        {QStringLiteral("maxHashMiB"), jobConfig_.maxHashMiB},
        {QStringLiteral("provenanceJobId"), jobConfig_.provenanceJobId},
        {QStringLiteral("provenanceCreatedAtUtc"), jobConfig_.provenanceCreatedAtUtc},
        {QStringLiteral("provenanceEngineVersion"), jobConfig_.provenanceEngineVersion},
    };
    const auto bytes = QJsonDocument(QJsonObject{
        {QStringLiteral("version"), kFormatVersion},
        {QStringLiteral("databasePath"), sourceDatabasePath_},
        {QStringLiteral("jobConfig"), cfgObj},
        {QStringLiteral("state"), state},
        {QStringLiteral("cursor"), QString::number(static_cast<qulonglong>(cursor_))},
        {QStringLiteral("jobs"), jobs}}).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxQueueBytes || file.write(bytes) != bytes.size()) { file.cancelWriting(); return false; }
    return file.commit();
}

} // namespace zelyrachess::engine
