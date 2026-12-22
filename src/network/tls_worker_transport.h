#pragma once

#include "network/network_worker_trust.h"

#include <QHostAddress>
#include <QObject>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QTcpServer>
#include <functional>

namespace zelyrachess::network {

struct TlsIdentity {
    QSslCertificate certificate;
    QSslKey privateKey;
    [[nodiscard]] bool valid() const { return !certificate.isNull() && !privateKey.isNull(); }
};

// Mutual-TLS server for network workers: requires client certificate AND explicit SHA-256 pin in NetworkWorkerTrustStore.
class MutualTlsWorkerServer final : public QTcpServer {
public:
    std::function<void(const QString& peerId, const WorkerProtocolMessage& msg, QSslSocket* socket)> onMessage;
    std::function<void(const QString& reason)> onPeerRejected;
    std::function<void(const QString& peerId)> onPeerAuthenticated;

    MutualTlsWorkerServer(TlsIdentity serverIdentity, const NetworkWorkerTrustStore& trustStore, QObject* parent = nullptr)
        : QTcpServer(parent), identity_(std::move(serverIdentity)), trustStore_(trustStore) {}

    bool startListening(const QHostAddress& address = QHostAddress::LocalHost, quint16 port = 0) {
        if (!identity_.valid()) return false;
        return listen(address, port);
    }

protected:
    void incomingConnection(qintptr socketDescriptor) override {
        auto* socket = new QSslSocket(this);
        if (!socket->setSocketDescriptor(socketDescriptor)) {
            delete socket;
            return;
        }
        QSslConfiguration cfg = QSslConfiguration::defaultConfiguration();
        cfg.setProtocol(QSsl::TlsV1_2OrLater);
        cfg.setLocalCertificate(identity_.certificate);
        cfg.setPrivateKey(identity_.privateKey);
        cfg.setPeerVerifyMode(QSslSocket::VerifyPeer);
        // Self-signed peer certs are verified explicitly via SHA-256 fingerprint pinning in trustStore_.
        socket->setSslConfiguration(cfg);

        connect(socket, &QSslSocket::sslErrors, socket, [this, socket](const QList<QSslError>& errors) {
            const QSslCertificate peerCert = socket->peerCertificate();
            if (!peerCert.isNull() && trustStore_.isCertificateTrusted(peerCert)) {
                socket->ignoreSslErrors(errors);
            } else {
                if (onPeerRejected) onPeerRejected(QStringLiteral("Untrusted or missing client certificate"));
                socket->abort();
            }
        });

        connect(socket, &QSslSocket::encrypted, this, [this, socket] {
            const auto trusted = trustStore_.findByCertificate(socket->peerCertificate());
            if (!trusted) {
                if (onPeerRejected) onPeerRejected(QStringLiteral("Client certificate not pinned in trust store"));
                socket->abort();
                return;
            }
            socket->setProperty("zelyraPeerId", trusted->peerId);
            if (onPeerAuthenticated) onPeerAuthenticated(trusted->peerId);
        });

        auto buffer = std::make_shared<QByteArray>();
        connect(socket, &QSslSocket::readyRead, this, [this, socket, buffer] {
            if (!socket->isEncrypted()) return;
            const QString peerId = socket->property("zelyraPeerId").toString();
            if (peerId.isEmpty()) { socket->abort(); return; }
            buffer->append(socket->readAll());
            if (buffer->size() > kMaxWorkerMessageBytes * 2) {
                socket->abort();
                return;
            }
            while (true) {
                const int nl = buffer->indexOf('\n');
                if (nl < 0) break;
                const QByteArray raw = buffer->left(nl);
                buffer->remove(0, nl + 1);
                const auto msg = decodeWorkerMessage(raw);
                if (!msg) {
                    const WorkerProtocolMessage err{
                        WorkerCommand::Error, peerId,
                        QJsonObject{{QStringLiteral("reason"), QStringLiteral("Invalid or disallowed protocol command")}}};
                    socket->write(encodeWorkerMessage(err));
                    socket->flush();
                    continue;
                }
                if (onMessage) onMessage(peerId, *msg, socket);
            }
        });
        connect(socket, &QSslSocket::disconnected, socket, &QObject::deleteLater);
        socket->startServerEncryption();
    }

private:
    TlsIdentity identity_;
    const NetworkWorkerTrustStore& trustStore_;
};

// Mutual-TLS client connecting to a pinned coordinator server.
class MutualTlsWorkerClient final : public QObject {
public:
    std::function<void()> onAuthenticated;
    std::function<void(const QString& reason)> onRejectedOrError;
    std::function<void(const WorkerProtocolMessage& msg)> onMessage;

    MutualTlsWorkerClient(TlsIdentity clientIdentity, const NetworkWorkerTrustStore& trustStore, QObject* parent = nullptr)
        : QObject(parent), identity_(std::move(clientIdentity)), trustStore_(trustStore), socket_(new QSslSocket(this)) {
        connect(socket_, &QSslSocket::sslErrors, this, [this](const QList<QSslError>& errors) {
            const QSslCertificate serverCert = socket_->peerCertificate();
            if (!serverCert.isNull() && trustStore_.isCertificateTrusted(serverCert)) {
                socket_->ignoreSslErrors(errors);
            } else {
                if (onRejectedOrError) onRejectedOrError(QStringLiteral("Server certificate is not trusted"));
                socket_->abort();
            }
        });
        connect(socket_, &QSslSocket::encrypted, this, [this] {
            if (!trustStore_.isCertificateTrusted(socket_->peerCertificate())) {
                if (onRejectedOrError) onRejectedOrError(QStringLiteral("Server certificate not pinned"));
                socket_->abort();
                return;
            }
            authenticated_ = true;
            if (onAuthenticated) onAuthenticated();
        });
        connect(socket_, &QSslSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
            authenticated_ = false;
            if (onRejectedOrError) onRejectedOrError(socket_->errorString());
        });
        connect(socket_, &QSslSocket::disconnected, this, [this] {
            authenticated_ = false;
        });
        connect(socket_, &QSslSocket::readyRead, this, [this] {
            if (!authenticated_) return;
            buffer_.append(socket_->readAll());
            if (buffer_.size() > kMaxWorkerMessageBytes * 2) {
                socket_->abort();
                return;
            }
            while (true) {
                const int nl = buffer_.indexOf('\n');
                if (nl < 0) break;
                const QByteArray raw = buffer_.left(nl);
                buffer_.remove(0, nl + 1);
                if (const auto msg = decodeWorkerMessage(raw); msg && onMessage) {
                    onMessage(*msg);
                }
            }
        });
    }

    bool connectToCoordinator(const QString& host, quint16 port) {
        if (!identity_.valid() || port == 0) return false;
        authenticated_ = false;
        buffer_.clear();
        QSslConfiguration cfg = QSslConfiguration::defaultConfiguration();
        cfg.setProtocol(QSsl::TlsV1_2OrLater);
        cfg.setLocalCertificate(identity_.certificate);
        cfg.setPrivateKey(identity_.privateKey);
        cfg.setPeerVerifyMode(QSslSocket::VerifyPeer);
        socket_->setSslConfiguration(cfg);
        socket_->connectToHostEncrypted(host, port);
        return true;
    }

    bool sendMessage(const WorkerProtocolMessage& msg) {
        if (!authenticated_ || !socket_->isEncrypted()) return false;
        const QByteArray encoded = encodeWorkerMessage(msg);
        if (encoded.size() > kMaxWorkerMessageBytes) return false;
        return socket_->write(encoded) == encoded.size() && socket_->flush();
    }

    void disconnectFromCoordinator() {
        authenticated_ = false;
        socket_->abort();
    }

    [[nodiscard]] bool isAuthenticated() const { return authenticated_; }

private:
    TlsIdentity identity_;
    const NetworkWorkerTrustStore& trustStore_;
    QSslSocket* socket_ = nullptr;
    QByteArray buffer_;
    bool authenticated_ = false;
};

} // namespace zelyrachess::network
