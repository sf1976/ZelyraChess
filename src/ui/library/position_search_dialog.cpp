#include "ui/library/position_search_dialog.h"

#include "core/notation/epd.h"
#include "ui/widgets/dialog_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>

namespace zelyrachess::ui {
using database::PgnPatternKind;

PositionSearchDialog::PositionSearchDialog(const QString& path, const chess::Position& current, QWidget* parent)
    : QDialog(parent), path_(path) {
    enableDialogMaximizing(*this);
    setObjectName(QStringLiteral("positionSearchDialog"));
    setWindowTitle(tr("Search positions and move sequences"));
    resize(960, 530);
    auto* layout = new QVBoxLayout(this);
    auto* source = new QLabel(path_, this);
    source->setTextFormat(Qt::PlainText);
    source->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(source);
    auto* form = new QFormLayout;
    mode_ = new QComboBox(this);
    mode_->addItem(tr("Exact position"), static_cast<int>(PgnPatternKind::Position));
    mode_->addItem(tr("Position (ignore turn & castling)"), static_cast<int>(PgnPatternKind::PlacementOnly));
    mode_->addItem(tr("Pawn structure (FEN)"), static_cast<int>(PgnPatternKind::PawnStructure));
    mode_->addItem(tr("Same material as FEN"), static_cast<int>(PgnPatternKind::Material));
    mode_->addItem(tr("Consecutive UCI moves"), static_cast<int>(PgnPatternKind::Moves));
    mode_->addItem(tr("Color-independent UCI moves"), static_cast<int>(PgnPatternKind::ColorIndependentMoves));
    mode_->addItem(tr("Endgame type"), static_cast<int>(PgnPatternKind::EndgameType));
    mode_->addItem(tr("Similar position (heuristic)"), static_cast<int>(PgnPatternKind::SimilarPosition));
    mode_->addItem(tr("Tactical / strategic motif"), static_cast<int>(PgnPatternKind::TacticalMotif));
    form->addRow(tr("Search mode"), mode_);
    endgameType_ = new QComboBox(this);
    endgameType_->setObjectName(QStringLiteral("endgameTypeCombo"));
    endgameType_->addItem(tr("Pawn endgame (K+P vs K+P)"), static_cast<int>(database::EndgameType::PawnEndgame));
    endgameType_->addItem(tr("Rook endgame (K+R+P)"), static_cast<int>(database::EndgameType::RookEndgame));
    endgameType_->addItem(tr("Queen endgame (K+Q+P)"), static_cast<int>(database::EndgameType::QueenEndgame));
    endgameType_->addItem(tr("Knight endgame (K+N+P)"), static_cast<int>(database::EndgameType::KnightEndgame));
    endgameType_->addItem(tr("Same-colored bishops"), static_cast<int>(database::EndgameType::SameColoredBishops));
    endgameType_->addItem(tr("Opposite-colored bishops"), static_cast<int>(database::EndgameType::OppositeColoredBishops));
    endgameType_->addItem(tr("Bishop vs. Knight"), static_cast<int>(database::EndgameType::BishopVsKnight));
    endgameType_->addItem(tr("Minor piece endgame (B/N)"), static_cast<int>(database::EndgameType::MinorPieceEndgame));
    endgameType_->addItem(tr("Rook and minor piece"), static_cast<int>(database::EndgameType::RookAndMinor));
    endgameType_->addItem(tr("Queen vs. Rook"), static_cast<int>(database::EndgameType::QueenVsRook));
    form->addRow(tr("Endgame type"), endgameType_);
    motifType_ = new QComboBox(this);
    motifType_->setObjectName(QStringLiteral("motifTypeCombo"));
    motifType_->addItem(tr("Opposite-side castling"), static_cast<int>(database::MotifKind::OppositeSideCastling));
    motifType_->addItem(tr("Isolated Queen's Pawn (IQP)"), static_cast<int>(database::MotifKind::IsolatedQueenPawn));
    motifType_->addItem(tr("Advanced passed pawn"), static_cast<int>(database::MotifKind::AdvancedPassedPawn));
    motifType_->addItem(tr("Double check"), static_cast<int>(database::MotifKind::DoubleCheck));
    motifType_->addItem(tr("Piece fork (2+ key targets)"), static_cast<int>(database::MotifKind::PieceFork));
    motifType_->addItem(tr("Piece sacrifice (heuristic)"), static_cast<int>(database::MotifKind::PieceSacrifice));
    form->addRow(tr("Motif"), motifType_);
    minSimilarity_ = new QSpinBox(this);
    minSimilarity_->setObjectName(QStringLiteral("minSimilaritySpin"));
    minSimilarity_->setRange(10, 100);
    minSimilarity_->setValue(75);
    minSimilarity_->setSuffix(QStringLiteral(" %"));
    form->addRow(tr("Minimum similarity"), minSimilarity_);
    fen_ = new QLineEdit(QString::fromStdString(current.toFen()), this);
    fen_->setMaxLength(static_cast<int>(chess::kMaxFenBytes));
    form->addRow(tr("Position FEN"), fen_);
    chess960_ = new QCheckBox(tr("Chess960 FEN"), this);
    chess960_->setChecked(current.isChess960());
    form->addRow(chess960_);
    moves_ = new QLineEdit(this);
    moves_->setMaxLength(384);
    moves_->setPlaceholderText(QStringLiteral("e2e4 e7e5 g1f3"));
    form->addRow(tr("Move sequence"), moves_);
    side_ = new QComboBox(this);
    side_->addItems({tr("Either side"), tr("White"), tr("Black")});
    form->addRow(tr("Side to move at the match"), side_);
    variants_ = new QCheckBox(tr("Include variations"), this);
    form->addRow(variants_);
    layout->addLayout(form);

    table_ = new QTableWidget(0, 8, this);
    table_->setHorizontalHeaderLabels({tr("Game ID"), tr("White"), tr("Black"), tr("Half-move"),
        tr("Side to move"), tr("Line"), tr("Match / Reason"), tr("Position FEN")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(table_, 1);
    status_ = new QLabel(this);
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    layout->addWidget(status_);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    search_ = buttons->addButton(tr("Search"), QDialogButtonBox::ActionRole);
    stopButton_ = buttons->addButton(tr("Cancel search"), QDialogButtonBox::ActionRole);
    previous_ = buttons->addButton(tr("Previous page"), QDialogButtonBox::ActionRole);
    next_ = buttons->addButton(tr("Next page"), QDialogButtonBox::ActionRole);
    export_ = buttons->addButton(tr("Export selected positions as EPD…"), QDialogButtonBox::ActionRole);
    open_ = buttons->addButton(tr("Open position"), QDialogButtonBox::AcceptRole);
    layout->addWidget(buttons);

    connect(mode_, &QComboBox::currentIndexChanged, this, &PositionSearchDialog::updateActions);
    connect(table_, &QTableWidget::itemSelectionChanged, this, &PositionSearchDialog::updateActions);
    connect(search_, &QPushButton::clicked, this, &PositionSearchDialog::start);
    connect(stopButton_, &QPushButton::clicked, this, [this] {
        if (stop_) stop_->store(true, std::memory_order_relaxed);
        updateActions();
    });
    connect(previous_, &QPushButton::clicked, this, [this] { options_.offset -= options_.limit; runPage(); });
    connect(next_, &QPushButton::clicked, this, [this] { options_.offset += options_.limit; runPage(); });
    connect(open_, &QPushButton::clicked, this, [this] { if (selectedPosition()) accept(); });
    connect(export_, &QPushButton::clicked, this, &PositionSearchDialog::exportSelected);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&watcher_, &QFutureWatcherBase::finished, this, &PositionSearchDialog::showResults);
    updateActions();
}

PositionSearchDialog::~PositionSearchDialog() {
    if (stop_) stop_->store(true, std::memory_order_relaxed);
}

std::optional<chess::Position> PositionSearchDialog::selectedPosition() const {
    const auto selected = table_->selectionModel()->selectedRows();
    if (selected.size() != 1) return std::nullopt;
    const auto row = static_cast<std::size_t>(selected.front().row());
    return row < results_.size() ? std::optional(results_[row].position) : std::nullopt;
}

void PositionSearchDialog::updateActions() {
    const auto mode = static_cast<PgnPatternKind>(mode_->currentData().toInt());
    const bool isMoveMode = (mode == PgnPatternKind::Moves || mode == PgnPatternKind::ColorIndependentMoves);
    const bool isEndgameMode = (mode == PgnPatternKind::EndgameType);
    const bool isMotifMode = (mode == PgnPatternKind::TacticalMotif);
    const bool isSimilarMode = (mode == PgnPatternKind::SimilarPosition);
    endgameType_->setEnabled(!stop_ && isEndgameMode);
    motifType_->setEnabled(!stop_ && isMotifMode);
    minSimilarity_->setEnabled(!stop_ && isSimilarMode);
    fen_->setEnabled(!stop_ && !isMoveMode && !isEndgameMode && !isMotifMode);
    chess960_->setEnabled(fen_->isEnabled());
    moves_->setEnabled(!stop_ && isMoveMode);
    side_->setEnabled(!stop_ && mode != PgnPatternKind::Position);
    variants_->setEnabled(!stop_);
    mode_->setEnabled(!stop_);
    search_->setEnabled(!stop_);
    stopButton_->setEnabled(stop_ && !stop_->load(std::memory_order_relaxed));
    previous_->setEnabled(!stop_ && options_.offset > 0);
    next_->setEnabled(!stop_ && options_.offset + options_.limit < totalMatches_);
    open_->setEnabled(!stop_ && selectedPosition().has_value());
    export_->setEnabled(!stop_ && table_->selectionModel()->hasSelection());
}

void PositionSearchDialog::start() {
    options_ = {};
    options_.kind = static_cast<PgnPatternKind>(mode_->currentData().toInt());
    options_.endgameType = static_cast<database::EndgameType>(endgameType_->currentData().toInt());
    options_.motifKind = static_cast<database::MotifKind>(motifType_->currentData().toInt());
    options_.minSimilarityScore = minSimilarity_->value();
    options_.fen = fen_->text().trimmed().toStdString();
    options_.chess960 = chess960_->isChecked();
    if (options_.kind != PgnPatternKind::Position && side_->currentIndex() > 0)
        options_.sideToMove = side_->currentIndex() == 1 ? 'w' : 'b';
    for (const auto& token : moves_->text().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts))
        options_.moves.push_back(token.toStdString());
    options_.includeVariations = variants_->isChecked();
    runPage();
}

void PositionSearchDialog::runPage() {
    table_->setRowCount(0);
    results_.clear();
    status_->setText(tr("Searching stored PGN games…"));
    stop_ = std::make_shared<std::atomic_bool>(false);
    watcher_.setFuture(QtConcurrent::run([path = QFile::encodeName(path_), options = options_, stop = stop_] {
        database::Database db;
        if (const auto error = db.openReadOnly(path.constData())) {
            database::PgnPatternReport report;
            report.error = error;
            return report;
        }
        return database::searchPgnPatterns(db, options, *stop);
    }));
    updateActions();
}

void PositionSearchDialog::showResults() {
    auto report = watcher_.result();
    stop_.reset();
    totalMatches_ = report.totalMatches;
    if (report.error || report.cancelled) {
        totalMatches_ = 0;
        status_->setText(report.error ? QString::fromStdString(report.error->message) : tr("Search cancelled."));
        updateActions();
        return;
    }
    results_ = std::move(report.matches);
    table_->setRowCount(static_cast<int>(results_.size()));
    for (int row = 0; row < table_->rowCount(); ++row) {
        const auto& hit = results_[static_cast<std::size_t>(row)];
        const QString reason = hit.matchReason.empty()
            ? (hit.isHeuristic ? tr("Heuristic (%1%)").arg(hit.similarityScore) : tr("Exact"))
            : QString::fromStdString(hit.matchReason);
        const QStringList cells{QString::number(hit.gameId), QString::fromStdString(hit.white),
            QString::fromStdString(hit.black), QString::number(hit.ply), hit.position.sideToMove() == 'w' ? tr("White") : tr("Black"),
            hit.variation ? tr("Variation") : tr("Main line"), reason, QString::fromStdString(hit.position.toFen())};
        for (int column = 0; column < cells.size(); ++column)
            table_->setItem(row, column, new QTableWidgetItem(cells.at(column)));
    }
    auto summary = tr("%1 matching games.").arg(totalMatches_);
    if (report.unreadableGames) summary += QLatin1Char(' ') + tr("%1 unreadable PGNs skipped.").arg(report.unreadableGames);
    status_->setText(summary);
    if (table_->rowCount() > 0) table_->selectRow(0);
    updateActions();
}

void PositionSearchDialog::exportSelected() {
    std::vector<notation::EpdRecord> records;
    for (const auto& row : table_->selectionModel()->selectedRows()) {
        const auto& match = results_.at(static_cast<std::size_t>(row.row()));
        records.push_back({match.position, {}, {}, "game-" + std::to_string(match.gameId), std::nullopt});
    }
    const auto text = notation::formatEpd(records);
    if (!text) {
        QMessageBox::information(this, tr("Export selected positions"), tr("EPD export requires selected standard chess positions."));
        return;
    }
    QFileDialog chooser(this, tr("Export selected positions"), {}, tr("EPD files (*.epd)"));
    chooser.setAcceptMode(QFileDialog::AcceptSave);
    chooser.setDefaultSuffix(QStringLiteral("epd"));
    if (chooser.exec() != QDialog::Accepted) return;
    QSaveFile file(chooser.selectedFiles().first());
    const auto size = static_cast<qint64>(text->size());
    if (!file.open(QIODevice::WriteOnly) || file.write(text->data(), size) != size || !file.commit()) {
        QMessageBox::warning(this, tr("Export selected positions"), file.errorString());
        return;
    }
    status_->setText(tr("Exported %1 selected positions.").arg(records.size()));
}

} // namespace zelyrachess::ui
