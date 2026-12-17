#include "analysis/analysis_cache.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <algorithm>

namespace zelyrachess::analysis {
namespace {
constexpr int kFormatVersion = 1;
constexpr qsizetype kMaxEntryBytes = 160 * 1024;
constexpr qsizetype kMaxInfoLineBytes = 16 * 1024;
constexpr int kMaxInfoLines = 8;
constexpr int kMaxEntries = 512;

bool validKey(const QString& key) {
    if (key.size() != 64) return false;
    return std::all_of(key.cbegin(), key.cend(), [](QChar c) {
        return (c >= QLatin1Char('0') && c <= QLatin1Char('9')) ||
               (c >= QLatin1Char('a') && c <= QLatin1Char('f'));
    });
}

QString provenanceKey(const QJsonObject& provenance) {
    const auto bytes = QJsonDocument(provenance).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

QString entryDigest(const QJsonObject& content) {
    const auto bytes = QJsonDocument(content).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

bool validInfoLine(const QString& line) {
    if (line.isEmpty() || line.size() > kMaxInfoLineBytes || line.contains(QLatin1Char('\n')) ||
        line.contains(QLatin1Char('\r')) || line.contains(QChar::Null) ||
        !line.startsWith(QStringLiteral("info "))) return false;
    return line.toUtf8().size() <= kMaxInfoLineBytes;
}
}

AnalysisCache::AnalysisCache(QString directoryPath) : directoryPath_(std::move(directoryPath)) {}

QString AnalysisCache::entryPath(const QString& key) const {
    return QDir(directoryPath_).filePath(key + QStringLiteral(".json"));
}

std::optional<CachedAnalysis> AnalysisCache::lookup(const QString& key) const {
    if (!validKey(key)) return std::nullopt;
    QFile file(entryPath(key));
    if (!file.open(QIODevice::ReadOnly) || file.size() < 0 || file.size() > kMaxEntryBytes) return std::nullopt;
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) return std::nullopt;
    const auto root = document.object();
    if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion ||
        root.value(QStringLiteral("key")).toString() != key ||
        !root.value(QStringLiteral("provenance")).isObject() ||
        !root.value(QStringLiteral("info")).isArray()) return std::nullopt;
    const auto provenance = root.value(QStringLiteral("provenance")).toObject();
    const auto info = root.value(QStringLiteral("info")).toArray();
    const QJsonObject content{{QStringLiteral("version"), kFormatVersion},
                              {QStringLiteral("key"), key},
                              {QStringLiteral("provenance"), provenance},
                              {QStringLiteral("info"), info}};
    if (provenanceKey(provenance) != key ||
        root.value(QStringLiteral("integritySha256")).toString() != entryDigest(content)) return std::nullopt;
    if (info.isEmpty() || info.size() > kMaxInfoLines) return std::nullopt;
    CachedAnalysis result;
    result.key = key;
    result.provenance = provenance;
    for (const auto& value : info) {
        if (!value.isString()) return std::nullopt;
        const auto line = value.toString();
        if (!validInfoLine(line)) return std::nullopt;
        result.infoLines.push_back(line);
    }
    return result;
}

bool AnalysisCache::store(const CachedAnalysis& entry) {
    if (!validKey(entry.key) || entry.infoLines.isEmpty() || entry.infoLines.size() > kMaxInfoLines ||
        entry.provenance.isEmpty() || provenanceKey(entry.provenance) != entry.key) return false;
    QJsonArray info;
    for (const auto& line : entry.infoLines) {
        if (!validInfoLine(line)) return false;
        info.append(line);
    }
    if (!QDir().mkpath(directoryPath_)) return false;
    QSaveFile file(entryPath(entry.key));
    if (!file.open(QIODevice::WriteOnly)) return false;
    const QJsonObject content{
        {QStringLiteral("version"), kFormatVersion},
        {QStringLiteral("key"), entry.key},
        {QStringLiteral("provenance"), entry.provenance},
        {QStringLiteral("info"), info}};
    const auto bytes = QJsonDocument(QJsonObject{
        {QStringLiteral("version"), kFormatVersion},
        {QStringLiteral("key"), entry.key},
        {QStringLiteral("provenance"), entry.provenance},
        {QStringLiteral("info"), info},
        {QStringLiteral("integritySha256"), entryDigest(content)}}).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxEntryBytes || file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) return false;
    return prune();
}

bool AnalysisCache::prune() const {
    QDir directory(directoryPath_);
    auto entries = directory.entryInfoList({QStringLiteral("*.json")}, QDir::Files, QDir::Time);
    while (entries.size() > kMaxEntries) {
        const auto oldest = entries.takeLast();
        if (!QFile::remove(oldest.absoluteFilePath())) return false;
    }
    return true;
}

} // namespace zelyrachess::analysis
