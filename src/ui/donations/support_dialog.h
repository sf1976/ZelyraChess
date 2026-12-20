#pragma once

#include "support_config.h"

#include <QButtonGroup>
#include <QAbstractButton>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QRegularExpression>
#include <QRadioButton>
#include <QUrl>
#include <QVBoxLayout>
#include "ui/widgets/dialog_window.h"

#include <array>
#include <utility>

namespace zelyrachess::ui {

class SupportDialog final : public QDialog {
public:
    explicit SupportDialog(QWidget* parent = nullptr,
                           QString payPalMeBase = QString::fromLatin1(ZELYRACHESS_PAYPAL_ME_URL),
                           QString informationUrl = QStringLiteral("https://zelyra.eu/donations"))
        : QDialog(parent), payPalMeBase_(std::move(payPalMeBase)), informationUrl_(std::move(informationUrl)) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("supportDialog"));
        setWindowTitle(tr("Support ZelyraChess development"));
        setMinimumWidth(540);
        resize(620, 560);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(26, 24, 26, 22);
        root->setSpacing(16);

        auto* hero = new QFrame(this);
        hero->setObjectName(QStringLiteral("supportHero"));
        auto* heroLayout = new QVBoxLayout(hero);
        heroLayout->setContentsMargins(20, 18, 20, 18);
        heroLayout->setSpacing(7);
        auto* eyebrow = new QLabel(tr("OPTIONAL · NO PAYMENT DATA IN ZELYRACHESS"), hero);
        eyebrow->setObjectName(QStringLiteral("supportEyebrow"));
        auto* title = new QLabel(tr("Help keep the project moving"), hero);
        title->setObjectName(QStringLiteral("supportTitle"));
        QFont titleFont = title->font();
        titleFont.setPointSize(titleFont.pointSize() + 5);
        titleFont.setWeight(QFont::DemiBold);
        title->setFont(titleFont);
        auto* description = new QLabel(tr("ZelyraChess is free and open source. If the software is useful to you, you can voluntarily support its continued development."), hero);
        description->setObjectName(QStringLiteral("supportDescription"));
        description->setWordWrap(true);
        heroLayout->addWidget(eyebrow);
        heroLayout->addWidget(title);
        heroLayout->addWidget(description);
        const auto base = palette().color(QPalette::AlternateBase).name();
        const auto border = palette().color(QPalette::Mid).name();
        const auto text = palette().color(QPalette::Text).name();
        hero->setStyleSheet(QStringLiteral("QFrame#supportHero{background:%1;border:1px solid %2;border-radius:14px;color:%3;} QLabel{background:transparent;color:%3;} QLabel#supportEyebrow{font-size:10px;font-weight:700;letter-spacing:1.2px;opacity:.8;} QLabel#supportDescription{line-height:1.4;}")
            .arg(base, border, text));
        root->addWidget(hero);

        auto* amountLabel = new QLabel(tr("Choose an amount"), this);
        amountLabel->setObjectName(QStringLiteral("supportAmountLabel"));
        QFont sectionFont = amountLabel->font();
        sectionFont.setWeight(QFont::DemiBold);
        amountLabel->setFont(sectionFont);
        root->addWidget(amountLabel);

        amountGroup_ = new QButtonGroup(this);
        amountGroup_->setExclusive(true);
        auto* amountGrid = new QGridLayout;
        amountGrid->setSpacing(9);
        constexpr std::array<int, 5> presets{5, 10, 25, 50, 100};
        for (std::size_t index = 0; index < presets.size(); ++index) {
            auto* button = new QPushButton(this);
            button->setObjectName(QStringLiteral("supportPreset%1").arg(presets[index]));
            button->setCheckable(true);
            button->setMinimumHeight(45);
            button->setCursor(Qt::PointingHandCursor);
            amountGroup_->addButton(button, presets[index]);
            amountGrid->addWidget(button, static_cast<int>(index / 3), static_cast<int>(index % 3));
            QObject::connect(button, &QPushButton::clicked, this, [this, value = presets[index]] {
                updatingAmount_ = true;
                amount_->setValue(value);
                updatingAmount_ = false;
                customAmountButton_->setChecked(false);
                updateContinueText();
            });
        }
        customAmountButton_ = new QPushButton(tr("Custom amount"), this);
        customAmountButton_->setObjectName(QStringLiteral("supportCustomAmount"));
        customAmountButton_->setCheckable(true);
        customAmountButton_->setMinimumHeight(45);
        amountGroup_->addButton(customAmountButton_, -1);
        amountGrid->addWidget(customAmountButton_, 1, 2);
        QObject::connect(customAmountButton_, &QPushButton::clicked, this, [this] {
            updateContinueText();
            amount_->setFocus();
        });
        root->addLayout(amountGrid);

        auto* detailRow = new QGridLayout;
        detailRow->setHorizontalSpacing(12);
        auto* customLabel = new QLabel(tr("Your amount"), this);
        detailRow->addWidget(customLabel, 0, 0);
        amount_ = new QDoubleSpinBox(this);
        amount_->setObjectName(QStringLiteral("supportAmount"));
        amount_->setRange(1.0, 1000000.0);
        amount_->setDecimals(2);
        amount_->setValue(10.0);
        amount_->setSingleStep(1.0);
        amount_->setMinimumHeight(40);
        detailRow->addWidget(amount_, 0, 1);
        auto* currencyLabel = new QLabel(tr("Currency"), this);
        detailRow->addWidget(currencyLabel, 0, 2);
        currency_ = new QComboBox(this);
        currency_->setObjectName(QStringLiteral("supportCurrency"));
        const std::array<std::pair<const char*, QString>, 21> currencies{{
            {"EUR", tr("Euro")}, {"USD", tr("US dollar")}, {"GBP", tr("Pound sterling")},
            {"CAD", tr("Canadian dollar")}, {"AUD", tr("Australian dollar")}, {"CHF", tr("Swiss franc")},
            {"JPY", tr("Japanese yen")}, {"PLN", tr("Polish złoty")}, {"CZK", tr("Czech koruna")},
            {"SEK", tr("Swedish krona")}, {"NOK", tr("Norwegian krone")}, {"DKK", tr("Danish krone")},
            {"NZD", tr("New Zealand dollar")}, {"MXN", tr("Mexican peso")}, {"HKD", tr("Hong Kong dollar")},
            {"SGD", tr("Singapore dollar")}, {"PHP", tr("Philippine peso")}, {"THB", tr("Thai baht")},
            {"ILS", tr("Israeli new shekel")}, {"HUF", tr("Hungarian forint")}, {"TWD", tr("New Taiwan dollar")},
        }};
        for (const auto& [code, name] : currencies) currency_->addItem(name + QStringLiteral(" (%1)").arg(QString::fromLatin1(code)), QString::fromLatin1(code));
        currency_->setMinimumHeight(40);
        detailRow->addWidget(currency_, 0, 3);
        detailRow->setColumnStretch(1, 1);
        detailRow->setColumnStretch(3, 1);
        root->addLayout(detailRow);

        auto* caveat = new QLabel(tr("PayPal.Me may limit available currencies by country or region. The payment page will show PayPal's available options."), this);
        caveat->setObjectName(QStringLiteral("supportCurrencyNote"));
        caveat->setWordWrap(true);
        caveat->setStyleSheet(QStringLiteral("color:%1;").arg(palette().color(QPalette::PlaceholderText).name()));
        root->addWidget(caveat);

        auto* legal = new QLabel(tr("Support is voluntary and given without anything in return. ZelyraChess remains completely free and open source. These payments are not tax-deductible charitable donations."), this);
        legal->setObjectName(QStringLiteral("supportLegalNotice"));
        legal->setWordWrap(true);
        root->addWidget(legal);

        auto* details = new QPushButton(tr("More about supporting ZelyraChess"), this);
        details->setObjectName(QStringLiteral("supportDetails"));
        details->setFlat(true);
        details->setCursor(Qt::PointingHandCursor);
        root->addWidget(details, 0, Qt::AlignLeft);
        QObject::connect(details, &QPushButton::clicked, this, [this] {
            QDesktopServices::openUrl(QUrl(informationUrl_, QUrl::StrictMode));
        });

        auto* footer = new QHBoxLayout;
        footer->addStretch(1);
        auto* close = new QPushButton(tr("Close"), this);
        close->setObjectName(QStringLiteral("supportClose"));
        auto* continueButton = new QPushButton(tr("Continue to PayPal"), this);
        continueButton->setObjectName(QStringLiteral("supportContinue"));
        continueButton->setDefault(true);
        footer->addWidget(close);
        footer->addWidget(continueButton);
        root->addLayout(footer);
        QObject::connect(close, &QPushButton::clicked, this, &QDialog::reject);
        QObject::connect(continueButton, &QPushButton::clicked, this, [this] { openPaymentPage(); });
        QObject::connect(amount_, &QDoubleSpinBox::valueChanged, this, [this] {
            if (updatingAmount_) return;
            customAmountButton_->setChecked(true);
            updateContinueText();
        });
        QObject::connect(currency_, &QComboBox::currentIndexChanged, this, [this] {
            const auto code = currency_->currentData().toString();
            const bool wholeUnitsOnly = code == QStringLiteral("HUF") || code == QStringLiteral("JPY") || code == QStringLiteral("TWD");
            const double previous = amount_->value();
            updatingAmount_ = true;
            amount_->setDecimals(wholeUnitsOnly ? 0 : 2);
            amount_->setSingleStep(wholeUnitsOnly ? 1.0 : 0.5);
            amount_->setValue(previous);
            updatingAmount_ = false;
            updatePresetLabels();
            updateContinueText();
        });

        amountGroup_->button(10)->setChecked(true);
        updatePresetLabels();
        updateContinueText();
    }

    [[nodiscard]] static bool isConfiguredPayPalMeUrl(const QString& baseUrl) {
        const QUrl url(baseUrl.trimmed(), QUrl::StrictMode);
        if (!url.isValid() || url.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0 ||
            url.host().compare(QStringLiteral("paypal.me"), Qt::CaseInsensitive) != 0 || !url.userInfo().isEmpty() ||
            !url.query().isEmpty() || !url.fragment().isEmpty()) return false;
        const auto segments = url.path().split(QLatin1Char('/'), Qt::SkipEmptyParts);
        return segments.size() == 1 && QRegularExpression(QStringLiteral("^[A-Za-z0-9._-]{1,64}$")).match(segments.front()).hasMatch();
    }

    [[nodiscard]] static QUrl buildPaymentUrl(const QString& baseUrl, QString amount, const QString& currency) {
        if (!isConfiguredPayPalMeUrl(baseUrl) || !QRegularExpression(QStringLiteral("^[A-Z]{3}$")).match(currency).hasMatch()) return {};
        amount = amount.trimmed();
        if (!QRegularExpression(QStringLiteral("^(?:[1-9][0-9]{0,6})(?:\\.[0-9]{1,2})?$"))
                 .match(amount).hasMatch()) return {};
        if ((currency == QStringLiteral("HUF") || currency == QStringLiteral("JPY") || currency == QStringLiteral("TWD")) && amount.contains(QLatin1Char('.'))) return {};
        QUrl url(baseUrl.trimmed(), QUrl::StrictMode);
        QString path = url.path();
        while (path.endsWith(QLatin1Char('/'))) path.chop(1);
        url.setPath(path + QLatin1Char('/') + amount + currency);
        return url;
    }

private:
    void updatePresetLabels() {
        const auto code = currency_->currentData().toString();
        for (QAbstractButton* abstractButton : amountGroup_->buttons()) {
            const int value = amountGroup_->id(abstractButton);
            if (value > 0) abstractButton->setText(QStringLiteral("%1 %2").arg(value).arg(code));
        }
    }

    void updateContinueText() {
        const int decimals = amount_->decimals();
        QString amountText = QString::number(amount_->value(), 'f', decimals);
        if (decimals > 0) {
            while (amountText.contains(QLatin1Char('.')) && amountText.endsWith(QLatin1Char('0'))) amountText.chop(1);
            if (amountText.endsWith(QLatin1Char('.'))) amountText.chop(1);
        }
        const auto code = currency_->currentData().toString();
        findChild<QPushButton*>(QStringLiteral("supportContinue"))->setText(tr("Continue to PayPal · %1 %2").arg(amountText, code));
    }

    void openPaymentPage() {
        QString amountText = QString::number(amount_->value(), 'f', amount_->decimals());
        if (amount_->decimals() > 0) {
            while (amountText.contains(QLatin1Char('.')) && amountText.endsWith(QLatin1Char('0'))) amountText.chop(1);
            if (amountText.endsWith(QLatin1Char('.'))) amountText.chop(1);
        }
        const auto url = buildPaymentUrl(payPalMeBase_, amountText, currency_->currentData().toString());
        if (url.isEmpty() || !url.isValid() || !QDesktopServices::openUrl(url)) {
            QMessageBox::warning(this, tr("Could not open PayPal"), tr("The PayPal.Me link could not be opened in your standard browser."));
        }
    }

    QString payPalMeBase_;
    QString informationUrl_;
    QButtonGroup* amountGroup_ = nullptr;
    QComboBox* currency_ = nullptr;
    QDoubleSpinBox* amount_ = nullptr;
    QPushButton* customAmountButton_ = nullptr;
    bool updatingAmount_ = false;
};

} // namespace zelyrachess::ui
