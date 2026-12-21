#include "engine/uci/analysis_manager.h"

#include "analysis/analysis_annotation.h"
#include "core/chess/position.h"
#include "core/notation/uci.h"
#include "engine/uci/uci_info.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QSet>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace zelyrachess::engine {
namespace {
QString hashFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const auto block = file.read(1024 * 1024);
        if (block.isEmpty() && file.error() != QFileDevice::NoError) return {};
        hash.addData(block);
    }
    return QString::fromLatin1(hash.result().toHex());
}

struct EngineFingerprint {
    QString digest;
    QJsonObject provenance;
};

EngineFingerprint calculateEngineFingerprint(QString program, QStringList arguments, QString name, QString author,
                                              QMap<QString, UciOption> options) {
    const QFileInfo programInfo(program);
    const auto canonicalProgram = programInfo.canonicalFilePath();
    const auto binaryHash = canonicalProgram.isEmpty() ? QString() : hashFile(canonicalProgram);
    if (binaryHash.isEmpty()) return {};
    QJsonArray args;
    QJsonArray externalFiles;
    for (const auto& argument : arguments) {
        args.append(argument);
        const QFileInfo info(argument);
        if (info.isFile()) {
            const auto digest = hashFile(info.canonicalFilePath());
            if (digest.isEmpty()) return {};
            externalFiles.append(QJsonObject{{QStringLiteral("path"), info.canonicalFilePath()},
                                             {QStringLiteral("sha256"), digest}});
        }
    }
    QJsonArray schema;
    for (auto it = options.cbegin(); it != options.cend(); ++it) {
        QJsonArray choices;
        for (const auto& choice : it->choices) choices.append(choice);
        schema.append(QJsonObject{
            {QStringLiteral("name"), it.key()}, {QStringLiteral("type"), static_cast<int>(it->type)},
            {QStringLiteral("default"), it->defaultValue}, {QStringLiteral("min"), it->minimum},
            {QStringLiteral("max"), it->maximum}, {QStringLiteral("choices"), choices}});
        const auto lowered = it.key().toLower();
        if (!lowered.contains(QStringLiteral("eval")) && !lowered.contains(QStringLiteral("network")) &&
            !lowered.contains(QStringLiteral("nnue"))) continue;
        const QFileInfo network(it->defaultValue);
        if (network.isFile()) {
            const auto digest = hashFile(network.canonicalFilePath());
            if (digest.isEmpty()) return {};
            externalFiles.append(QJsonObject{{QStringLiteral("path"), network.canonicalFilePath()},
                                             {QStringLiteral("sha256"), digest}});
        } else if (network.isDir()) {
            externalFiles.append(QJsonObject{{QStringLiteral("path"), network.canonicalFilePath()},
                {QStringLiteral("mtime"), network.lastModified().toUTC().toString(Qt::ISODateWithMs)}});
        }
    }
    const QJsonObject provenance{
        {QStringLiteral("binary"), canonicalProgram}, {QStringLiteral("binarySha256"), binaryHash},
        {QStringLiteral("arguments"), args}, {QStringLiteral("externalFiles"), externalFiles},
        {QStringLiteral("engineName"), name}, {QStringLiteral("engineAuthor"), author},
        {QStringLiteral("uciOptions"), schema}};
    const auto payload = QJsonDocument(provenance).toJson(QJsonDocument::Compact);
    return {QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex()), provenance};
}

QString optionName(const QMap<QString, UciOption>& options, const QString& requested) {
    for (auto it = options.cbegin(); it != options.cend(); ++it)
        if (it.key().compare(requested, Qt::CaseInsensitive) == 0) return it.key();
    return {};
}

bool validCachedInfo(const QStringList& lines, int requestedDepth, int expectedMultiPv) {
    if (expectedMultiPv < 1 || expectedMultiPv > 8 || lines.size() != expectedMultiPv) return false;
    QSet<int> ranks;
    for (const auto& line : lines) {
        const auto parsed = parseUciInfo(line.toStdString());
        if (!parsed || !parsed->depth || *parsed->depth < requestedDepth || !parsed->scoreType ||
            parsed->bound != ScoreBound::Exact || parsed->multiPv < 1 || parsed->multiPv > expectedMultiPv ||
            ranks.contains(parsed->multiPv)) return false;
        ranks.insert(parsed->multiPv);
    }
    return ranks.size() == expectedMultiPv;
}
}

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
    QString engineAuthor;
    QString engineFingerprint;
    QJsonObject engineProvenance;
    bool fingerprintPending = false;
    bool fingerprintReady = false;
    QMap<int, QString> scoredInfo;
    QMap<int, int> scoredInfoDepth;
    QString activeCacheKey;
    QJsonObject activeCacheProvenance;
    bool removalRequested = false;
};

AnalysisManager::AnalysisManager(QObject* parent, QString cacheDirectory)
    : QObject(parent), cache_(cacheDirectory.isEmpty()
          ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/analysis-cache-v1")
          : std::move(cacheDirectory)) {}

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
    connect(entry->process, &UciProcess::engineIdentityReceived, this, [this, raw](const QString& name, const QString& author) {
        if (name.isEmpty()) return;
        raw->displayName = name.left(256);
        raw->engineAuthor = author.left(256);
        emit engineAdded(raw->id, raw->displayName);
    });
    connect(entry->process, &UciProcess::analysisInfo, this, [this, raw](quint64 generation, const QString& line) {
        if (!pending_ || generation != raw->searchGeneration || raw->activeRequest != pending_->id) return;
        const auto parsed = parseUciInfo(line.toStdString());
        if (parsed && parsed->scoreType && parsed->depth && parsed->bound == ScoreBound::Exact &&
            !pending_->request.infinite &&
            !raw->activeCacheKey.isEmpty()) {
            const int rank = std::clamp(parsed->multiPv, 1, 8);
            if (*parsed->depth >= raw->scoredInfoDepth.value(rank, 0)) {
                raw->scoredInfoDepth.insert(rank, *parsed->depth);
                raw->scoredInfo.insert(rank, line);
            }
        }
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

EngineCapabilities detectEngineCapabilities(const QMap<QString, UciOption>& options) {
    EngineCapabilities caps;
    for (auto it = options.cbegin(); it != options.cend(); ++it) {
        const auto lowered = it.key().toLower();
        if (lowered == QStringLiteral("multipv") && it->type == UciOption::Type::Spin) {
            caps.supportsMultiPv = true;
        } else if (lowered == QStringLiteral("uci_chess960") && it->type == UciOption::Type::Check) {
            caps.supportsChess960 = true;
        } else if (lowered == QStringLiteral("uci_showwdl") && it->type == UciOption::Type::Check) {
            caps.supportsWdl = true;
        } else if (lowered == QStringLiteral("uci_learn")
                   || lowered == QStringLiteral("learn")
                   || lowered == QStringLiteral("booklearn")
                   || lowered == QStringLiteral("persisted learning")
                   || lowered == QStringLiteral("experience file")
                   || lowered == QStringLiteral("experience book")
                   || lowered.contains(QStringLiteral("self-learning"))) {
            caps.supportsLearning = true;
            caps.learningOptions.push_back(it.key());
        }
    }
    return caps;
}

std::optional<quint64> AnalysisManager::switchEngine(quint64 currentId, const AnalysisEngineProfile& replacement) {
    if (shuttingDown_ || replacement.program.trimmed().isEmpty()) return std::nullopt;
    if (find(currentId)) {
        (void)removeEngine(currentId);
    }
    const auto added = addEngine(replacement);
    if (added && pending_) {
        startReadyEngines();
    }
    return added;
}

EngineCapabilities AnalysisManager::engineCapabilities(quint64 id) const {
    const auto* entry = find(id);
    if (!entry || !entry->process) return {};
    return detectEngineCapabilities(entry->process->options());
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

QString AnalysisManager::engineFingerprint(quint64 id) const {
    const auto* entry = find(id);
    return entry ? entry->engineFingerprint : QString();
}

QJsonObject AnalysisManager::completedRequestProvenance(quint64 id, quint64 requestId) const {
    const auto* entry = find(id);
    if (!entry || entry->lastCompletedRequest != requestId) return {};
    return entry->activeCacheProvenance;
}

UciProcess::State AnalysisManager::engineState(quint64 id) const {
    const auto* entry = find(id);
    return entry ? entry->process->state() : UciProcess::State::Stopped;
}

bool AnalysisManager::engineReadyForAnalysis(quint64 id) const {
    const auto* entry = find(id);
    return entry && !entry->removalRequested && entry->fingerprintReady &&
           entry->process->state() == UciProcess::State::Ready;
}

bool AnalysisManager::hasActiveRequest() const {
    return std::any_of(engines_.begin(), engines_.end(), [](const auto& entry) {
        return entry->activeRequest != 0 || entry->process->isSearching();
    });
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
        request.movetimeMs < 0 || request.movetimeMs > 3'600'000 ||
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
    if (state == UciProcess::State::Ready) prepareEngineFingerprint(entry);
    if (state == UciProcess::State::Ready || state == UciProcess::State::Failed) startReadyEngines();
    if (state == UciProcess::State::Stopped) {
        removeStoppedEntries();
        if (shuttingDown_ && allStopped()) emit allEnginesStopped();
    }
}

void AnalysisManager::onSearchFinished(Entry& entry, quint64 generation) {
    if (generation != entry.searchGeneration) return;
    const auto completedRequest = entry.activeRequest;
    bool hasEveryPv = false;
    if (pending_ && completedRequest == pending_->id && !pending_->request.infinite &&
        !entry.activeCacheKey.isEmpty()) {
        hasEveryPv = true;
        const int expectedPv = entry.appliedMultiPv > 0 ? entry.appliedMultiPv : 1;
        for (int rank = 1; rank <= expectedPv; ++rank)
            if (!entry.scoredInfo.contains(rank) || entry.scoredInfoDepth.value(rank) < pending_->request.depth) {
                hasEveryPv = false;
                break;
            }
    }
    if (hasEveryPv) {
        zelyrachess::analysis::CachedAnalysis cached{entry.activeCacheKey, entry.activeCacheProvenance, {}};
        for (auto it = entry.scoredInfo.cbegin(); it != entry.scoredInfo.cend(); ++it) cached.infoLines.push_back(it.value());
        (void)cache_.store(cached);
    }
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

void AnalysisManager::prepareEngineFingerprint(Entry& entry) {
    if (entry.fingerprintReady || entry.fingerprintPending || entry.process->state() != UciProcess::State::Ready) return;
    entry.fingerprintPending = true;
    const auto id = entry.id;
    const auto program = entry.program;
    const auto arguments = entry.arguments;
    const auto name = entry.displayName;
    const auto author = entry.engineAuthor;
    const auto options = entry.process->options();
    auto* watcher = new QFutureWatcher<EngineFingerprint>(this);
    connect(watcher, &QFutureWatcher<EngineFingerprint>::finished, this, [this, id, watcher] {
        if (auto* current = find(id)) {
            const auto result = watcher->result();
            current->engineFingerprint = result.digest;
            current->engineProvenance = result.provenance;
            current->fingerprintPending = false;
            current->fingerprintReady = true;
            // Fingerprinting only enables an optional cache. If it fails, run the
            // normal engine search without caching; do not report an engine failure.
            startReadyEngines();
        }
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([program, arguments, name, author, options] {
        return calculateEngineFingerprint(program, arguments, name, author, options);
    }));
}

void AnalysisManager::configureAndStart(Entry& entry) {
    if (!pending_ || entry.process->state() != UciProcess::State::Ready || entry.process->isSearching()) return;
    if (!entry.fingerprintReady) return;
    if (entry.lastCompletedRequest == pending_->id) return;
    const auto rejectRequest = [this, &entry](const QString& message) {
        if (!pending_) return;
        const auto requestId = pending_->id;
        emit engineError(entry.id, message);
        entry.lastCompletedRequest = requestId;
        entry.activeRequest = 0;
        QTimer::singleShot(0, this, [this, engineId = entry.id, requestId] {
            emit analysisFinished(engineId, requestId);
            startReadyEngines();
        });
    };
    const auto request = pending_->request;
    bool changed = false;
    auto option = entry.process->options().constFind(QStringLiteral("UCI_Chess960"));
    if (option == entry.process->options().cend()) {
        for (auto it = entry.process->options().cbegin(); it != entry.process->options().cend(); ++it)
            if (it.key().compare(QStringLiteral("UCI_Chess960"), Qt::CaseInsensitive) == 0) { option = it; break; }
    }
    if (request.chess960) {
        if (option == entry.process->options().cend() || option->type != UciOption::Type::Check) {
            rejectRequest(QStringLiteral("Engine does not advertise UCI_Chess960"));
            return;
        }
        if (!entry.appliedChess960.has_value() || *entry.appliedChess960 != request.chess960) {
            if (!entry.process->setOption(option.key(), QStringLiteral("true"))) {
                rejectRequest(QStringLiteral("Engine rejected UCI_Chess960"));
                return;
            }
            entry.appliedChess960 = true;
            emit engineOptionApplied(entry.id, option.key(), QStringLiteral("true"));
            changed = true;
        }
    } else if (option != entry.process->options().cend() && option->type == UciOption::Type::Check &&
               (!entry.appliedChess960.has_value() || *entry.appliedChess960)) {
        if (!entry.process->setOption(option.key(), QStringLiteral("false"))) {
            rejectRequest(QStringLiteral("Engine rejected UCI_Chess960=false"));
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
            rejectRequest(QStringLiteral("Engine rejected UCI_ShowWDL"));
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
                rejectRequest(QStringLiteral("Engine rejected MultiPV setting"));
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
            rejectRequest(QStringLiteral("Engine did not acknowledge analysis options"));
        }
        return;
    }
    const auto currentRequest = pending_->id;
    entry.scoredInfo.clear();
    entry.scoredInfoDepth.clear();
    entry.activeCacheKey.clear();
    entry.activeCacheProvenance = {};
    if (!request.infinite && !entry.engineFingerprint.isEmpty()) {
        QJsonArray moves;
        for (const auto& move : request.moves) moves.append(move);
        QJsonObject effectiveOptions;
        for (auto it = entry.process->options().cbegin(); it != entry.process->options().cend(); ++it)
            effectiveOptions.insert(it.key(), it->defaultValue);
        const auto wdlName = optionName(entry.process->options(), QStringLiteral("UCI_ShowWDL"));
        const auto chess960Name = optionName(entry.process->options(), QStringLiteral("UCI_Chess960"));
        const auto multiPvName = optionName(entry.process->options(), QStringLiteral("MultiPV"));
        if (!wdlName.isEmpty() && entry.appliedWdl) effectiveOptions.insert(wdlName, true);
        if (!chess960Name.isEmpty() && entry.appliedChess960.has_value())
            effectiveOptions.insert(chess960Name, *entry.appliedChess960);
        if (!multiPvName.isEmpty() && entry.appliedMultiPv > 0) effectiveOptions.insert(multiPvName, entry.appliedMultiPv);
        const int effectivePv = entry.appliedMultiPv > 0 ? entry.appliedMultiPv : 1;
        const bool isTimed = request.movetimeMs > 0;
        entry.activeCacheProvenance = QJsonObject{
            {QStringLiteral("engineFingerprint"), entry.engineFingerprint},
            {QStringLiteral("engine"), entry.engineProvenance},
            {QStringLiteral("engineName"), entry.displayName},
            {QStringLiteral("engineAuthor"), entry.engineAuthor},
            {QStringLiteral("effectiveOptions"), effectiveOptions},
            {QStringLiteral("rootFen"), request.fen},
            {QStringLiteral("moves"), moves},
            {QStringLiteral("chess960"), request.chess960},
            {QStringLiteral("depth"), request.depth},
            {QStringLiteral("movetimeMs"), request.movetimeMs},
            {QStringLiteral("budgetKind"), isTimed ? QStringLiteral("movetime_ms") : QStringLiteral("depth")},
            {QStringLiteral("budgetValue"), isTimed ? request.movetimeMs : request.depth},
            {QStringLiteral("multiPv"), effectivePv},
            {QStringLiteral("scorePerspective"), QStringLiteral("side-to-move; normalized by consumer")}};
        const auto keyData = QJsonDocument(entry.activeCacheProvenance).toJson(QJsonDocument::Compact);
        entry.activeCacheKey = isTimed ? QString()
            : QString::fromLatin1(QCryptographicHash::hash(keyData, QCryptographicHash::Sha256).toHex());
        if (!entry.activeCacheKey.isEmpty()) {
            if (const auto hit = cache_.lookup(entry.activeCacheKey);
                hit && validCachedInfo(hit->infoLines, request.depth, effectivePv)) {
                entry.lastCompletedRequest = currentRequest;
                entry.activeRequest = currentRequest;
                QTimer::singleShot(0, this, [this, id = entry.id, currentRequest, hit = *hit] {
                    if (!pending_ || pending_->id != currentRequest) return;
                    auto* current = find(id);
                    if (!current || current->removalRequested || current->activeRequest != currentRequest) return;
                    emit analysisCacheHit(id, currentRequest, hit.provenance);
                    for (const auto& line : hit.infoLines) emit analysisInfo(id, currentRequest, line);
                    current->activeRequest = 0;
                    emit analysisFinished(id, currentRequest);
                    startReadyEngines();
                });
                return;
            }
        }
    }
    QStringList searchMoves;
    if (!request.excludedMoves.isEmpty()) {
        auto targetPos = chess::Position::fromFen(request.fen.toStdString(), request.chess960);
        for (const auto& token : request.moves) {
            if (!targetPos) break;
            const auto parsedMove = notation::parseUci(*targetPos, token.toStdString());
            if (!parsedMove) { targetPos.reset(); break; }
            targetPos = targetPos->played(*parsedMove);
        }
        if (targetPos) {
            searchMoves = zelyrachess::analysis::computeAllowedSearchMoves(*targetPos, request.excludedMoves);
            if (searchMoves.isEmpty()) {
                rejectRequest(QStringLiteral("All legal moves were excluded from analysis"));
                return;
            }
        }
    }
    if (!entry.process->sendPosition(request.fen, request.moves)) {
        rejectRequest(QStringLiteral("Engine rejected analysis position"));
        return;
    }
    const bool started = request.infinite
        ? entry.process->goInfinite(searchMoves)
        : (request.movetimeMs > 0
            ? entry.process->goMoveTime(request.movetimeMs, searchMoves)
            : entry.process->goDepth(request.depth, searchMoves));
    if (!started) {
        rejectRequest(QStringLiteral("Engine could not start analysis"));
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
