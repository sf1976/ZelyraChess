#pragma once

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSslCertificate>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cctype>
#include <map>
#include <optional>

namespace zelyrachess::network {

constexpr qsizetype kMaxWorkerMessageBytes = 64 * 1024;
constexpr const char* kWorkerProtocolVersion = "zelyra-worker/v1";

struct TrustedWorkerPeer {
    QString peerId;
    QString label;
    QString sha256Fingerprint; // lowercase 64-hex SHA-256 of DER certificate
    bool allowSubmitResults = true;
};

[[nodiscard]] inline QString normalizeSha256Fingerprint(const QString& raw) {
    QString out;
    out.reserve(64);
    for (const QChar ch : raw) {
        if (ch == QLatin1Char(':') || ch == QLatin1Char(' ') || ch == QLatin1Char('-')) continue;
        const ushort u = ch.unicode();
        if ((u >= '0' && u <= '9') || (u >= 'a' && u <= 'f') || (u >= 'A' && u <= 'F')) {
            out.append(ch.toLower());
        } else {
            return {};
        }
    }
    return out.size() == 64 ? out : QString{};
}

[[nodiscard]] inline QString certificateSha256Hex(const QSslCertificate& cert) {
    if (cert.isNull()) return {};
    return QString::fromLatin1(cert.digest(QCryptographicHash::Sha256).toHex()).toLower();
}

// Explicit certificate-pinned trust store for mTLS network workers.
// No peer is trusted implicitly; every remote worker or coordinator certificate must be explicitly pinned.
class NetworkWorkerTrustStore final {
public:
    explicit NetworkWorkerTrustStore(QString storePath = {}) : storePath_(std::move(storePath)) {}

    bool trustPeer(const QString& peerId, const QString& sha256Hex, const QString& label = {}) {
        const QString cleanId = peerId.trimmed();
        const QString normFp = normalizeSha256Fingerprint(sha256Hex);
        if (cleanId.isEmpty() || cleanId.size() > 128 || normFp.isEmpty()) return false;
        peers_[cleanId] = TrustedWorkerPeer{cleanId, label.trimmed().left(128), normFp, true};
        return storePath_.isEmpty() ? true : save();
    }

    bool trustCertificate(const QString& peerId, const QSslCertificate& cert, const QString& label = {}) {
        return trustPeer(peerId, certificateSha256Hex(cert), label);
    }

    bool revokePeer(const QString& peerId) {
        if (peers_.erase(peerId.trimmed()) == 0) return false;
        return storePath_.isEmpty() ? true : save();
    }

    [[nodiscard]] std::optional<TrustedWorkerPeer> findByCertificate(const QSslCertificate& cert) const {
        const QString fp = certificateSha256Hex(cert);
        if (fp.isEmpty()) return std::nullopt;
        for (const auto& [id, peer] : peers_) {
            if (peer.sha256Fingerprint == fp) return peer;
        }
        return std::nullopt;
    }

    [[nodiscard]] bool isCertificateTrusted(const QSslCertificate& cert) const {
        return findByCertificate(cert).has_value();
    }

    [[nodiscard]] std::size_t peerCount() const { return peers_.size(); }

    bool save() const {
        if (storePath_.isEmpty()) return false;
        if (!QDir().mkpath(QFileInfo(storePath_).absolutePath())) return false;
        QJsonArray arr;
        for (const auto& [id, peer] : peers_) {
            arr.append(QJsonObject{
                {QStringLiteral("peerId"), peer.peerId},
                {QStringLiteral("label"), peer.label},
                {QStringLiteral("sha256"), peer.sha256Fingerprint},
                {QStringLiteral("allowSubmitResults"), peer.allowSubmitResults},
            });
        }
        const QJsonObject root{
            {QStringLiteral("schema"), QStringLiteral("zelyra-worker-trust/v1")},
            {QStringLiteral("peers"), arr},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
        QSaveFile file(storePath_);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }

    bool load() {
        if (storePath_.isEmpty()) return false;
        QFile file(storePath_);
        if (!file.exists()) {
            peers_.clear();
            return true;
        }
        if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("zelyra-worker-trust/v1")) return false;
        std::map<QString, TrustedWorkerPeer> loaded;
        for (const auto& v : root.value(QStringLiteral("peers")).toArray()) {
            if (!v.isObject()) return false;
            const auto o = v.toObject();
            const QString id = o.value(QStringLiteral("peerId")).toString().trimmed();
            const QString fp = normalizeSha256Fingerprint(o.value(QStringLiteral("sha256")).toString());
            if (id.isEmpty() || fp.isEmpty()) return false;
            loaded[id] = TrustedWorkerPeer{
                id, o.value(QStringLiteral("label")).toString().left(128), fp,
                o.value(QStringLiteral("allowSubmitResults")).toBool(true)};
        }
        peers_ = std::move(loaded);
        return true;
    }

private:
    QString storePath_;
    std::map<QString, TrustedWorkerPeer> peers_;
};

// Strict command allowlist for zelyra-worker/v1. No shell/arbitrary remote execution commands exist.
enum class WorkerCommand {
    Hello,
    LeaseRequest,
    LeaseGrant,
    Heartbeat,
    SubmitResult,
    CancelLease,
    Error,
};

struct WorkerProtocolMessage {
    WorkerCommand command = WorkerCommand::Error;
    QString workerId;
    QJsonObject payload;
};

[[nodiscard]] inline QString workerCommandName(WorkerCommand cmd) {
    switch (cmd) {
        case WorkerCommand::Hello: return QStringLiteral("hello");
        case WorkerCommand::LeaseRequest: return QStringLiteral("lease_request");
        case WorkerCommand::LeaseGrant: return QStringLiteral("lease_grant");
        case WorkerCommand::Heartbeat: return QStringLiteral("heartbeat");
        case WorkerCommand::SubmitResult: return QStringLiteral("submit_result");
        case WorkerCommand::CancelLease: return QStringLiteral("cancel_lease");
        case WorkerCommand::Error: return QStringLiteral("error");
    }
    return QStringLiteral("error");
}

[[nodiscard]] inline std::optional<WorkerCommand> parseWorkerCommand(const QString& name) {
    if (name == QStringLiteral("hello")) return WorkerCommand::Hello;
    if (name == QStringLiteral("lease_request")) return WorkerCommand::LeaseRequest;
    if (name == QStringLiteral("lease_grant")) return WorkerCommand::LeaseGrant;
    if (name == QStringLiteral("heartbeat")) return WorkerCommand::Heartbeat;
    if (name == QStringLiteral("submit_result")) return WorkerCommand::SubmitResult;
    if (name == QStringLiteral("cancel_lease")) return WorkerCommand::CancelLease;
    if (name == QStringLiteral("error")) return WorkerCommand::Error;
    return std::nullopt;
}

[[nodiscard]] inline QByteArray encodeWorkerMessage(const WorkerProtocolMessage& msg) {
    const QJsonObject root{
        {QStringLiteral("protocol"), QString::fromLatin1(kWorkerProtocolVersion)},
        {QStringLiteral("command"), workerCommandName(msg.command)},
        {QStringLiteral("workerId"), msg.workerId},
        {QStringLiteral("payload"), msg.payload},
    };
    QByteArray line = QJsonDocument(root).toJson(QJsonDocument::Compact);
    line.append('\n');
    return line;
}

[[nodiscard]] inline std::optional<WorkerProtocolMessage> decodeWorkerMessage(const QByteArray& rawBytes) {
    if (rawBytes.isEmpty() || rawBytes.size() > kMaxWorkerMessageBytes) return std::nullopt;
    const auto doc = QJsonDocument::fromJson(rawBytes.trimmed());
    if (!doc.isObject()) return std::nullopt;
    const auto obj = doc.object();
    if (obj.value(QStringLiteral("protocol")).toString() != QString::fromLatin1(kWorkerProtocolVersion)) {
        return std::nullopt;
    }
    const auto cmd = parseWorkerCommand(obj.value(QStringLiteral("command")).toString());
    if (!cmd) return std::nullopt;
    const QString workerId = obj.value(QStringLiteral("workerId")).toString().trimmed();
    if (workerId.size() > 128) return std::nullopt;
    if (!obj.value(QStringLiteral("payload")).isObject()) return std::nullopt;
    return WorkerProtocolMessage{*cmd, workerId, obj.value(QStringLiteral("payload")).toObject()};
}

} // namespace zelyrachess::network
