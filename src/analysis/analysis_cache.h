#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <optional>

namespace zelyrachess::analysis {

struct CachedAnalysis {
    QString key;
    QJsonObject provenance;
    QStringList infoLines;
};

class AnalysisCache final {
public:
    explicit AnalysisCache(QString directoryPath);
    [[nodiscard]] std::optional<CachedAnalysis> lookup(const QString& key) const;
    bool store(const CachedAnalysis& entry);
    [[nodiscard]] QString directoryPath() const { return directoryPath_; }

private:
    QString entryPath(const QString& key) const;
    bool prune() const;
    QString directoryPath_;
};

} // namespace zelyrachess::analysis
