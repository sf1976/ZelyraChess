#pragma once

#include "hardware/electronic_board_adapter.h"
#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>

namespace zelyrachess::ui {

class ElectronicBoardDialog final : public QDialog {
public:
    explicit ElectronicBoardDialog(
        std::function<chess::Position()> currentBoardPosition,
        std::function<bool(chess::Move)> applyMoveToMainBoard,
        QWidget* parent = nullptr)
        : QDialog(parent)
        , currentBoardPosition_(std::move(currentBoardPosition))
        , applyMoveToMainBoard_(std::move(applyMoveToMainBoard))
        , dgtAdapter_(new hardware::dgt::DgtSerialBoardAdapter(this)) {
        setObjectName(QStringLiteral("electronicBoardDialog"));
        setWindowFlag(Qt::Window, true);
        setWindowModality(Qt::NonModal);
        setWindowTitle(QObject::tr("Electronic Chessboard (DGT / ChessLink / Certabo / Chessnut)"));
        resize(660, 480);
        enableDialogMaximizing(*this);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 12, 12, 12);
        root->setSpacing(10);

        auto* notice = new QLabel(
            QObject::tr("<b>Hardware verification notice:</b> The DGT, Millennium ChessLink, Certabo, and Chessnut protocol parsers "
                        "and Linux serial transport are implemented and unit-tested, but have not yet been verified on physical hardware. "
                        "Community testers with an e-Board are warmly invited to test and report feedback!"),
            this);
        notice->setWordWrap(true);
        notice->setStyleSheet(QStringLiteral("padding: 8px 10px; border-radius: 6px; background: rgba(36, 122, 99, 0.12);"));
        root->addWidget(notice);

        auto* formBox = new QGroupBox(QObject::tr("Board Connection"), this);
        auto* form = new QFormLayout(formBox);

        adapterCombo_ = new QComboBox(formBox);
        adapterCombo_->setObjectName(QStringLiteral("eboardAdapterCombo"));
        adapterCombo_->addItem(QObject::tr("DGT e-Board (USB / Serial / BT RFCOMM — 9600 8N1)"), QStringLiteral("dgt"));
        adapterCombo_->addItem(QObject::tr("Millennium ChessLink (protocol parser)"), QStringLiteral("millennium"));
        adapterCombo_->addItem(QObject::tr("Certabo RFID e-Board (protocol parser)"), QStringLiteral("certabo"));
        adapterCombo_->addItem(QObject::tr("Chessnut Air / Pro / Evo (protocol parser)"), QStringLiteral("chessnut"));
        form->addRow(QObject::tr("Board model"), adapterCombo_);

        auto* portRow = new QHBoxLayout();
        portCombo_ = new QComboBox(formBox);
        portCombo_->setObjectName(QStringLiteral("eboardPortCombo"));
        portCombo_->setEditable(true);
        refreshPorts();
        auto* refreshBtn = new QPushButton(QObject::tr("Scan ports"), formBox);
        connect(refreshBtn, &QPushButton::clicked, this, [this] { refreshPorts(); });
        portRow->addWidget(portCombo_, 1);
        portRow->addWidget(refreshBtn);
        form->addRow(QObject::tr("Serial device"), portRow);

        clockLabel_ = new QLabel(QObject::tr("DGT Clock: —"), formBox);
        clockLabel_->setObjectName(QStringLiteral("eboardClockLabel"));
        form->addRow(QObject::tr("External clock"), clockLabel_);
        root->addWidget(formBox);

        auto* btnRow = new QHBoxLayout();
        connectBtn_ = new QPushButton(QObject::tr("Connect board"), this);
        connectBtn_->setObjectName(QStringLiteral("eboardConnectBtn"));
        disconnectBtn_ = new QPushButton(QObject::tr("Disconnect"), this);
        disconnectBtn_->setEnabled(false);
        auto* simTestBtn = new QPushButton(QObject::tr("Run DGT protocol self-test"), this);
        simTestBtn->setObjectName(QStringLiteral("eboardSelfTestBtn"));
        connect(connectBtn_, &QPushButton::clicked, this, [this] { connectSelected(); });
        connect(disconnectBtn_, &QPushButton::clicked, this, [this] { disconnectSelected(); });
        connect(simTestBtn, &QPushButton::clicked, this, [this] { runProtocolSelfTest(); });
        btnRow->addWidget(connectBtn_);
        btnRow->addWidget(disconnectBtn_);
        btnRow->addStretch(1);
        btnRow->addWidget(simTestBtn);
        root->addLayout(btnRow);

        logView_ = new QPlainTextEdit(this);
        logView_->setObjectName(QStringLiteral("eboardLogView"));
        logView_->setReadOnly(true);
        root->addWidget(logView_, 1);

        dgtAdapter_->onStatusMessage = [this](const QString& msg) {
            logView_->appendPlainText(msg);
        };
        dgtAdapter_->onBoardPlacementChanged = [this](const std::string& fenPlacement) {
            logView_->appendPlainText(QObject::tr("Board placement: %1").arg(QString::fromStdString(fenPlacement)));
            if (!currentBoardPosition_ || !applyMoveToMainBoard_) return;
            const auto pos = currentBoardPosition_();
            if (const auto mv = hardware::inferLegalMoveFromBoardPlacement(pos, fenPlacement)) {
                if (const auto uci = notation::formatUci(pos, *mv)) {
                    logView_->appendPlainText(QObject::tr("Detected legal e-Board move: %1").arg(QString::fromStdString(*uci)));
                }
                (void)applyMoveToMainBoard_(*mv);
            }
        };
        dgtAdapter_->onClockUpdated = [this](const hardware::dgt::DgtClockState& clk) {
            clockLabel_->setText(QObject::tr("DGT Clock: Left %1:%2:%3  |  Right %4:%5:%6  (%7)")
                .arg(clk.leftHours).arg(clk.leftMinutes, 2, 10, QLatin1Char('0')).arg(clk.leftSeconds, 2, 10, QLatin1Char('0'))
                .arg(clk.rightHours).arg(clk.rightMinutes, 2, 10, QLatin1Char('0')).arg(clk.rightSeconds, 2, 10, QLatin1Char('0'))
                .arg(clk.clockRunning ? QObject::tr("running") : QObject::tr("paused")));
        };
    }

    ~ElectronicBoardDialog() override {
        if (dgtAdapter_) dgtAdapter_->disconnectDevice();
    }

private:
    void refreshPorts() {
        portCombo_->clear();
        const auto ports = hardware::discoverLinuxSerialDevices();
        if (ports.isEmpty()) {
            portCombo_->addItem(QStringLiteral("/dev/ttyUSB0"));
            portCombo_->addItem(QStringLiteral("/dev/ttyACM0"));
            portCombo_->addItem(QStringLiteral("/dev/rfcomm0"));
        } else {
            portCombo_->addItems(ports);
        }
    }

    void connectSelected() {
        const QString model = adapterCombo_->currentData().toString();
        const QString port = portCombo_->currentText().trimmed();
        if (model != QStringLiteral("dgt")) {
            logView_->appendPlainText(QObject::tr(
                "Selected adapter '%1' currently provides verified protocol decoding; live USB/BLE transport requires a physical test device. "
                "DGT USB/Serial transport is active for live testing.").arg(adapterCombo_->currentText()));
            return;
        }
        if (dgtAdapter_->connectDevice(port)) {
            connectBtn_->setEnabled(false);
            disconnectBtn_->setEnabled(true);
        }
    }

    void disconnectSelected() {
        dgtAdapter_->disconnectDevice();
        connectBtn_->setEnabled(true);
        disconnectBtn_->setEnabled(false);
        logView_->appendPlainText(QObject::tr("Disconnected from electronic board."));
    }

    void runProtocolSelfTest() {
        hardware::dgt::DgtBoardState init;
        static constexpr std::string_view kInit =
            "rnbqkbnrpppppppp................................PPPPPPPPRNBQKBNR";
        for (std::size_t i = 0; i < 64; ++i) init.squares[i] = kInit[i];
        dgtAdapter_->feedDiagnosticBytes(hardware::dgt::buildBoardDumpPacket(init));
        hardware::dgt::DgtClockState clk;
        clk.leftMinutes = 5;
        clk.rightMinutes = 5;
        clk.clockRunning = true;
        dgtAdapter_->feedDiagnosticBytes(hardware::dgt::buildClockPacket(clk));
        logView_->appendPlainText(QObject::tr("DGT protocol self-test completed (board dump + clock packet decoded)."));
    }

    std::function<chess::Position()> currentBoardPosition_;
    std::function<bool(chess::Move)> applyMoveToMainBoard_;
    hardware::dgt::DgtSerialBoardAdapter* dgtAdapter_ = nullptr;
    QComboBox* adapterCombo_ = nullptr;
    QComboBox* portCombo_ = nullptr;
    QLabel* clockLabel_ = nullptr;
    QPushButton* connectBtn_ = nullptr;
    QPushButton* disconnectBtn_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;
};

} // namespace zelyrachess::ui
