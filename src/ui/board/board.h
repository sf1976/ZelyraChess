#pragma once
#include "core/game/game.h"
#include "core/game/premove.h"
#include "core/notation/san.h"
#include <QAction>
#include <QApplication>
#include <QResizeEvent>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QStatusBar>
#include <QSvgRenderer>
#include "ui/themes/board_appearance.h"
#include <QWidget>
#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <memory>
#include <vector>
using namespace zelyrachess::chess;
using zelyrachess::game::Game;
using zelyrachess::game::Outcome;
using zelyrachess::game::DrawClaim;

class Board : public QWidget {
public:
    using MoveRequestHandler = std::function<bool(Move)>;
    explicit Board(QWidget* parent = nullptr) : Board(*Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"), parent) {}
    explicit Board(Position initial, QWidget* parent = nullptr) : QWidget(parent), game_(std::move(initial)) {
        setMinimumSize(240, 240);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setFocusPolicy(Qt::StrongFocus);
        setAccessibleName(tr("Chessboard"));
        loadPieces();
        updateAccessibility();
    }
    [[nodiscard]] const Game& game() const { return game_; }
    bool setPlayerNames(std::string white, std::string black) {
        if (!game_.setPlayerNames(std::move(white), std::move(black))) return false;
        notifyGameChanged();
        return true;
    }
    [[nodiscard]] quint64 sessionGeneration() const { return sessionGeneration_; }
    [[nodiscard]] const Position& currentPosition() const { return game_.position(); }
    [[nodiscard]] std::vector<std::string> sanHistory() const { return game_.sanHistory(); }
    [[nodiscard]] bool canUndo() const { return game_.canUndo(); }
    [[nodiscard]] bool canRedo() const { return game_.canRedo(); }
    [[nodiscard]] bool isDark() const { return appearance_.shaded; }
    [[nodiscard]] bool hasUnsavedChanges() const {
        return modifiedStartingPosition_ || game_.hasUnsavedChanges() ||
            game_.initialPosition().toFen() != "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    }
    [[nodiscard]] int selectedSquare() const { return selected_; }
    [[nodiscard]] int keyboardSquare() const { return keyboardSquare_; }
    [[nodiscard]] QRect boardRect() const {
        const int cell = std::max(0, (std::min(width(), height()) - 20) / 8);
        const int side = cell * 8;
        return {(width() - side) / 2, (height() - side) / 2, side, side};
    }
    void setGameChangedHandler(std::function<void(bool movePlayed)> handler) { gameChanged_ = std::move(handler); }
    void setMoveGuard(std::function<bool()> guard) { moveGuard_ = std::move(guard); }
    void setMoveRequestHandler(MoveRequestHandler handler) { moveRequestHandler_ = std::move(handler); }
    void setHumanInputAllowed(bool allowed) {
        humanInputAllowed_ = allowed;
        if (!allowed) { selected_ = -1; dragging_ = false; dragEnabled_ = false; }
        updateAccessibility();
        update();
    }
    [[nodiscard]] bool humanInputAllowed() const { return humanInputAllowed_; }
    void setPremoveIntentHandler(std::function<void(std::optional<zelyrachess::game::PremoveIntent>)> handler) {
        premoveIntentHandler_ = std::move(handler);
    }
    void setPremoveInputEnabled(bool enabled, char humanSide) {
        premoveInputEnabled_ = enabled;
        premoveHumanSide_ = humanSide;
        selected_ = -1;
        dragging_ = false;
        dragEnabled_ = false;
        updateAccessibility();
        update();
    }
    [[nodiscard]] bool premoveInputEnabled() const { return premoveInputEnabled_; }
    void setPremoveIntent(std::optional<zelyrachess::game::PremoveIntent> intent) {
        premoveIntent_ = std::move(intent);
        selected_ = -1;
        dragging_ = false;
        updateAccessibility();
        update();
    }
    [[nodiscard]] std::optional<zelyrachess::game::PremoveIntent> premoveIntent() const { return premoveIntent_; }
    void loadGame(Game game) {
        ++sessionGeneration_;
        game_ = std::move(game);
        modifiedStartingPosition_ = false;
        selected_ = -1;
        dragging_ = false;
        refresh();
        notifyGameChanged();
    }
    void loadPosition(Position position) {
        ++sessionGeneration_;
        game_ = Game(std::move(position));
        modifiedStartingPosition_ = true;
        selected_ = -1; dragging_ = false; refresh(); notifyGameChanged();
    }
    void undo() { if (game_.undo()) { selected_ = -1; dragging_ = false; refresh(); notifyGameChanged(); } }
    void redo() { if (game_.redo()) { selected_ = -1; dragging_ = false; refresh(); notifyGameChanged(); } }
    bool selectGameNode(std::size_t nodeId) {
        if (!game_.selectNode(nodeId)) return false;
        selected_ = -1; dragging_ = false; refresh(); notifyGameChanged(); return true;
    }
    bool reorderGameVariations(std::size_t parentId, const std::vector<std::size_t>& order) {
        return game_.reorderVariations(parentId, order);
    }
    void notifyGameTreeChanged() { refresh(); notifyGameChanged(); }
    bool finishGame(Outcome result) {
        if (!game_.finish(result)) return false;
        selected_ = -1; dragging_ = false; refresh(); notifyGameChanged();
        return true;
    }
    void reset() { ++sessionGeneration_; game_.reset(); modifiedStartingPosition_ = false; selected_ = -1; dragging_ = false; refresh(); notifyGameChanged(); }
    bool playMove(Move move) {
        if (moveGuard_ && !moveGuard_()) return false;
        if (!game_.play(move)) return false;
        selected_ = -1;
        dragging_ = false;
        refresh();
        notifyGameChanged(true);
        return true;
    }
    [[nodiscard]] bool confirmDiscard(QWidget* dialogParent = nullptr) {
        if (!hasUnsavedChanges()) return true;
        return QMessageBox::question(dialogParent ? dialogParent : this, tr("Discard game?"),
            tr("The current game is not saved. Discard it?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    }
    void requestNewGame() { if (confirmDiscard()) reset(); }
    void flip() { flipped_ = !flipped_; update(); }
    void setFlipped(bool flipped) { flipped_ = flipped; update(); }
    [[nodiscard]] bool isFlipped() const { return flipped_; }
    void claimDraw() {
        struct Choice { DrawClaim claim; std::optional<Move> intended; };
        std::vector<Choice> choices;
        QStringList labels;
        for (auto claim : {DrawClaim::Threefold, DrawClaim::FiftyMove}) {
            QString reason = claim == DrawClaim::Threefold ? tr("Threefold repetition") : tr("50-move rule");
            if (game_.canClaim(claim)) { choices.push_back({claim, std::nullopt}); labels << reason; }
            for (auto move : game_.position().legalMoves()) {
                if (!game_.canClaim(claim, move)) continue;
                auto san = zelyrachess::notation::formatSan(game_.position(), move);
                if (san) { choices.push_back({claim, move}); labels << tr("%1 — intended move %2").arg(reason, QString::fromStdString(*san)); }
            }
        }
        if (choices.empty()) { QMessageBox::information(this, tr("Claim draw"), tr("No valid draw claim is available.")); return; }
        bool ok = false;
        auto selected = QInputDialog::getItem(this, tr("Claim draw"), tr("Choose the claim:"), labels, 0, false, &ok);
        if (!ok) return;
        int index = labels.indexOf(selected);
        if (index >= 0 && game_.claimDraw(choices[static_cast<std::size_t>(index)].claim, choices[static_cast<std::size_t>(index)].intended)) {
            selected_ = -1; dragging_ = false; refresh(); notifyGameChanged();
        }
    }
    [[nodiscard]] QString statusText() const {
        auto state = game_.status();
        switch (state.outcome) {
        case Outcome::Checkmate: return tr("Checkmate");
        case Outcome::Stalemate: return tr("Stalemate");
        case Outcome::SeventyFiveMove: return tr("Draw: 75-move rule");
        case Outcome::FivefoldRepetition: return tr("Draw: fivefold repetition");
        case Outcome::ClaimedThreefold: return tr("Draw claimed: threefold repetition");
        case Outcome::ClaimedFiftyMove: return tr("Draw claimed: 50-move rule");
        case Outcome::InsufficientMaterial: return tr("Draw: insufficient material");
        case Outcome::DeadPosition: return tr("Draw: dead position");
        case Outcome::DrawAgreed: return tr("Draw agreed");
        case Outcome::WhiteResigned: return tr("White resigned");
        case Outcome::BlackResigned: return tr("Black resigned");
        case Outcome::Ongoing: {
            QString message = game_.position().sideToMove() == 'w' ? tr("White to move") : tr("Black to move");
            if (game_.position().inCheck(game_.position().sideToMove())) message += tr(" — check");
            if (state.claimFiftyMove || state.claimThreefold) message += tr(" — draw may be claimed");
            return message;
        }
        }
        return {};
    }
    void refresh() {
        const QString message = statusText();
        if (auto* main = qobject_cast<QMainWindow*>(window())) main->statusBar()->showMessage(message);
        updateAccessibility(message);
        update();
    }
    [[nodiscard]] const zelyrachess::ui::BoardAppearance& boardAppearance() const { return appearance_; }
    void setBoardAppearance(const zelyrachess::ui::BoardAppearance& appearance) {
        if (appearance_ == appearance) return;
        const bool changedPieces = appearance_.pieces != appearance.pieces;
        appearance_ = appearance;
        if (changedPieces) loadPieces();
        update();
    }
protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        update();
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        const QRect square = boardRect();
        const int cell = square.width() / 8;
        if (cell <= 0) return;
        const int ox = square.x(), oy = square.y();
        const QRectF boardRect(ox, oy, cell * 8, cell * 8);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, appearance_.shaded ? 80 : 34));
        p.drawRoundedRect(boardRect.adjusted(-7, -3, 7, 11), 12, 12);
        p.setBrush(appearance_.shaded ? QColor("#17211d") : QColor("#526a58"));
        p.drawRoundedRect(boardRect.adjusted(-7, -7, 7, 7), 12, 12);
        p.setPen(QPen(appearance_.shaded ? QColor("#334a3e") : QColor("#80927c"), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(boardRect.adjusted(-6.5, -6.5, 6.5, 6.5), 10, 10);
        const auto& position = game_.position();
        const bool ongoing = game_.status().outcome == Outcome::Ongoing;
        const auto legal = ongoing ? position.legalMoves() : std::vector<Move>{};
        const auto lastMove = game_.lastMove();
        const bool inCheck = position.inCheck(position.sideToMove());
        const auto light = appearance_.lightSquare();
        const auto dark = appearance_.darkSquare();
        for (int row = 0; row < 8; ++row) for (int col = 0; col < 8; ++col) {
            const int file = flipped_ ? 7 - col : col, rank = flipped_ ? row : 7 - row, sq = rank * 8 + file;
            const QRect rect(ox + col * cell, oy + row * cell, cell, cell);
            p.fillRect(rect, (file + rank) % 2 ? light : dark);
            if (premoveIntent_ && (premoveIntent_->from == sq || premoveIntent_->to == sq))
                p.fillRect(rect, QColor(117, 74, 175, premoveIntent_->from == sq ? 85 : 130));
            if (lastMove && (lastMove->from == sq || lastMove->to == sq)) p.fillRect(rect, QColor(232, 185, 54, 115));
            const char king = position.sideToMove() == 'w' ? 'K' : 'k';
            if (inCheck && position.at(file, rank) == king) p.fillRect(rect, QColor(199, 55, 55, 170));
            if (ongoing && sq == selected_) p.fillRect(rect, premoveInputEnabled_ ? QColor(117, 74, 175, 150) : QColor(246, 202, 71, 150));
            if (hasFocus() && sq == keyboardSquare_) {
                p.setPen(QPen(QColor("#e9ad43"), std::max(2, cell / 42))); p.setBrush(Qt::NoBrush); p.drawRect(rect.adjusted(3, 3, -3, -3));
            }
            if (ongoing && !premoveInputEnabled_ && selected_ >= 0 && std::any_of(legal.begin(), legal.end(), [&](Move m) { return m.from == selected_ && m.to == sq; })) {
                p.setPen(Qt::NoPen); p.setBrush(QColor(30, 60, 42, 110)); p.drawEllipse(rect.center(), cell / 8, cell / 8);
            }
            if (!(dragging_ && sq == selected_)) {
                const char piece = position.at(file, rank);
                const auto renderer = pieces_.find(piece);
                if (renderer != pieces_.end())
                    renderer->second->render(&p, QRectF(rect).adjusted(cell * 0.04, cell * 0.04, -cell * 0.04, -cell * 0.04));
            }
            QFont label = p.font(); label.setPixelSize(std::max(9, cell / 6)); label.setBold(true); p.setFont(label);
            p.setPen((file + rank) % 2 ? dark : light);
            if (row == 7) p.drawText(rect.adjusted(0, 0, -3, -1), Qt::AlignRight | Qt::AlignBottom, QString(QChar::fromLatin1(static_cast<char>('a' + file))));
            if (col == 0) p.drawText(rect.adjusted(3, 1, 0, 0), Qt::AlignLeft | Qt::AlignTop, QString::number(rank + 1));
        }
        if (ongoing && dragging_ && selected_ >= 0) {
            const char piece = position.at(selected_ % 8, selected_ / 8);
            const auto renderer = pieces_.find(piece);
            if (renderer != pieces_.end()) {
                const QRectF dragged(dragPos_.x() - cell * 0.46, dragPos_.y() - cell * 0.46, cell * 0.92, cell * 0.92);
                renderer->second->render(&p, dragged);
            }
        }
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (!humanInputAllowed_) return;
        if (event->button() != Qt::LeftButton) return;
        const QRect square = boardRect();
        const int cell = square.width() / 8;
        if (cell <= 0) return;
        if (game_.status().outcome != Outcome::Ongoing) {
            selected_ = -1; dragging_ = false; dragEnabled_ = false;
            refresh();
            return;
        }
        dragStart_ = event->position().toPoint();
        dragPos_ = dragStart_;
        dragging_ = false;
        dragEnabled_ = true;
        const int ox = square.x(), oy = square.y();
        const int x = static_cast<int>(event->position().x()) - ox, y = static_cast<int>(event->position().y()) - oy;
        if (x < 0 || y < 0 || x >= cell * 8 || y >= cell * 8) return;
        const int col = x / cell, row = y / cell, sq = (flipped_ ? row : 7 - row) * 8 + (flipped_ ? 7 - col : col);
        if (premoveInputEnabled_) {
            dragStart_ = event->position().toPoint();
            dragPos_ = dragStart_;
            dragging_ = false;
            dragEnabled_ = true;
            if (selected_ < 0) {
                const char piece = game_.position().at(sq % 8, sq / 8);
                const char pieceSide = piece >= 'A' && piece <= 'Z' ? 'w' : 'b';
                if (piece == '.' || pieceSide != premoveHumanSide_) {
                    if (auto* main = qobject_cast<QMainWindow*>(window()))
                        main->statusBar()->showMessage(tr("Choose one of your pieces for the premove."), 3000);
                    selected_ = -1;
                    update();
                    return;
                }
                selected_ = sq;
                update();
                return;
            }
            const int from = selected_;
            selected_ = -1;
            dragEnabled_ = false;
            if (from == sq) { update(); return; }
            const char piece = game_.position().at(from % 8, from / 8);
            char promotion = 0;
            const int targetRank = sq / 8;
            if (std::toupper(static_cast<unsigned char>(piece)) == 'P' &&
                ((premoveHumanSide_ == 'w' && targetRank == 7) || (premoveHumanSide_ == 'b' && targetRank == 0))) {
                promotion = 'q';
                if (auto* main = qobject_cast<QMainWindow*>(window()))
                    main->statusBar()->showMessage(tr("Premove promotion defaults to queen."), 4000);
            }
            premoveIntent_ = zelyrachess::game::PremoveIntent{from, sq, promotion};
            updateAccessibility();
            update();
            if (premoveIntentHandler_) premoveIntentHandler_(premoveIntent_);
            return;
        }
        const auto moves = game_.position().legalMoves();
        std::vector<Move> candidates;
        for (auto m : moves) if (m.from == selected_ && m.to == sq) candidates.push_back(m);
        if (!candidates.empty()) {
            Move chosen = candidates.front();
            if (candidates.size() > 1) {
                const QStringList choices{tr("Queen"), tr("Rook"), tr("Bishop"), tr("Knight")};
                bool ok = false; auto choice = QInputDialog::getItem(this, tr("Promotion"), tr("Promote to:"), choices, 0, false, &ok);
                if (!ok) return;
                chosen.promotion = "qrbn"[choices.indexOf(choice)];
            }
            selected_ = -1;
            dragging_ = false;
            if (moveRequestHandler_) (void)moveRequestHandler_(chosen);
            else if (playMove(chosen)) return;
        } else {
            selected_ = std::any_of(moves.begin(), moves.end(), [&](Move m) { return m.from == sq; }) ? sq : -1;
        }
        refresh();
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (!dragEnabled_ || selected_ < 0 || !(event->buttons() & Qt::LeftButton)) return;
        if ((event->position().toPoint() - dragStart_).manhattanLength() >= QApplication::startDragDistance()) {
            dragging_ = true;
            dragPos_ = event->position().toPoint();
            update();
        }
    }
    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton || !dragEnabled_) return;
        dragEnabled_ = false;
        const bool wasDragging = dragging_;
        dragging_ = false;
        if ((event->position().toPoint() - dragStart_).manhattanLength() < QApplication::startDragDistance()) {
            if (wasDragging) update();
            return;
        }
        QMouseEvent click(QEvent::MouseButtonPress, event->position(), event->globalPosition(), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        mousePressEvent(&click);
        dragEnabled_ = false;
        dragging_ = false;
    }
    void keyPressEvent(QKeyEvent* event) override {
        if (!humanInputAllowed_) return;
        int file = keyboardSquare_ % 8, rank = keyboardSquare_ / 8;
        const int direction = flipped_ ? -1 : 1;
        switch (event->key()) {
        case Qt::Key_Left: file = std::clamp(file - direction, 0, 7); break;
        case Qt::Key_Right: file = std::clamp(file + direction, 0, 7); break;
        case Qt::Key_Up: rank = std::clamp(rank + direction, 0, 7); break;
        case Qt::Key_Down: rank = std::clamp(rank - direction, 0, 7); break;
        case Qt::Key_Escape:
            if (premoveInputEnabled_ && (selected_ >= 0 || premoveIntent_)) {
                const bool hadIntent = premoveIntent_.has_value();
                selected_ = -1;
                dragging_ = false;
                dragEnabled_ = false;
                premoveIntent_.reset();
                updateAccessibility();
                update();
                if (hadIntent && premoveIntentHandler_) premoveIntentHandler_(std::nullopt);
                return;
            }
            selected_ = -1;
            dragging_ = false;
            updateAccessibility();
            update();
            return;
        case Qt::Key_Space: case Qt::Key_Return: case Qt::Key_Enter: {
            const QRect square = boardRect();
            const int cell = square.width() / 8;
            if (cell <= 0) return;
            const int ox = square.x(), oy = square.y();
            const int col = flipped_ ? 7 - file : file, row = flipped_ ? rank : 7 - rank;
            const QPointF point(ox + col * cell + cell / 2, oy + row * cell + cell / 2);
            QMouseEvent click(QEvent::MouseButtonPress, point, mapToGlobal(point.toPoint()), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            mousePressEvent(&click);
            dragEnabled_ = false;
            dragging_ = false;
            return;
        }
        default: QWidget::keyPressEvent(event); return;
        }
        keyboardSquare_ = rank * 8 + file;
        updateAccessibility();
        update();
    }
private:
    void loadPieces() {
        for (char piece : std::string_view("KQRBNPkqrbnp"))
            pieces_[piece] = std::make_unique<QSvgRenderer>(zelyrachess::ui::pieceResource(appearance_.pieces, piece));
    }
    static QString squareName(int sq) {
        if (sq < 0 || sq >= 64) return {};
        return QString("%1%2").arg(QChar::fromLatin1(static_cast<char>('a' + sq % 8))).arg(sq / 8 + 1);
    }
    void updateAccessibility() { updateAccessibility(statusText()); }
    void updateAccessibility(const QString& status) {
        setAccessibleName(tr("Chessboard"));
        QString desc = status + QStringLiteral(". ") + tr("Focus square %1").arg(squareName(keyboardSquare_));
        if (selected_ >= 0) desc += QStringLiteral(". ") + tr("Selected square %1").arg(squareName(selected_));
        setAccessibleDescription(desc);
    }
    void notifyGameChanged(bool movePlayed = false) { if (gameChanged_) gameChanged_(movePlayed); }
    Game game_;
    quint64 sessionGeneration_ = 0;
    bool modifiedStartingPosition_ = false;
    std::function<void(bool)> gameChanged_;
    std::function<bool()> moveGuard_;
    MoveRequestHandler moveRequestHandler_;
    std::function<void(std::optional<zelyrachess::game::PremoveIntent>)> premoveIntentHandler_;
    std::optional<zelyrachess::game::PremoveIntent> premoveIntent_;
    std::map<char, std::unique_ptr<QSvgRenderer>> pieces_;
    int selected_ = -1;
    int keyboardSquare_ = 12;
    QPoint dragStart_;
    QPoint dragPos_;
    bool dragEnabled_ = false;
    bool dragging_ = false;
    bool premoveInputEnabled_ = false;
    bool humanInputAllowed_ = true;
    char premoveHumanSide_ = 'w';
    zelyrachess::ui::BoardAppearance appearance_;
    bool flipped_ = false;
};
