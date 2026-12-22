#pragma once

#include "plugins/plugin_protocol.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <optional>
#include <set>

namespace zelyrachess::plugins {

// Runs external adapters in a strictly isolated child process (no shell interpolation),
// enforcing protocol versioning, explicit capability grants, license metadata, payload bounds,
// and crash/timeout containment.
class IsolatedPluginHost final {
public:
    IsolatedPluginHost() = default;
    ~IsolatedPluginHost() { stop(); }

    IsolatedPluginHost(const IsolatedPluginHost&) = delete;
    IsolatedPluginHost& operator=(const IsolatedPluginHost&) = delete;

    bool start(const QString& program,
               const QStringList& arguments,
               const std::set<PluginCapability>& allowedCapabilities,
               int handshakeTimeoutMs = 5000,
               QString* errorOut = nullptr) {
        stop();
        if (program.trimmed().isEmpty()) {
            if (errorOut) *errorOut = QStringLiteral("Plugin executable path is empty.");
            return false;
        }

        process_.setProgram(program);
        process_.setArguments(arguments);
        process_.setProcessChannelMode(QProcess::SeparateChannels);
        process_.start(QIODevice::ReadWrite);
        if (!process_.waitForStarted(handshakeTimeoutMs)) {
            if (errorOut) *errorOut = QStringLiteral("Failed to start plugin process: ") + process_.errorString();
            return false;
        }

        const QJsonObject hello{
            {QStringLiteral("protocol"), QString::fromLatin1(kPluginProtocolVersion)},
            {QStringLiteral("method"), QStringLiteral("handshake")},
        };
        const auto resp = exchangeJson(hello, handshakeTimeoutMs);
        if (!resp.ok) {
            if (errorOut) *errorOut = resp.errorMessage;
            stop();
            return false;
        }

        QString manifestError;
        const auto parsed = parsePluginManifest(resp.payload, &manifestError);
        if (!parsed) {
            if (errorOut) *errorOut = manifestError;
            stop();
            return false;
        }

        // Intersect plugin-declared capabilities with host-granted capability allowlist
        std::set<PluginCapability> effective;
        for (const auto cap : parsed->capabilities) {
            if (allowedCapabilities.contains(cap)) effective.insert(cap);
        }
        if (effective.empty()) {
            if (errorOut) *errorOut = QStringLiteral("Plugin declared no capabilities permitted by host policy.");
            stop();
            return false;
        }

        manifest_ = *parsed;
        grantedCapabilities_ = std::move(effective);
        return true;
    }

    void stop() {
        if (process_.state() != QProcess::NotRunning) {
            const QJsonObject bye{
                {QStringLiteral("protocol"), QString::fromLatin1(kPluginProtocolVersion)},
                {QStringLiteral("method"), QStringLiteral("shutdown")},
            };
            QByteArray line = QJsonDocument(bye).toJson(QJsonDocument::Compact);
            line.append('\n');
            process_.write(line);
            process_.waitForBytesWritten(300);
            if (!process_.waitForFinished(500)) {
                process_.terminate();
                if (!process_.waitForFinished(500)) {
                    process_.kill();
                    process_.waitForFinished(500);
                }
            }
        }
        manifest_.reset();
        grantedCapabilities_.clear();
    }

    [[nodiscard]] bool isRunning() const { return process_.state() == QProcess::Running && manifest_.has_value(); }
    [[nodiscard]] std::optional<PluginManifest> manifest() const { return manifest_; }
    [[nodiscard]] const std::set<PluginCapability>& grantedCapabilities() const { return grantedCapabilities_; }

    // Invokes a plugin method gated by an explicit required capability.
    [[nodiscard]] PluginResponse invoke(PluginCapability requiredCapability,
                                        const QString& method,
                                        const QJsonObject& params,
                                        int timeoutMs = 5000) {
        if (!isRunning()) {
            return {false, QStringLiteral("not_running"), QStringLiteral("Plugin process is not running."), {}};
        }
        if (!grantedCapabilities_.contains(requiredCapability)) {
            return {false, QStringLiteral("capability_denied"),
                    QStringLiteral("Capability '%1' is not granted to plugin '%2'.")
                        .arg(capabilityName(requiredCapability), manifest_->id),
                    {}};
        }
        const QJsonObject req{
            {QStringLiteral("protocol"), QString::fromLatin1(kPluginProtocolVersion)},
            {QStringLiteral("capability"), capabilityName(requiredCapability)},
            {QStringLiteral("method"), method},
            {QStringLiteral("params"), params},
        };
        const auto resp = exchangeJson(req, timeoutMs);
        if (process_.state() != QProcess::Running) {
            manifest_.reset();
            grantedCapabilities_.clear();
        }
        return resp;
    }

private:
    PluginResponse exchangeJson(const QJsonObject& req, int timeoutMs) {
        QByteArray out = QJsonDocument(req).toJson(QJsonDocument::Compact);
        if (out.size() > kMaxPluginMessageBytes) {
            return {false, QStringLiteral("payload_too_large"), QStringLiteral("Request exceeds 256 KiB limit."), {}};
        }
        out.append('\n');
        if (process_.write(out) != out.size() || !process_.waitForBytesWritten(timeoutMs)) {
            return {false, QStringLiteral("write_failed"), QStringLiteral("Failed to send request to plugin."), {}};
        }

        QByteArray buffer;
        while (!buffer.contains('\n')) {
            if (!process_.waitForReadyRead(timeoutMs)) {
                const bool crashed = process_.state() == QProcess::NotRunning;
                if (crashed) {
                    return {false, QStringLiteral("plugin_crashed"),
                            QStringLiteral("Plugin process exited unexpectedly (code %1).").arg(process_.exitCode()), {}};
                }
                stop();
                return {false, QStringLiteral("timeout"), QStringLiteral("Plugin response timed out; process terminated."), {}};
            }
            buffer.append(process_.readAllStandardOutput());
            if (buffer.size() > kMaxPluginMessageBytes) {
                stop();
                return {false, QStringLiteral("response_too_large"), QStringLiteral("Plugin response exceeded 256 KiB limit."), {}};
            }
        }

        const int nl = buffer.indexOf('\n');
        const QByteArray line = buffer.left(nl).trimmed();
        const auto doc = QJsonDocument::fromJson(line);
        if (!doc.isObject()) {
            return {false, QStringLiteral("invalid_json"), QStringLiteral("Plugin returned invalid JSON."), {}};
        }
        const auto obj = doc.object();
        if (obj.value(QStringLiteral("protocol")).toString() != QString::fromLatin1(kPluginProtocolVersion)) {
            return {false, QStringLiteral("protocol_mismatch"), QStringLiteral("Plugin response protocol mismatch."), {}};
        }
        const bool ok = obj.value(QStringLiteral("ok")).toBool(false);
        if (!ok) {
            return {false,
                    obj.value(QStringLiteral("errorCode")).toString(QStringLiteral("plugin_error")),
                    obj.value(QStringLiteral("errorMessage")).toString(QStringLiteral("Plugin reported an error.")),
                    {}};
        }
        return {true, {}, {}, obj.value(QStringLiteral("payload")).toObject()};
    }

    QProcess process_;
    std::optional<PluginManifest> manifest_;
    std::set<PluginCapability> grantedCapabilities_;
};

} // namespace zelyrachess::plugins
