#pragma once

#include "engine/uci/analysis_queue.h"
#include "ui/widgets/dialog_window.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>
#include <vector>

namespace zelyrachess::ui {

class AnalysisJobDialog final : public QDialog {
public:
    AnalysisJobDialog(std::size_t maxPly, std::size_t currentPly,
                      const std::vector<std::pair<quint64, QString>>& engines,
                      int defaultDepth, int defaultMultiPv, QWidget* parent = nullptr)
        : QDialog(parent) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("analysisJobDialog"));
        setWindowTitle(QObject::tr("Configure analysis job"));
        setWindowModality(Qt::WindowModal);
        setMinimumWidth(440);

        auto* root = new QVBoxLayout(this);
        auto* intro = new QLabel(QObject::tr(
            "Configure a resumable analysis job for the whole game or a selected move range. "
            "Findings are stored separately from the original PGN and user comments."), this);
        intro->setWordWrap(true);
        root->addWidget(intro);

        auto* form = new QFormLayout();
        engineBox_ = new QComboBox(this);
        engineBox_->setObjectName(QStringLiteral("analysisJobEngineChoice"));
        if (engines.size() > 1) {
            engineBox_->addItem(QObject::tr("All active engines (%1)").arg(engines.size()), QVariant::fromValue<qulonglong>(0));
        }
        for (const auto& [id, name] : engines) {
            engineBox_->addItem(name, QVariant::fromValue<qulonglong>(id));
        }
        form->addRow(QObject::tr("Engine:"), engineBox_);

        sideBox_ = new QComboBox(this);
        sideBox_->setObjectName(QStringLiteral("analysisJobSideChoice"));
        sideBox_->addItem(QObject::tr("Both sides"), static_cast<int>(engine::AnalysisJobConfig::SideFilter::Both));
        sideBox_->addItem(QObject::tr("White moves only"), static_cast<int>(engine::AnalysisJobConfig::SideFilter::White));
        sideBox_->addItem(QObject::tr("Black moves only"), static_cast<int>(engine::AnalysisJobConfig::SideFilter::Black));
        form->addRow(QObject::tr("Side:"), sideBox_);

        const int maxPlyInt = static_cast<int>(std::min<std::size_t>(maxPly, 20000));
        startPly_ = new QSpinBox(this);
        startPly_->setObjectName(QStringLiteral("analysisJobStartPly"));
        startPly_->setRange(0, maxPlyInt);
        startPly_->setValue(0);
        form->addRow(QObject::tr("Start ply:"), startPly_);

        endPly_ = new QSpinBox(this);
        endPly_->setObjectName(QStringLiteral("analysisJobEndPly"));
        endPly_->setRange(0, maxPlyInt);
        endPly_->setValue(maxPlyInt);
        form->addRow(QObject::tr("End ply:"), endPly_);

        budgetMode_ = new QComboBox(this);
        budgetMode_->setObjectName(QStringLiteral("analysisJobBudgetMode"));
        budgetMode_->addItem(QObject::tr("Depth (plies)"), static_cast<int>(engine::AnalysisJobConfig::BudgetMode::Depth));
        budgetMode_->addItem(QObject::tr("Time per position (ms)"), static_cast<int>(engine::AnalysisJobConfig::BudgetMode::TimeMs));
        form->addRow(QObject::tr("Budget mode:"), budgetMode_);

        depthSpin_ = new QSpinBox(this);
        depthSpin_->setObjectName(QStringLiteral("analysisJobDepth"));
        depthSpin_->setRange(1, 100);
        depthSpin_->setValue(std::clamp(defaultDepth, 1, 100));
        form->addRow(QObject::tr("Depth:"), depthSpin_);

        timeSpin_ = new QSpinBox(this);
        timeSpin_->setObjectName(QStringLiteral("analysisJobTimeMs"));
        timeSpin_->setRange(100, 300000);
        timeSpin_->setSingleStep(250);
        timeSpin_->setSuffix(QStringLiteral(" ms"));
        timeSpin_->setValue(1500);
        timeSpin_->setEnabled(false);
        form->addRow(QObject::tr("Time limit:"), timeSpin_);

        multiPvSpin_ = new QSpinBox(this);
        multiPvSpin_->setObjectName(QStringLiteral("analysisJobMultiPv"));
        multiPvSpin_->setRange(1, 8);
        multiPvSpin_->setValue(std::clamp(defaultMultiPv, 1, 8));
        form->addRow(QObject::tr("MultiPV:"), multiPvSpin_);

        QObject::connect(budgetMode_, &QComboBox::currentIndexChanged, this, [this] {
            const bool timed = budgetMode_->currentData().toInt()
                == static_cast<int>(engine::AnalysisJobConfig::BudgetMode::TimeMs);
            depthSpin_->setEnabled(!timed);
            timeSpin_->setEnabled(timed);
        });
        QObject::connect(startPly_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int val) {
            if (endPly_->value() < val) endPly_->setValue(val);
        });
        QObject::connect(endPly_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int val) {
            if (startPly_->value() > val) startPly_->setValue(val);
        });
        if (currentPly > 0 && currentPly < maxPly) {
            startPly_->setToolTip(QObject::tr("Current position is at ply %1.").arg(static_cast<qulonglong>(currentPly)));
        }

        root->addLayout(form);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        QObject::connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(buttons);
    }

    [[nodiscard]] quint64 selectedEngineId() const {
        return engineBox_->currentData().toULongLong();
    }

    [[nodiscard]] engine::AnalysisJobConfig jobConfig() const {
        engine::AnalysisJobConfig cfg;
        cfg.side = static_cast<engine::AnalysisJobConfig::SideFilter>(sideBox_->currentData().toInt());
        cfg.budgetMode = static_cast<engine::AnalysisJobConfig::BudgetMode>(budgetMode_->currentData().toInt());
        cfg.depth = depthSpin_->value();
        cfg.moveTimeMs = timeSpin_->value();
        cfg.multiPv = multiPvSpin_->value();
        cfg.startPly = static_cast<std::size_t>(startPly_->value());
        cfg.endPly = static_cast<std::size_t>(endPly_->value());
        cfg.engineName = engineBox_->currentText();
        return cfg;
    }

private:
    QComboBox* engineBox_ = nullptr;
    QComboBox* sideBox_ = nullptr;
    QSpinBox* startPly_ = nullptr;
    QSpinBox* endPly_ = nullptr;
    QComboBox* budgetMode_ = nullptr;
    QSpinBox* depthSpin_ = nullptr;
    QSpinBox* timeSpin_ = nullptr;
    QSpinBox* multiPvSpin_ = nullptr;
};

} // namespace zelyrachess::ui
