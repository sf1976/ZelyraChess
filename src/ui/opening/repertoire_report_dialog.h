#pragma once

#include "opening/opening_statistics.h"
#include "ui/widgets/dialog_window.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <vector>

namespace zelyrachess::ui {

class OpeningResearchDialog final : public QDialog {
public:
    OpeningResearchDialog(const QString& currentFen,
                          opening::OpeningBookLearner& bookLearner,
                          const std::vector<opening::LocalGameSummary>& localGames,
                          QWidget* parent = nullptr)
        : QDialog(parent), currentFen_(currentFen), bookLearner_(bookLearner), games_(localGames) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("openingResearchDialog"));
        setWindowTitle(QObject::tr("Opening tree, repertoire & local opponent reports"));
        resize(820, 520);

        auto* root = new QVBoxLayout(this);
        auto* tabs = new QTabWidget(this);

        // Tab 1: Opening tree statistics (1.4.10)
        auto* treeTab = new QWidget(tabs);
        auto* treeLayout = new QVBoxLayout(treeTab);
        auto* treeNotice = new QLabel(QObject::tr(
            "Database opening statistics are strictly separated from engine evaluations. "
            "Sample size and source are shown for every report."), treeTab);
        treeNotice->setWordWrap(true);
        treeLayout->addWidget(treeNotice);

        auto* filterForm = new QFormLayout();
        sourceFilter_ = new QLineEdit(treeTab);
        sourceFilter_->setPlaceholderText(QObject::tr("Optional database / source name"));
        dateFrom_ = new QLineEdit(treeTab);
        dateFrom_->setPlaceholderText(QStringLiteral("YYYY-MM-DD"));
        minElo_ = new QSpinBox(treeTab);
        minElo_->setRange(0, 3500);
        tcFilter_ = new QLineEdit(treeTab);
        tcFilter_->setPlaceholderText(QObject::tr("e.g. 600+0 or 180+2"));
        filterForm->addRow(QObject::tr("Source:"), sourceFilter_);
        filterForm->addRow(QObject::tr("From date:"), dateFrom_);
        filterForm->addRow(QObject::tr("Minimum Elo:"), minElo_);
        filterForm->addRow(QObject::tr("Time control:"), tcFilter_);
        treeLayout->addLayout(filterForm);

        auto* runTreeBtn = new QPushButton(QObject::tr("Update opening tree"), treeTab);
        treeLayout->addWidget(runTreeBtn);
        treeSummary_ = new QLabel(treeTab);
        treeLayout->addWidget(treeSummary_);
        treeTable_ = new QTableWidget(treeTab);
        treeTable_->setColumnCount(6);
        treeTable_->setHorizontalHeaderLabels({
            QObject::tr("Move"), QObject::tr("Games"), QObject::tr("White wins"),
            QObject::tr("Draws"), QObject::tr("Black wins"), QObject::tr("Avg Elo")
        });
        treeTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        treeTable_->horizontalHeader()->setStretchLastSection(true);
        treeTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        treeLayout->addWidget(treeTable_, 1);
        QObject::connect(runTreeBtn, &QPushButton::clicked, this, [this] { refreshOpeningTree(); });
        tabs->addTab(treeTab, QObject::tr("Opening tree"));

        // Tab 2: Repertoire from own games & explicit opponent report (1.4.6, 1.4.7)
        auto* repTab = new QWidget(tabs);
        auto* repLayout = new QVBoxLayout(repTab);
        auto* repForm = new QFormLayout();
        playerEdit_ = new QLineEdit(repTab);
        playerEdit_->setPlaceholderText(QObject::tr("Player or opponent name (local games only)"));
        sideBox_ = new QComboBox(repTab);
        sideBox_->addItem(QObject::tr("White"), QStringLiteral("w"));
        sideBox_->addItem(QObject::tr("Black"), QStringLiteral("b"));
        bookDepthSpin_ = new QSpinBox(repTab);
        bookDepthSpin_->setRange(1, 60);
        bookDepthSpin_->setValue(static_cast<int>(bookLearner_.maxBookPly()));
        repForm->addRow(QObject::tr("Player / opponent:"), playerEdit_);
        repForm->addRow(QObject::tr("Side:"), sideBox_);
        repForm->addRow(QObject::tr("Book depth (plies):"), bookDepthSpin_);
        repLayout->addLayout(repForm);

        auto* buildRepBtn = new QPushButton(QObject::tr("Build report from selected local games"), repTab);
        repLayout->addWidget(buildRepBtn);
        repSummary_ = new QLabel(repTab);
        repSummary_->setWordWrap(true);
        repLayout->addWidget(repSummary_);
        repTable_ = new QTableWidget(repTab);
        repTable_->setColumnCount(6);
        repTable_->setHorizontalHeaderLabels({
            QObject::tr("Ply"), QObject::tr("Move"), QObject::tr("Frequency"),
            QObject::tr("W/D/L"), QObject::tr("Source"), QObject::tr("Observed book score")
        });
        repTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        repTable_->horizontalHeader()->setStretchLastSection(true);
        repTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        repLayout->addWidget(repTable_, 1);
        QObject::connect(buildRepBtn, &QPushButton::clicked, this, [this] {
            bookLearner_.setMaxBookPly(static_cast<std::size_t>(bookDepthSpin_->value()));
            refreshRepertoire();
        });
        tabs->addTab(repTab, QObject::tr("Repertoire & opponent report"));

        root->addWidget(tabs, 1);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);

        refreshOpeningTree();
        refreshRepertoire();
    }

private:
    void refreshOpeningTree() {
        opening::OpeningTreeFilter filter;
        filter.sourceFilter = sourceFilter_->text();
        filter.dateFrom = dateFrom_->text();
        filter.minElo = minElo_->value();
        filter.timeControlFilter = tcFilter_->text();
        const auto report = opening::buildOpeningTreeStats(games_, currentFen_, filter);
        treeSummary_->setText(QObject::tr("Sample size: %1 move(s) across %2 matched game(s) · Source: %3")
            .arg(static_cast<qulonglong>(report.totalSampleSize))
            .arg(static_cast<qulonglong>(report.matchedGames))
            .arg(report.sourceAttribution));
        treeTable_->setRowCount(0);
        for (const auto& mv : report.moves) {
            const int row = treeTable_->rowCount();
            treeTable_->insertRow(row);
            treeTable_->setItem(row, 0, new QTableWidgetItem(mv.moveSan));
            treeTable_->setItem(row, 1, new QTableWidgetItem(QString::number(static_cast<qulonglong>(mv.games))));
            treeTable_->setItem(row, 2, new QTableWidgetItem(QString::number(static_cast<qulonglong>(mv.whiteWins))));
            treeTable_->setItem(row, 3, new QTableWidgetItem(QString::number(static_cast<qulonglong>(mv.draws))));
            treeTable_->setItem(row, 4, new QTableWidgetItem(QString::number(static_cast<qulonglong>(mv.blackWins))));
            treeTable_->setItem(row, 5, new QTableWidgetItem(mv.averageElo > 0.0 ? QString::number(mv.averageElo, 'f', 0) : QStringLiteral("—")));
        }
    }

    void refreshRepertoire() {
        const char side = sideBox_->currentData().toString() == QStringLiteral("b") ? 'b' : 'w';
        const auto report = opening::buildRepertoireFromOwnGames(
            games_, playerEdit_->text().trimmed(), side, static_cast<std::size_t>(bookDepthSpin_->value()));
        repSummary_->setText(QObject::tr("Sample size: %1 explicitly selected local game(s) · Source: %2 · Book depth: %3 plies")
            .arg(static_cast<qulonglong>(report.sampleSize))
            .arg(report.sourceAttribution)
            .arg(bookDepthSpin_->value()));
        repTable_->setRowCount(0);
        for (const auto& e : report.entries) {
            const int row = repTable_->rowCount();
            repTable_->insertRow(row);
            repTable_->setItem(row, 0, new QTableWidgetItem(QString::number(static_cast<qulonglong>(e.ply))));
            repTable_->setItem(row, 1, new QTableWidgetItem(e.moveSan));
            repTable_->setItem(row, 2, new QTableWidgetItem(QString::number(static_cast<qulonglong>(e.frequency))));
            repTable_->setItem(row, 3, new QTableWidgetItem(QStringLiteral("%1 / %2 / %3")
                .arg(static_cast<qulonglong>(e.wins))
                .arg(static_cast<qulonglong>(e.draws))
                .arg(static_cast<qulonglong>(e.losses))));
            repTable_->setItem(row, 4, new QTableWidgetItem(e.sourceLabel));
            const auto learned = bookLearner_.lookup(currentFen_, e.moveUci);
            repTable_->setItem(row, 5, new QTableWidgetItem(learned
                ? QStringLiteral("%1% (%2)").arg(learned->observedScore() * 100.0, 0, 'f', 1).arg(static_cast<qulonglong>(learned->total()))
                : QStringLiteral("—")));
        }
    }

    QString currentFen_;
    opening::OpeningBookLearner& bookLearner_;
    std::vector<opening::LocalGameSummary> games_;
    QLineEdit* sourceFilter_ = nullptr;
    QLineEdit* dateFrom_ = nullptr;
    QSpinBox* minElo_ = nullptr;
    QLineEdit* tcFilter_ = nullptr;
    QLabel* treeSummary_ = nullptr;
    QTableWidget* treeTable_ = nullptr;
    QLineEdit* playerEdit_ = nullptr;
    QComboBox* sideBox_ = nullptr;
    QSpinBox* bookDepthSpin_ = nullptr;
    QLabel* repSummary_ = nullptr;
    QTableWidget* repTable_ = nullptr;
};

} // namespace zelyrachess::ui
