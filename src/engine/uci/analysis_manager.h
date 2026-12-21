#pragma once

#include "engine/uci/uci_process.h"
#include "analysis/analysis_cache.h"
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace zelyrachess::engine {

struct AnalysisEngineProfile {
    QString program;
    QStringList arguments;
    QString name;
};

struct AnalysisRequest {
    QString fen;
    QStringList moves;
    QStringList excludedMoves;
    bool chess960 = false;
    int depth = 16;
    int movetimeMs = 0;
    int multiPv = 1;
    bool infinite = true;
};

struct EngineCapabilities {
    bool supportsMultiPv = false;
    bool supportsChess960 = false;
    bool supportsWdl = false;
    bool supportsLearning = false;
    QStringList learningOptions;
};

[[nodiscard]] EngineCapabilities detectEngineCapabilities(const QMap<QString, UciOption>& options);

class AnalysisManager final : public QObject {
    Q_OBJECT
public:
    static constexpr std::size_t kMaxEngines = 8;
    explicit AnalysisManager(QObject* parent = nullptr, QString cacheDirectory = {});
    ~AnalysisManager() override;

    [[nodiscard]] std::optional<quint64> addEngine(const AnalysisEngineProfile& profile);
    [[nodiscard]] std::optional<quint64> switchEngine(quint64 currentId, const AnalysisEngineProfile& replacement);
    bool removeEngine(quint64 id);
    [[nodiscard]] std::vector<quint64> engineIds() const;
    [[nodiscard]] QString engineName(quint64 id) const;
    [[nodiscard]] QString engineFingerprint(quint64 id) const;
    [[nodiscard]] EngineCapabilities engineCapabilities(quint64 id) const;
    [[nodiscard]] QJsonObject completedRequestProvenance(quint64 id, quint64 requestId) const;
    [[nodiscard]] UciProcess::State engineState(quint64 id) const;
    [[nodiscard]] bool engineReadyForAnalysis(quint64 id) const;
    [[nodiscard]] bool hasActiveRequest() const;
    [[nodiscard]] std::size_t engineCount() const { return engines_.size(); }
    [[nodiscard]] quint64 currentRequestId() const;
    [[nodiscard]] bool allStopped() const;

    bool analyze(AnalysisRequest request);
    void stop();
    void shutdown();

signals:
    void engineAdded(quint64 id, const QString& name);
    void engineRemoved(quint64 id);
    void engineStateChanged(quint64 id, zelyrachess::engine::UciProcess::State state);
    void analysisInfo(quint64 id, quint64 requestId, const QString& line);
    void analysisFinished(quint64 id, quint64 requestId);
    void analysisCacheHit(quint64 id, quint64 requestId, const QJsonObject& provenance);
    void engineOptionApplied(quint64 id, const QString& name, const QString& value);
    void engineError(quint64 id, const QString& message);
    void allEnginesStopped();

private:
    struct Entry;
    struct PendingRequest;
    Entry* find(quint64 id) const;
    void configureAndStart(Entry& entry);
    void prepareEngineFingerprint(Entry& entry);
    void onStateChanged(Entry& entry, UciProcess::State state);
    void onSearchFinished(Entry& entry, quint64 generation);
    void startReadyEngines();
    void removeStoppedEntries();

    std::vector<std::unique_ptr<Entry>> engines_;
    zelyrachess::analysis::AnalysisCache cache_;
    std::unique_ptr<PendingRequest> pending_;
    quint64 nextEngineId_ = 1;
    quint64 nextRequestId_ = 1;
    bool shuttingDown_ = false;
};

} // namespace zelyrachess::engine
