#include "ui/tablebase/endgame_dialog.h"
#include "ui/widgets/dialog_window.h"

#include "core/notation/san.h"

#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <tuple>

namespace zelyrachess::ui {
namespace {
QString outcome(tablebase::Wdl wdl) {
    switch (wdl) {
    case tablebase::Wdl::Loss: return QObject::tr("Loss");
    case tablebase::Wdl::BlessedLoss: return QObject::tr("Blessed loss");
    case tablebase::Wdl::Draw: return QObject::tr("Draw");
    case tablebase::Wdl::CursedWin: return QObject::tr("Cursed win");
    case tablebase::Wdl::Win: return QObject::tr("Win");
    }
    return {};
}

QString problem(tablebase::ProbeStatus status) {
    using tablebase::ProbeStatus;
    switch (status) {
    case ProbeStatus::NotConfigured:
        return QObject::tr("No usable Syzygy tablebase files were found in the selected directories.");
    case ProbeStatus::TooManyPieces: return QObject::tr("This tablebase set does not cover the current position.");
    case ProbeStatus::CastlingRights: return QObject::tr("Syzygy cannot be used while castling rights remain.");
    case ProbeStatus::UnsupportedVariant: return QObject::tr("Syzygy probing is currently available for standard chess only.");
    case ProbeStatus::InvalidPosition: return QObject::tr("The current position is not valid for Syzygy probing.");
    case ProbeStatus::ProbeFailed: return QObject::tr("The Syzygy position could not be probed.");
    default: return QObject::tr("No Syzygy result for this position");
    }
}
} // namespace

EndgameDialog::EndgameDialog(QWidget* parent) : QDialog(parent) {
    enableDialogMaximizing(*this);
    setObjectName("endgameExplorer");
    setWindowTitle(tr("Endgame explorer"));
    resize(680, 480);
    auto* layout = new QVBoxLayout(this);
    summary_ = new QLabel(this);
    summary_->setObjectName("endgameSummary");
    rules_ = new QLabel(this);
    rules_->setObjectName("endgameRules");
    for (auto* label : {summary_, rules_}) {
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        layout->addWidget(label);
    }
    moves_ = new QTableWidget(0, 5, this);
    moves_->setObjectName("endgameContinuations");
    moves_->setHorizontalHeaderLabels({tr("Move"), tr("Result for White"), tr("DTZ"), tr("Resets clock"), tr("Recommendation")});
    moves_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    moves_->verticalHeader()->hide();
    moves_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    moves_->setAlternatingRowColors(true);
    moves_->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(moves_, 1);
    auto* guide = new QLabel(tr("DTZ counts half-moves to a pawn move, capture or mate. A cursed win or blessed loss can become a draw under the 50-move rule."), this);
    guide->setWordWrap(true);
    layout->addWidget(guide);
    auto* close = new QPushButton(tr("Close"), this);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    layout->addWidget(close, 0, Qt::AlignRight);
}

void EndgameDialog::showPosition(const chess::Position& position, const game::Status& state,
                                 const tablebase::Probe* probe) {
    moves_->setRowCount(0);
    using game::Outcome;
    using tablebase::ProbeStatus;
    QStringList rules{tr("%1 half-moves since the last pawn move or capture.").arg(position.halfmoveClock())};
    if (state.outcome == Outcome::Ongoing && state.claimFiftyMove)
        rules << tr("The player to move can claim a draw by the 50-move rule.");
    if (state.outcome == Outcome::Ongoing && state.claimThreefold)
        rules << tr("The player to move can claim a draw by threefold repetition.");
    if (probe && probe->status == ProbeStatus::WdlOnly)
        rules << tr("Only WDL files are available for this position. These results do not account for the current half-move clock.");
    rules_->setText(rules.join(u' '));

    switch (state.outcome) {
    case Outcome::Ongoing: break;
    case Outcome::Checkmate: summary_->setText(QObject::tr("Checkmate")); return;
    case Outcome::Stalemate: summary_->setText(QObject::tr("Stalemate")); return;
    case Outcome::SeventyFiveMove: summary_->setText(QObject::tr("Draw by the automatic 75-move rule.")); return;
    case Outcome::FivefoldRepetition: summary_->setText(tr("Draw by fivefold repetition.")); return;
    case Outcome::WhiteResigned: summary_->setText(QObject::tr("White resigned")); return;
    case Outcome::BlackResigned: summary_->setText(QObject::tr("Black resigned")); return;
    default: summary_->setText(QObject::tr("Draw")); return;
    }
    if (!probe) { summary_->setText(QObject::tr("Checking local Syzygy tablebases…")); return; }
    if (!probe->whiteWdl) { summary_->setText(problem(probe->status)); return; }
    QStringList results{QObject::tr("Syzygy · White: %1").arg(outcome(*probe->whiteWdl))};
    if (probe->distanceToZero) results << tr("DTZ %1").arg(*probe->distanceToZero);
    if (probe->largestSupported) results << tr("Files for up to %1 pieces").arg(probe->largestSupported);
    summary_->setText(results.join(QStringLiteral(" · ")));

    auto moves = probe->continuations;
    std::ranges::stable_sort(moves, {}, [&](const auto& entry) {
        const auto ordering = static_cast<int>(entry.whiteWdl) * (position.sideToMove() == 'w' ? -1 : 1);
        return std::pair{entry.move != probe->bestMove, ordering};
    });
    moves_->setRowCount(static_cast<int>(moves.size()));
    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        const auto& entry = moves[i];
        const QStringList values{QString::fromStdString(notation::formatSan(position, entry.move).value_or("?")),
            outcome(entry.whiteWdl), entry.distanceToZero ? QString::number(*entry.distanceToZero) : QStringLiteral("—"),
            entry.zeroing ? tr("Yes") : QStringLiteral("—"), entry.move == probe->bestMove ? tr("Best move") : QString()};
        for (int col = 0; col < values.size(); ++col) moves_->setItem(i, col, new QTableWidgetItem(values[col]));
    }
}

} // namespace zelyrachess::ui
