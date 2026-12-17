#include "engine/uci/analysis_manager.h"

#include "core/chess/position.h"
#include "core/notation/uci.h"
#include <QFileInfo>
#include <algorithm>

namespace zelyrachess::engine {

struct AnalysisManager::PendingRequest {
    AnalysisRequest request;
    quint64 id = 0;
};

struct AnalysisManager::Entry {
    quint64 id = 0;
    QString program;
    QStringList arguments;
    QString displayName;
    UciProcess* process = nullptr;
    quint64 activeRequest = 0;
    quint64 lastCompletedRequest = 0;
    quint64 searchGeneration = 0;
    int appliedMultiPv = 0;
    std::optional<bool> appliedChess960;
    bool appliedWdl = false;
    bool removalRequested = false;
};

AnalysisManager::AnalysisManager(QObject* parent) : QObject(parent) {}

AnalysisManager::~AnalysisManager() {
    for (auto& entry : engines_) {
        if (entry->process && entry->process->state() != UciProcess::State::Stopped)
            entry->process->shutdown(0);
    }
}

std::optional<quint64> AnalysisManager::addEngine(const AnalysisEngineProfile& profile) {
    if (shuttingDown_ || profile.program.trimmed().isEmpty() || engines_.size() >= kMaxEngines) return std::nullopt;
    const auto canonical = QFileInfo(profile.program).canonicalFilePath();
    if (std::any_of(engines_.begin(), engines_.end(), [&](const auto& entry) {
        const auto existing = QFileInfo(entry->program).canonicalFilePath();
        return (!canonical.isEmpty() && canonical == existing && profile.arguments == entry->arguments) ||
               (canonical.isEmpty() && profile.program == entry->program && profile.arguments == entry->arguments);
    })) return std::nullopt;

    auto entry = std::make_unique<Entry>();
    entry->id = nextEngineId_++;
    entry->program = profile.program;
    entry->arguments = profile.arguments;
    entry->displayName = profile.name.trimmed().isEmpty() ? QFileInfo(profile.program).completeBaseName() : profile.name.trimmed();
    entry->process = new UciProcess(this);
    auto* raw = entry.get();
    connect(entry->process, &UciProcess::stateChanged, this, [this, raw](UciProcess::State state) {
        onStateChanged(*raw, state);
    });
    connect(entry->process, &UciProcess::engineIdentityReceived, this, [this, raw](const QString& name, const QString&) {
        if (name.isEmpty()) return;
        raw->displayName = name.left(256);
        emit engineAdded(raw->id, raw->displayName);
    });
    connect(entry->process, &UciProcess::analysisInfo, this, [this, raw](quint64 generation, const QString& line) {
        if (!pending_ || generation != raw->searchGeneration || raw->activeRequest != pending_->id) return;
        emit analysisInfo(raw->id, raw->activeRequest, line);
    });
    connect(entry->process, &UciProcess::searchFinished, this, [this, raw](quint64 generation, const QString&, const QString&) {
        onSearchFinished(*raw, generation);
    });
    connect(entry->process, &UciProcess::protocolError, this, [this, raw](const QString& message) {
        emit engineError(raw->id, message.left(1024));
    });

    const auto id = entry->id;
    engines_.push_back(std::move(entry));
    if (!raw->process->start(raw->program, raw->arguments)) {
        raw->removalRequested = true;
        raw->process->shutdown(0);
        emit engineError(id, QStringLiteral("Could not start engine process"));
        return std::nullopt;
    }
    emit engineAdded(id, raw->displayName);
    return id;
}

bool AnalysisManager::removeEngine(quint64 id) {
    auto* entry = find(id);
    if (!entry || entry->removalRequested) return false;
    entry->removalRequested = true;
    if (entry->process->isSearching()) (void)entry->process->stopSearch();
    entry->process->shutdown();
    removeStoppedEntries();
    return true;
}

std::vector<quint64> AnalysisManager::engineIds() const {
    std::vector<quint64> ids;
    for (const auto& entry : engines_) if (!entry->removalRequested) ids.push_back(entry->id);
    return ids;
}

QString AnalysisManager::engineName(quint64 id) const {
    const auto* entry = find(id);
    return entry ? entry->displayName : QString();
}

UciProcess::State AnalysisManager::engineState(quint64 id) const {
    const auto* entry = find(id);
    return entry ? entry->process->state() : UciProcess::State::Stopped;
}

bool AnalysisManager::allStopped() const {
    return std::all_of(engines_.begin(), engines_.end(), [](const auto& entry) {
        return entry->process->state() == UciProcess::State::Stopped;
    });
}

quint64 AnalysisManager::currentRequestId() const {
    return pending_ ? pending_->id : 0;
}

bool AnalysisManager::analyze(AnalysisRequest request) {
    if (shuttingDown_ || engines_.empty() || request.depth < 1 || request.depth > 256 ||
        request.multiPv < 1 || request.multiPv > 8 || request.fen.size() > static_cast<qsizetype>(chess::kMaxFenBytes)) return false;
    auto position = chess::Position::fromFen(request.fen.toStdString());
    if (!position || request.moves.size() > 20000) return false;
    for (const auto& token : request.moves) {
        const auto move = notation::parseUci(*position, token.toStdString());
        if (!move) return false;
        position = position->played(*move);
        if (!position) return false;
    }
    pending_ = std::make_unique<PendingRequest>(PendingRequest{std::move(request), nextRequestId_++});
    for (auto& entry : engines_) {
        if (entry->removalRequested) continue;
        if (entry->process->isSearching() && !entry->process->isStopRequested())
            (void)entry->process->stopSearch();
    }
    startReadyEngines();
    return true;
}

void AnalysisManager::stop() {
    pending_.reset();
    for (auto& entry : engines_)
        if (entry->process->isSearching()) (void)entry->process->stopSearch();
}

void AnalysisManager::shutdown() {
    shuttingDown_ = true;
    pending_.reset();
    for (auto& entry : engines_) {
        if (entry->process->state() != UciProcess::State::Stopped)
            entry->process->shutdown();
    }
    if (allStopped()) emit allEnginesStopped();
}

AnalysisManager::Entry* AnalysisManager::find(quint64 id) const {
    const auto found = std::find_if(engines_.begin(), engines_.end(), [id](const auto& entry) { return entry->id == id; });
    return found == engines_.end() ? nullptr : found->get();
}

void AnalysisManager::onStateChanged(Entry& entry, UciProcess::State state) {
    emit engineStateChanged(entry.id, state);
    if (state == UciProcess::State::Failed) emit engineError(entry.id, entry.process->errorString());
    if (state == UciProcess::State::Ready || state == UciProcess::State::Failed) startReadyEngines();
    if (state == UciProcess::State::Stopped) {
        removeStoppedEntries();
        if (shuttingDown_ && allStopped()) emit allEnginesStopped();
    }
}

void AnalysisManager::onSearchFinished(Entry& entry, quint64 generation) {
    if (generation != entry.searchGeneration) return;
    const auto completedRequest = entry.activeRequest;
    entry.activeRequest = 0;
    entry.lastCompletedRequest = completedRequest;
    if (completedRequest) emit analysisFinished(entry.id, completedRequest);
    startReadyEngines();
}

void AnalysisManager::startReadyEngines() {
    if (!pending_ || shuttingDown_) return;
    for (const auto& entry : engines_) {
        if (!entry->removalRequested && entry->process->isSearching() && entry->activeRequest != pending_->id) return;
    }
    const auto requestId = pending_->id;
    for (auto& entry : engines_) {
        if (!entry->removalRequested && entry->process->state() == UciProcess::State::Ready && !entry->process->isSearching())
            configureAndStart(*entry);
        if (!pending_ || pending_->id != requestId) return;
    }
}

void AnalysisManager::configureAndStart(Entry& entry) {
    if (!pending_ || entry.process->state() != UciProcess::State::Ready || entry.process->isSearching()) return;
    if (entry.lastCompletedRequest == pending_->id) return;
    const auto request = pending_->request;
    bool changed = false;
    auto option = entry.process->options().constFind(QStringLiteral("UCI_Chess960"));
    if (option == entry.process->options().cend()) {
        for (auto it = entry.process->options().cbegin(); it != entry.process->options().cend(); ++it)
            if (it.key().compare(QStringLiteral("UCI_Chess960"), Qt::CaseInsensitive) == 0) { option = it; break; }
    }
    if (request.chess960) {
        if (option == entry.process->options().cend() || option->type != UciOption::Type::Check) {
            emit engineError(entry.id, QStringLiteral("Engine does not advertise UCI_Chess960"));
            entry.activeRequest = pending_->id;
            emit analysisFinished(entry.id, entry.activeRequest);
            entry.lastCompletedRequest = entry.activeRequest;
            entry.activeRequest = 0;
            return;
        }
        if (!entry.appliedChess960.has_value() || *entry.appliedChess960 != request.chess960) {
            if (!entry.process->setOption(option.key(), QStringLiteral("true"))) {
                emit engineError(entry.id, QStringLiteral("Engine rejected UCI_Chess960"));
                return;
            }
            entry.appliedChess960 = true;
            emit engineOptionApplied(entry.id, option.key(), QStringLiteral("true"));
            changed = true;
        }
    } else if (option != entry.process->options().cend() && option->type == UciOption::Type::Check &&
               (!entry.appliedChess960.has_value() || *entry.appliedChess960)) {
        if (!entry.process->setOption(option.key(), QStringLiteral("false"))) {
            emit engineError(entry.id, QStringLiteral("Engine rejected UCI_Chess960=false"));
            return;
        }
        entry.appliedChess960 = false;
        emit engineOptionApplied(entry.id, option.key(), QStringLiteral("false"));
        changed = true;
    }

    auto wdlOption = entry.process->options().constFind(QStringLiteral("UCI_ShowWDL"));
    if (wdlOption == entry.process->options().cend()) {
        for (auto it = entry.process->options().cbegin(); it != entry.process->options().cend(); ++it)
            if (it.key().compare(QStringLiteral("UCI_ShowWDL"), Qt::CaseInsensitive) == 0) { wdlOption = it; break; }
    }
    if (wdlOption != entry.process->options().cend() && wdlOption->type == UciOption::Type::Check && !entry.appliedWdl) {
        if (!entry.process->setOption(wdlOption.key(), QStringLiteral("true"))) {
            emit engineError(entry.id, QStringLiteral("Engine rejected UCI_ShowWDL"));
            return;
        }
        entry.appliedWdl = true;
        emit engineOptionApplied(entry.id, wdlOption.key(), QStringLiteral("true"));
        changed = true;
    }

    int effectiveMultiPv = 1;
    for (auto it = entry.process->options().cbegin(); it != entry.process->options().cend(); ++it) {
        if (it.key().compare(QStringLiteral("MultiPV"), Qt::CaseInsensitive) != 0 || it->type != UciOption::Type::Spin) continue;
        bool minOk = false, maxOk = false;
        const int minimum = it->minimum.toInt(&minOk), maximum = it->maximum.toInt(&maxOk);
        if (!minOk || !maxOk || minimum < 1 || maximum < minimum) break;
        effectiveMultiPv = std::clamp(request.multiPv, minimum, maximum);
        if (entry.appliedMultiPv != effectiveMultiPv) {
            if (!entry.process->setOption(it.key(), QString::number(effectiveMultiPv))) {
                emit engineError(entry.id, QStringLiteral("Engine rejected MultiPV setting"));
                return;
            }
            entry.appliedMultiPv = effectiveMultiPv;
            emit engineOptionApplied(entry.id, it.key(), QString::number(effectiveMultiPv));
            changed = true;
        }
        break;
    }
    if (changed) {
        entry.activeRequest = pending_->id;
        if (!entry.process->isReady()) {
            emit engineError(entry.id, QStringLiteral("Engine did not acknowledge analysis options"));
            entry.activeRequest = 0;
        }
        return;
    }
    const auto currentRequest = pending_->id;
    if (!entry.process->sendPosition(request.fen, request.moves)) {
        emit engineError(entry.id, QStringLiteral("Engine rejected analysis position"));
        return;
    }
    const bool started = request.infinite ? entry.process->goInfinite() : entry.process->goDepth(request.depth);
    if (!started) {
        emit engineError(entry.id, QStringLiteral("Engine could not start analysis"));
        return;
    }
    entry.activeRequest = currentRequest;
    entry.searchGeneration = entry.process->searchGeneration();
}

void AnalysisManager::removeStoppedEntries() {
    for (auto it = engines_.begin(); it != engines_.end();) {
        if ((*it)->removalRequested && (*it)->process->state() == UciProcess::State::Stopped) {
            const auto id = (*it)->id;
            (*it)->process->deleteLater();
            it = engines_.erase(it);
            emit engineRemoved(id);
        } else ++it;
    }
}

} // namespace zelyrachess::engine
