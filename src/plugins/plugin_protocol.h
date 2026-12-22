#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <optional>
#include <set>

namespace zelyrachess::plugins {

constexpr const char* kPluginProtocolVersion = "zelyra-plugin/v1";
constexpr qsizetype kMaxPluginMessageBytes = 256 * 1024;

enum class PluginCapability {
    DataSource,
    PgnImport,
    PgnExport,
    EpdImport,
    EpdExport,
    PositionAnnotation,
};

[[nodiscard]] inline QString capabilityName(PluginCapability cap) {
    switch (cap) {
        case PluginCapability::DataSource: return QStringLiteral("data_source");
        case PluginCapability::PgnImport: return QStringLiteral("pgn_import");
        case PluginCapability::PgnExport: return QStringLiteral("pgn_export");
        case PluginCapability::EpdImport: return QStringLiteral("epd_import");
        case PluginCapability::EpdExport: return QStringLiteral("epd_export");
        case PluginCapability::PositionAnnotation: return QStringLiteral("position_annotation");
    }
    return {};
}

[[nodiscard]] inline std::optional<PluginCapability> parseCapability(const QString& name) {
    if (name == QStringLiteral("data_source")) return PluginCapability::DataSource;
    if (name == QStringLiteral("pgn_import")) return PluginCapability::PgnImport;
    if (name == QStringLiteral("pgn_export")) return PluginCapability::PgnExport;
    if (name == QStringLiteral("epd_import")) return PluginCapability::EpdImport;
    if (name == QStringLiteral("epd_export")) return PluginCapability::EpdExport;
    if (name == QStringLiteral("position_annotation")) return PluginCapability::PositionAnnotation;
    return std::nullopt;
}

[[nodiscard]] inline bool isValidSpdxLicenseId(const QString& license) {
    const QString clean = license.trimmed();
    if (clean.isEmpty() || clean.size() > 128) return false;
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9.+\\-() ]+$"));
    return re.match(clean).hasMatch();
}

struct PluginManifest {
    QString protocol;
    QString id;
    QString name;
    QString version;
    QString license; // Mandatory SPDX license expression (e.g. "GPL-3.0-or-later", "MIT", "CC0-1.0")
    std::set<PluginCapability> capabilities;
};

struct PluginResponse {
    bool ok = false;
    QString errorCode;
    QString errorMessage;
    QJsonObject payload;
};

[[nodiscard]] inline std::optional<PluginManifest> parsePluginManifest(const QJsonObject& obj, QString* errorOut = nullptr) {
    const QString proto = obj.value(QStringLiteral("protocol")).toString();
    if (proto != QString::fromLatin1(kPluginProtocolVersion)) {
        if (errorOut) *errorOut = QStringLiteral("Unsupported plugin protocol version: ") + proto;
        return std::nullopt;
    }
    PluginManifest m;
    m.protocol = proto;
    m.id = obj.value(QStringLiteral("id")).toString().trimmed();
    m.name = obj.value(QStringLiteral("name")).toString().trimmed();
    m.version = obj.value(QStringLiteral("version")).toString().trimmed();
    m.license = obj.value(QStringLiteral("license")).toString().trimmed();
    if (m.id.isEmpty() || m.id.size() > 128 || m.name.isEmpty() || m.version.isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("Plugin manifest is missing id, name, or version.");
        return std::nullopt;
    }
    if (!isValidSpdxLicenseId(m.license)) {
        if (errorOut) *errorOut = QStringLiteral("Plugin manifest must declare a valid SPDX license identifier.");
        return std::nullopt;
    }
    if (!obj.value(QStringLiteral("capabilities")).isArray()) {
        if (errorOut) *errorOut = QStringLiteral("Plugin manifest must declare a capabilities array.");
        return std::nullopt;
    }
    for (const auto& entry : obj.value(QStringLiteral("capabilities")).toArray()) {
        if (!entry.isString()) {
            if (errorOut) *errorOut = QStringLiteral("Plugin capability entry must be a string.");
            return std::nullopt;
        }
        const auto cap = parseCapability(entry.toString());
        if (!cap) {
            if (errorOut) *errorOut = QStringLiteral("Unknown plugin capability: ") + entry.toString();
            return std::nullopt;
        }
        m.capabilities.insert(*cap);
    }
    if (m.capabilities.empty()) {
        if (errorOut) *errorOut = QStringLiteral("Plugin must declare at least one supported capability.");
        return std::nullopt;
    }
    return m;
}

} // namespace zelyrachess::plugins
