#pragma once

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDesktopServices>
#include <QDialog>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

namespace zelyrachess::ui {

class SharePgnDialog : public QDialog {
public:
    explicit SharePgnDialog(const QString& pgnText, QWidget* parent = nullptr)
        : QDialog(parent), network_(new QNetworkAccessManager(this)) {
        setWindowTitle(QObject::tr("Share game as link on zelyra.eu"));
        setObjectName(QStringLiteral("sharePgnDialog"));
        resize(620, 480);

        auto* layout = new QVBoxLayout(this);
        auto* info = new QLabel(
            QObject::tr("Opt-in upload: sends the PGN below to zelyra.eu/pgn-api/games and creates a public viewer link "
                        "(max. 32 KiB). Nothing is sent until you click \"Create link\"."),
            this);
        info->setWordWrap(true);
        layout->addWidget(info);

        pgnEdit_ = new QPlainTextEdit(pgnText, this);
        pgnEdit_->setObjectName(QStringLiteral("sharePgnPreviewEdit"));
        layout->addWidget(pgnEdit_, 1);

        sizeLabel_ = new QLabel(this);
        layout->addWidget(sizeLabel_);
        connect(pgnEdit_, &QPlainTextEdit::textChanged, this, [this] { updateSizeLabel(); });
        updateSizeLabel();

        anonymizeCheck_ = new QCheckBox(
            QObject::tr("Anonymize player names (White / Black) before storing"), this);
        anonymizeCheck_->setObjectName(QStringLiteral("sharePgnAnonymizeCheck"));
        anonymizeCheck_->setChecked(true);
        layout->addWidget(anonymizeCheck_);

        auto* resultRow = new QHBoxLayout();
        linkEdit_ = new QLineEdit(this);
        linkEdit_->setObjectName(QStringLiteral("sharePgnResultLink"));
        linkEdit_->setReadOnly(true);
        linkEdit_->setPlaceholderText(QObject::tr("Viewer link will appear here…"));
        openBtn_ = new QPushButton(QObject::tr("Open in browser"), this);
        openBtn_->setEnabled(false);
        connect(openBtn_, &QPushButton::clicked, this, [this] {
            const QUrl url(linkEdit_->text().trimmed());
            if (url.isValid()) QDesktopServices::openUrl(url);
        });
        resultRow->addWidget(linkEdit_, 1);
        resultRow->addWidget(openBtn_);
        layout->addLayout(resultRow);

        statusLabel_ = new QLabel(this);
        statusLabel_->setWordWrap(true);
        layout->addWidget(statusLabel_);

        auto* btnRow = new QHBoxLayout();
        uploadBtn_ = new QPushButton(QObject::tr("Create viewer link on zelyra.eu"), this);
        uploadBtn_->setObjectName(QStringLiteral("sharePgnUploadButton"));
        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);
        connect(uploadBtn_, &QPushButton::clicked, this, [this] { submitPgn(); });
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
        btnRow->addWidget(uploadBtn_);
        btnRow->addStretch();
        btnRow->addWidget(closeBtn);
        layout->addLayout(btnRow);
    }

private:
    static constexpr int kMaxBytes = 32768;

    void updateSizeLabel() {
        const qsizetype bytes = pgnEdit_->toPlainText().toUtf8().size();
        sizeLabel_->setText(
            QObject::tr("PGN size: %1 / 32,768 bytes").arg(bytes)
            + (bytes > kMaxBytes ? QStringLiteral("  —  ") + QObject::tr("Exceeds 32 KiB limit") : QString()));
    }

    void submitPgn() {
        const QString pgn = pgnEdit_->toPlainText().trimmed();
        if (pgn.isEmpty()) {
            statusLabel_->setText(QObject::tr("PGN text is empty."));
            return;
        }
        if (pgn.toUtf8().size() > kMaxBytes) {
            statusLabel_->setText(QObject::tr("PGN exceeds the 32 KiB upload limit."));
            return;
        }

        uploadBtn_->setEnabled(false);
        statusLabel_->setText(QObject::tr("Uploading to zelyra.eu…"));

        QNetworkRequest req(QUrl(QStringLiteral("https://zelyra.eu/pgn-api/games")));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        req.setRawHeader("Accept", "application/json");
        req.setRawHeader("User-Agent", "ZelyraChess/2.0");

        QJsonObject payload;
        payload.insert(QStringLiteral("pgn"), pgn);
        payload.insert(QStringLiteral("anonymize_players"), anonymizeCheck_->isChecked());

        auto* reply = network_->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
        connect(reply, &QNetworkReply::finished, this, [this, reply] {
            reply->deleteLater();
            uploadBtn_->setEnabled(true);
            const QByteArray body = reply->readAll();
            const auto doc = QJsonDocument::fromJson(body);
            const QJsonObject obj = doc.object();
            if (reply->error() != QNetworkReply::NoError || !obj.contains(QStringLiteral("viewer_url"))) {
                const QString msg = obj.value(QStringLiteral("message")).toString();
                statusLabel_->setText(msg.isEmpty()
                    ? QObject::tr("Upload failed: %1").arg(reply->errorString())
                    : msg);
                return;
            }
            const QString url = obj.value(QStringLiteral("viewer_url")).toString();
            linkEdit_->setText(url);
            openBtn_->setEnabled(true);
            if (auto* cb = QApplication::clipboard()) cb->setText(url);
            statusLabel_->setText(QObject::tr("Link created and copied to clipboard!"));
        });
    }

    QNetworkAccessManager* network_ = nullptr;
    QPlainTextEdit* pgnEdit_ = nullptr;
    QLabel* sizeLabel_ = nullptr;
    QCheckBox* anonymizeCheck_ = nullptr;
    QLineEdit* linkEdit_ = nullptr;
    QPushButton* openBtn_ = nullptr;
    QPushButton* uploadBtn_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

} // namespace zelyrachess::ui
