#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QString>
#include <QUrl>

#include <optional>

namespace zelyrachess::services {

inline constexpr qsizetype kPgnShareMaxBytes = 32 * 1024;

struct PgnShareResponse {
    enum class Status { Success, NetworkError, TooLarge, InvalidPgn, RateLimited, HttpError, InvalidResponse };
    Status status = Status::InvalidResponse;
    QUrl viewerUrl;
};

inline std::optional<QByteArray> pgnShareRequestBody(const QByteArray& pgnUtf8) {
    if (pgnUtf8.size() > kPgnShareMaxBytes) return std::nullopt;
    auto body = QJsonDocument(QJsonObject{{QStringLiteral("pgn"), QString::fromUtf8(pgnUtf8)}})
        .toJson(QJsonDocument::Compact);
    if (body.size() > kPgnShareMaxBytes) return std::nullopt;
    return body;
}

inline QUrl pgnShareApiEndpoint() {
    return QUrl(QStringLiteral("https://zelyra.eu/pgn-api/games"));
}

inline QNetworkReply* postPgnShare(QNetworkAccessManager& manager, const QByteArray& pgnUtf8,
                                   const QUrl& endpoint = pgnShareApiEndpoint()) {
    const auto body = pgnShareRequestBody(pgnUtf8);
    if (!body) return nullptr;
    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json; charset=utf-8"));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(15000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    return manager.post(request, *body);
}

inline PgnShareResponse parsePgnShareResponse(int httpStatus, const QByteArray& body,
                                              bool networkError = false, bool responseTooLarge = false) {
    if (responseTooLarge) return {PgnShareResponse::Status::TooLarge, {}};
    if (httpStatus == 422) return {PgnShareResponse::Status::InvalidPgn, {}};
    if (httpStatus == 429) return {PgnShareResponse::Status::RateLimited, {}};
    if (networkError && httpStatus == 0) return {PgnShareResponse::Status::NetworkError, {}};
    if (httpStatus < 200 || httpStatus >= 300) return {PgnShareResponse::Status::HttpError, {}};

    QJsonParseError error;
    const auto json = QJsonDocument::fromJson(body, &error);
    if (error.error != QJsonParseError::NoError || !json.isObject())
        return {PgnShareResponse::Status::InvalidResponse, {}};
    const auto url = QUrl(json.object().value(QStringLiteral("viewer_url")).toString(), QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != QStringLiteral("https") ||
        url.host().compare(QStringLiteral("zelyra.eu"), Qt::CaseInsensitive) != 0 ||
        !url.userName().isEmpty() || !url.password().isEmpty() ||
        (url.port(-1) != -1 && url.port() != 443) || url.path().isEmpty())
        return {PgnShareResponse::Status::InvalidResponse, {}};
    return {PgnShareResponse::Status::Success, url};
}

} // namespace zelyrachess::services
