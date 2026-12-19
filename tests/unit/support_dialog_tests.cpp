#include "ui/donations/support_dialog.h"

#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QtTest>

using zelyrachess::ui::SupportDialog;

class SupportDialogTests final : public QObject {
    Q_OBJECT
private slots:
    void acceptsOnlyConfiguredPayPalMeProfiles() {
        QVERIFY(SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("https://paypal.me/siedelmann")));
        QVERIFY(SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("HTTPS://PayPal.Me/Some.User-1")));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QString{}));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("http://paypal.me/siedelmann")));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("https://example.com/siedelmann")));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("https://paypal.me/user/extra")));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("https://paypal.me/user?amount=5")));
        QVERIFY(!SupportDialog::isConfiguredPayPalMeUrl(QStringLiteral("https://user@paypal.me/siedelmann")));
    }

    void buildsExplicitAmountAndCurrencyUrl() {
        const auto url = SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann"),
                                                        QStringLiteral("25.50"), QStringLiteral("EUR"));
        QCOMPARE(url.toString(), QStringLiteral("https://paypal.me/siedelmann/25.50EUR"));
        QCOMPARE(SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann/"),
            QStringLiteral("5"), QStringLiteral("USD")).toString(), QStringLiteral("https://paypal.me/siedelmann/5USD"));
        QVERIFY(SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann"),
            QStringLiteral("0"), QStringLiteral("EUR")).isEmpty());
        QVERIFY(SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann"),
            QStringLiteral("5.50"), QStringLiteral("JPY")).isEmpty());
        QVERIFY(SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann"),
            QStringLiteral("5"), QStringLiteral("EURO")).isEmpty());
        QVERIFY(SupportDialog::buildPaymentUrl(QStringLiteral("https://paypal.me/siedelmann"),
            QStringLiteral("10000000"), QStringLiteral("EUR")).isEmpty());
    }

    void providesPresetCustomAndInternationalCurrencies() {
        SupportDialog dialog(nullptr, QStringLiteral("https://paypal.me/siedelmann"));
        auto* currency = dialog.findChild<QComboBox*>(QStringLiteral("supportCurrency"));
        auto* amount = dialog.findChild<QDoubleSpinBox*>(QStringLiteral("supportAmount"));
        auto* continueButton = dialog.findChild<QPushButton*>(QStringLiteral("supportContinue"));
        QVERIFY(currency);
        QVERIFY(amount);
        QVERIFY(continueButton);
        QCOMPARE(currency->count(), 21);
        QCOMPARE(currency->currentData().toString(), QStringLiteral("EUR"));
        QCOMPARE(amount->value(), 10.0);
        QCOMPARE(dialog.findChild<QPushButton*>(QStringLiteral("supportPreset5"))->text(), QStringLiteral("5 EUR"));
        QCOMPARE(dialog.findChild<QPushButton*>(QStringLiteral("supportPreset100"))->text(), QStringLiteral("100 EUR"));
        QVERIFY(continueButton->text().contains(QStringLiteral("10 EUR")));

        currency->setCurrentIndex(currency->findData(QStringLiteral("JPY")));
        QCOMPARE(amount->decimals(), 0);
        amount->setValue(25);
        QVERIFY(continueButton->text().contains(QStringLiteral("25 JPY")));
        currency->setCurrentIndex(currency->findData(QStringLiteral("EUR")));
        QCOMPARE(amount->decimals(), 2);
    }
};

QTEST_MAIN(SupportDialogTests)
#include "support_dialog_tests.moc"
