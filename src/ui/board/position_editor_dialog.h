#pragma once

#include "core/chess/position.h"
#include "ui/widgets/dialog_window.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <array>
#include <cctype>
#include <QFormLayout>
#include <QIcon>
#include <QSizePolicy>
#include <QStringList>
#include <QStyle>

class PositionEditorDialog final : public QDialog {
public:
    explicit PositionEditorDialog(const QString& initialFen, bool chess960, QWidget* parent = nullptr)
        : QDialog(parent), chess960_(chess960) {
        zelyrachess::ui::enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("positionEditorDialog"));
        setWindowTitle(tr("Edit position"));
        setMinimumSize(680, 550);
        resize(900, 720);
        auto* root = new QVBoxLayout(this);
        auto* heading = new QLabel(tr("Build a position"), this);
        heading->setObjectName(QStringLiteral("positionEditorTitle"));
        root->addWidget(heading);
        auto* subtitle = new QLabel(tr("Choose a piece, then place it on the board. Select Erase to remove a piece."), this);
        subtitle->setWordWrap(true);
        root->addWidget(subtitle);

        auto* body = new QHBoxLayout;
        auto* boardBox = new QGroupBox(tr("Position"), this);
        auto* boardLayout = new QGridLayout(boardBox);
        boardLayout->setSpacing(2);
        boardLayout->setContentsMargins(8, 8, 8, 8);
        for (int visualRank = 0; visualRank < 8; ++visualRank) {
            for (int file = 0; file < 8; ++file) {
                const int rank = 7 - visualRank;
                const int square = rank * 8 + file;
                auto* cell = new QToolButton(boardBox);
                cell->setObjectName(QStringLiteral("positionSquare_%1%2").arg(QChar('a' + file)).arg(rank + 1));
                cell->setAccessibleName(tr("Square %1%2").arg(QChar('a' + file)).arg(rank + 1));
                cell->setMinimumSize(48, 48);
                cell->setIconSize(QSize(40, 40));
                cell->setProperty("square", square);
                cell->setStyleSheet(((file + rank) % 2 == 0)
                    ? QStringLiteral("QToolButton { background:#e8dfc7; border:0; }")
                    : QStringLiteral("QToolButton { background:#72916f; border:0; }"));
                QObject::connect(cell, &QToolButton::clicked, this, [this, square] { placeAt(square); });
                squares_[static_cast<std::size_t>(square)] = cell;
                boardLayout->addWidget(cell, visualRank, file);
            }
        }
        for (int i = 0; i < 8; ++i) {
            auto* fileLabel = new QLabel(QString(QChar('a' + i)), boardBox);
            fileLabel->setAlignment(Qt::AlignCenter);
            boardLayout->addWidget(fileLabel, 8, i);
            auto* rankLabel = new QLabel(QString::number(8 - i), boardBox);
            rankLabel->setAlignment(Qt::AlignCenter);
            boardLayout->addWidget(rankLabel, i, 8);
        }
        body->addWidget(boardBox, 3);

        auto* toolsBox = new QGroupBox(tr("Pieces and position"), this);
        auto* tools = new QVBoxLayout(toolsBox);
        auto* palette = new QGridLayout;
        palette->setSpacing(6);
        static constexpr std::array<char, 12> pieces{'K','Q','R','B','N','P','k','q','r','b','n','p'};
        for (std::size_t i = 0; i < pieces.size(); ++i) {
            const char piece = pieces[i];
            auto* button = new QToolButton(toolsBox);
            const QString name = pieceName(piece);
            button->setObjectName(QStringLiteral("positionPiece_%1").arg(QChar::fromLatin1(piece)));
            button->setAccessibleName(name);
            button->setToolTip(name);
            const auto upper = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            const QString iconPath = QStringLiteral(":/zelyrachess/pieces/%1%2.svg")
                .arg(QChar::fromLatin1(std::isupper(static_cast<unsigned char>(piece)) ? 'w' : 'b'))
                .arg(QChar::fromLatin1(upper));
            button->setIcon(QIcon(iconPath));
            button->setIconSize(QSize(32, 32));
            button->setMinimumSize(42, 40);
            pieceButtons_[i] = button;
            QObject::connect(button, &QToolButton::clicked, this, [this, piece] { selectPiece(piece); });
            palette->addWidget(button, static_cast<int>(i / 6), static_cast<int>(i % 6));
        }
        tools->addLayout(palette);
        eraseButton_ = new QPushButton(tr("Erase"), toolsBox);
        eraseButton_->setObjectName(QStringLiteral("positionEraseButton"));
        QObject::connect(eraseButton_, &QPushButton::clicked, this, [this] { selectPiece(' '); });
        tools->addWidget(eraseButton_);
        auto* boardActions = new QHBoxLayout;
        auto* clearButton = new QPushButton(tr("Clear board"), toolsBox);
        clearButton->setObjectName(QStringLiteral("positionClearBoardButton"));
        auto* startButton = new QPushButton(tr("Starting position"), toolsBox);
        startButton->setObjectName(QStringLiteral("positionStartingBoardButton"));
        boardActions->addWidget(clearButton);
        boardActions->addWidget(startButton);
        tools->addLayout(boardActions);
        QObject::connect(clearButton, &QPushButton::clicked, this, [this] { board_.fill(' '); refreshBoard(); updateFen(); });
        QObject::connect(startButton, &QPushButton::clicked, this, [this] {
            if (const auto start = chess960_ ? zelyrachess::chess::Position::chess960Start(518)
                                             : zelyrachess::chess::Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")) {
                loadPosition(*start);
            }
        });

        auto* metadata = new QFormLayout;
        sideToMove_ = new QComboBox(toolsBox);
        sideToMove_->setObjectName(QStringLiteral("positionSideToMove"));
        sideToMove_->addItem(tr("White to move"), QStringLiteral("w"));
        sideToMove_->addItem(tr("Black to move"), QStringLiteral("b"));
        castling_ = new QLineEdit(toolsBox);
        castling_->setObjectName(QStringLiteral("positionCastlingRights"));
        castling_->setPlaceholderText(QStringLiteral("KQkq or -"));
        enPassant_ = new QComboBox(toolsBox);
        enPassant_->setObjectName(QStringLiteral("positionEnPassant"));
        enPassant_->addItem(QStringLiteral("-"), QStringLiteral("-"));
        for (int rank : {3, 6}) for (char file = 'a'; file <= 'h'; ++file) {
            const QString square = QString(QChar(file)) + QString::number(rank);
            enPassant_->addItem(square, square);
        }
        halfmove_ = new QSpinBox(toolsBox);
        halfmove_->setObjectName(QStringLiteral("positionHalfmoveClock"));
        halfmove_->setRange(0, 999999999);
        fullmove_ = new QSpinBox(toolsBox);
        fullmove_->setObjectName(QStringLiteral("positionFullmoveNumber"));
        fullmove_->setRange(1, 999999999);
        metadata->addRow(tr("Side to move"), sideToMove_);
        metadata->addRow(tr("Castling rights"), castling_);
        metadata->addRow(tr("En-passant square"), enPassant_);
        metadata->addRow(tr("Halfmove clock"), halfmove_);
        metadata->addRow(tr("Fullmove number"), fullmove_);
        tools->addLayout(metadata);
        tools->addWidget(new QLabel(tr("FEN preview (editable):"), toolsBox));
        fen_ = new QLineEdit(toolsBox);
        fen_->setObjectName(QStringLiteral("positionFenEditor"));
        fen_->setAccessibleName(tr("Position FEN"));
        fen_->setMaxLength(static_cast<int>(zelyrachess::chess::kMaxFenBytes));
        tools->addWidget(fen_);
        validation_ = new QLabel(this);
        validation_->setObjectName(QStringLiteral("positionValidation"));
        validation_->setWordWrap(true);
        tools->addWidget(validation_);
        selectPiece('P');
        tools->addStretch(1);
        auto* toolsScroll = new QScrollArea(this);
        toolsScroll->setObjectName(QStringLiteral("positionEditorToolsScroll"));
        toolsScroll->setWidgetResizable(true);
        toolsScroll->setFrameShape(QFrame::NoFrame);
        toolsScroll->setWidget(toolsBox);
        body->addWidget(toolsScroll, 2);
        root->addLayout(body, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Apply, this);
        buttons->setObjectName(QStringLiteral("positionEditorButtons"));
        buttons->button(QDialogButtonBox::Apply)->setObjectName(QStringLiteral("positionEditorApply"));
        buttons->button(QDialogButtonBox::Apply)->setText(tr("Apply"));
        buttons->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));
        applyButton_ = buttons->button(QDialogButtonBox::Apply);
        root->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        QObject::connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, [this] {
            if (validateFen()) accept();
        });
        QObject::connect(fen_, &QLineEdit::editingFinished, this, [this] { parseFenIntoControls(); });
        const std::array<QWidget*, 5> metadataControls{sideToMove_, castling_, enPassant_, halfmove_, fullmove_};
        for (auto* control : metadataControls) {
            if (auto* combo = qobject_cast<QComboBox*>(control)) QObject::connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { updateFen(); });
            else if (auto* edit = qobject_cast<QLineEdit*>(control)) QObject::connect(edit, &QLineEdit::editingFinished, this, [this] { updateFen(); });
            else if (auto* spin = qobject_cast<QSpinBox*>(control)) QObject::connect(spin, qOverload<int>(&QSpinBox::valueChanged), this, [this] { updateFen(); });
        }
        loadInitial(initialFen);
    }

    [[nodiscard]] QString fen() const { return fen_->text().trimmed(); }

private:
    static QString pieceName(char piece) {
        switch (static_cast<char>(std::toupper(static_cast<unsigned char>(piece)))) {
        case 'K': return std::isupper(static_cast<unsigned char>(piece)) ? tr("White king") : tr("Black king");
        case 'Q': return std::isupper(static_cast<unsigned char>(piece)) ? tr("White queen") : tr("Black queen");
        case 'R': return std::isupper(static_cast<unsigned char>(piece)) ? tr("White rook") : tr("Black rook");
        case 'B': return std::isupper(static_cast<unsigned char>(piece)) ? tr("White bishop") : tr("Black bishop");
        case 'N': return std::isupper(static_cast<unsigned char>(piece)) ? tr("White knight") : tr("Black knight");
        default: return std::isupper(static_cast<unsigned char>(piece)) ? tr("White pawn") : tr("Black pawn");
        }
    }
    void selectPiece(char piece) {
        selectedPiece_ = piece;
        eraseButton_->setProperty("selected", piece == ' ');
        eraseButton_->style()->unpolish(eraseButton_);
        eraseButton_->style()->polish(eraseButton_);
        for (std::size_t i = 0; i < pieceButtons_.size(); ++i) {
            const char candidate = "KQRBNPkqrbnp"[i];
            pieceButtons_[i]->setProperty("selected", candidate == piece);
            pieceButtons_[i]->style()->unpolish(pieceButtons_[i]);
            pieceButtons_[i]->style()->polish(pieceButtons_[i]);
        }
    }
    void placeAt(int square) {
        board_[static_cast<std::size_t>(square)] = selectedPiece_;
        refreshBoard();
        updateFen();
    }
    void refreshBoard() {
        for (std::size_t i = 0; i < board_.size(); ++i) {
            const char piece = board_[i];
            const auto icon = (piece == ' ' || piece == '\0')
                ? QIcon{}
                : QIcon(QStringLiteral(":/zelyrachess/pieces/%1%2.svg")
                    .arg(QChar::fromLatin1(std::isupper(static_cast<unsigned char>(piece)) ? 'w' : 'b'))
                    .arg(QChar::fromLatin1(static_cast<char>(std::toupper(static_cast<unsigned char>(piece))))));
            squares_[i]->setIcon(icon);
            squares_[i]->setAccessibleDescription((piece == ' ' || piece == '\0') ? tr("Empty") : pieceName(piece));
        }
    }
    void loadInitial(const QString& fen) {
        const auto parsed = zelyrachess::chess::Position::fromValidatedFen(fen.toStdString(), chess960_);
        if (parsed) loadPosition(*parsed);
        else if (const auto initial = zelyrachess::chess::Position::fromValidatedFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")) loadPosition(*initial);
    }
    void loadPosition(const zelyrachess::chess::Position& position) {
        for (int rank = 0; rank < 8; ++rank)
            for (int file = 0; file < 8; ++file) {
                const char piece = position.at(file, rank);
                board_[static_cast<std::size_t>(rank * 8 + file)] = piece == '\0' ? ' ' : piece;
            }
        refreshBoard();
        const QStringList fields = QString::fromStdString(position.toFen()).split(QLatin1Char(' '));
        if (fields.size() == 6) {
            sideToMove_->setCurrentIndex(fields[1] == QStringLiteral("b") ? 1 : 0);
            castling_->setText(fields[2]);
            const int ep = enPassant_->findData(fields[3]);
            enPassant_->setCurrentIndex(ep >= 0 ? ep : 0);
            halfmove_->setValue(fields[4].toInt());
            fullmove_->setValue(fields[5].toInt());
        }
        updateFen();
    }
    QString composedFen() const {
        QString placement;
        for (int rank = 7; rank >= 0; --rank) {
            int empty = 0;
            for (int file = 0; file < 8; ++file) {
                const char piece = board_[static_cast<std::size_t>(rank * 8 + file)];
                if (piece == ' ' || piece == '\0') { ++empty; continue; }
                if (empty) { placement += QString::number(empty); empty = 0; }
                placement += QChar::fromLatin1(piece);
            }
            if (empty) placement += QString::number(empty);
            if (rank) placement += QLatin1Char('/');
        }
        const QString rights = castling_->text().trimmed().isEmpty() ? QStringLiteral("-") : castling_->text().trimmed();
        return QStringLiteral("%1 %2 %3 %4 %5 %6")
            .arg(placement, sideToMove_->currentData().toString(), rights, enPassant_->currentData().toString())
            .arg(halfmove_->value()).arg(fullmove_->value());
    }
    bool validateFen() {
        const auto parsed = zelyrachess::chess::Position::fromValidatedFen(fen().toStdString(), chess960_);
        const bool valid = parsed.has_value();
        if (applyButton_) applyButton_->setEnabled(valid);
        validation_->setText(valid ? tr("Valid position. Apply to use it in the current game.")
                                   : tr("This position is incomplete or structurally invalid. Check both kings, pawns, castling rights, and FEN fields."));
        validation_->setProperty("valid", valid);
        return valid;
    }
    void updateFen() {
        fen_->setText(composedFen());
        fen_->setCursorPosition(0);
        validateFen();
    }
    void parseFenIntoControls() {
        const auto parsed = zelyrachess::chess::Position::fromValidatedFen(fen_->text().trimmed().toStdString(), chess960_);
        if (parsed) loadPosition(*parsed);
        else validateFen();
    }

    bool chess960_ = false;
    char selectedPiece_ = 'P';
    std::array<char, 64> board_{};
    std::array<QToolButton*, 64> squares_{};
    std::array<QToolButton*, 12> pieceButtons_{};
    QPushButton* eraseButton_ = nullptr;
    QPushButton* applyButton_ = nullptr;
    QComboBox* sideToMove_ = nullptr;
    QLineEdit* castling_ = nullptr;
    QComboBox* enPassant_ = nullptr;
    QSpinBox* halfmove_ = nullptr;
    QSpinBox* fullmove_ = nullptr;
    QLineEdit* fen_ = nullptr;
    QLabel* validation_ = nullptr;
};
