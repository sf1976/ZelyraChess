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
#include <cmath>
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
    struct BoardArrow {
        int from = -1;
        int to = -1;
        QColor color{21, 128, 61, 185};
        double widthScale = 1.0;
    };
    struct SquareHighlight {
        int square = -1;
        QColor color{21, 128, 61, 130};
    };
    struct MoveQualityBadge {
        int square = -1;
        QString glyph;
        QColor color{22, 163, 74};
    };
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
        int limit = std::min(width(), height()) - 20;
        if (maxBoardSide_ > 0) limit = std::min(limit, maxBoardSide_);
        const int cell = std::max(0, limit / 8);
        const int side = cell * 8;
        return {(width() - side) / 2, (height() - side) / 2, side, side};
    }
    void setMaxBoardSide(int maxSide) {
        const int clamped = std::max(0, maxSide);
        if (maxBoardSide_ == clamped) return;
        maxBoardSide_ = clamped;
        update();
    }
    [[nodiscard]] int maxBoardSide() const { return maxBoardSide_; }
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
    void setEngineArrows(std::vector<BoardArrow> arrows) {
        engineArrows_ = std::move(arrows);
        update();
    }
    void clearEngineArrows() {
        if (engineArrows_.empty()) return;
        engineArrows_.clear();
        update();
    }
    [[nodiscard]] const std::vector<BoardArrow>& engineArrows() const { return engineArrows_; }
    void setMoveQualityBadge(std::optional<MoveQualityBadge> badge) {
        moveQualityBadge_ = std::move(badge);
        update();
    }
    [[nodiscard]] const std::optional<MoveQualityBadge>& moveQualityBadge() const { return moveQualityBadge_; }
    void clearUserAnnotations() {
        if (userArrows_.empty() && userHighlights_.empty()) return;
        userArrows_.clear();
        userHighlights_.clear();
        update();
    }
    [[nodiscard]] const std::vector<BoardArrow>& userArrows() const { return userArrows_; }
    [[nodiscard]] const std::vector<SquareHighlight>& userHighlights() const { return userHighlights_; }
    [[nodiscard]] QString formatPgnAnnotations() const {
        auto colorCode = [](const QColor& c) -> QChar {
            if (c.red() > 190 && c.green() < 100) return QLatin1Char('R');
            if (c.red() > 190 && c.green() > 150) return QLatin1Char('Y');
            if (c.blue() > 180 && c.red() < 100) return QLatin1Char('B');
            return QLatin1Char('G');
        };
        QStringList parts;
        if (!userHighlights_.empty()) {
            QStringList items;
            for (const auto& h : userHighlights_) {
                if (h.square >= 0 && h.square < 64) items << (QString(colorCode(h.color)) + squareName(h.square));
            }
            if (!items.isEmpty()) parts << QStringLiteral("[%csl %1]").arg(items.join(QLatin1Char(',')));
        }
        if (!userArrows_.empty()) {
            QStringList items;
            for (const auto& a : userArrows_) {
                if (a.from >= 0 && a.from < 64 && a.to >= 0 && a.to < 64) {
                    items << (QString(colorCode(a.color)) + squareName(a.from) + squareName(a.to));
                }
            }
            if (!items.isEmpty()) parts << QStringLiteral("[%cal %1]").arg(items.join(QLatin1Char(',')));
        }
        return parts.join(QLatin1Char(' '));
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
            for (const auto& hl : userHighlights_) {
                if (hl.square == sq) p.fillRect(rect, hl.color);
            }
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
        auto squareCenter = [&](int sq) -> QPointF {
            const int f = sq % 8;
            const int r = sq / 8;
            const int c = flipped_ ? 7 - f : f;
            const int rw = flipped_ ? r : 7 - r;
            return QPointF(ox + c * cell + cell * 0.5, oy + rw * cell + cell * 0.5);
        };
        auto drawArrow = [&](const BoardArrow& arrow) {
            if (arrow.from < 0 || arrow.from >= 64 || arrow.to < 0 || arrow.to >= 64 || arrow.from == arrow.to) return;
            const QPointF a = squareCenter(arrow.from);
            const QPointF b = squareCenter(arrow.to);
            const double dx = b.x() - a.x();
            const double dy = b.y() - a.y();
            const double len = std::hypot(dx, dy);
            if (len < 4.0) return;
            const double ux = dx / len;
            const double uy = dy / len;
            const double px = -uy;
            const double py = ux;
            const double headLen = cell * 0.36 * arrow.widthScale;
            const double headHalfW = cell * 0.24 * arrow.widthScale;
            const double shaftW = std::max(4.0, cell * 0.14 * arrow.widthScale);
            const QPointF shaftEnd(b.x() - ux * headLen * 0.82, b.y() - uy * headLen * 0.82);

            p.save();
            p.setPen(QPen(arrow.color, shaftW, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, shaftEnd);
            QPolygonF head;
            head << b
                 << QPointF(b.x() - ux * headLen + px * headHalfW, b.y() - uy * headLen + py * headHalfW)
                 << QPointF(b.x() - ux * headLen - px * headHalfW, b.y() - uy * headLen - py * headHalfW);
            p.setPen(Qt::NoPen);
            p.setBrush(arrow.color);
            p.drawPolygon(head);
            p.restore();
        };
        for (const auto& arrow : engineArrows_) drawArrow(arrow);
        for (const auto& arrow : userArrows_) drawArrow(arrow);
        if (moveQualityBadge_ && moveQualityBadge_->square >= 0 && moveQualityBadge_->square < 64 && !moveQualityBadge_->glyph.isEmpty()) {
            const int f = moveQualityBadge_->square % 8;
            const int r = moveQualityBadge_->square / 8;
            const int c = flipped_ ? 7 - f : f;
            const int rw = flipped_ ? r : 7 - r;
            const double badgeR = std::max(9.0, cell * 0.20);
            const QPointF center(ox + (c + 1) * cell - badgeR * 0.95, oy + rw * cell + badgeR * 0.95);
            p.save();
            p.setBrush(moveQualityBadge_->color);
            p.setPen(QPen(Qt::white, std::max(1.5, badgeR * 0.16)));
            p.drawEllipse(center, badgeR, badgeR);
            QFont bf = p.font();
            bf.setPixelSize(std::max(9, static_cast<int>(badgeR * 1.15)));
            bf.setBold(true);
            p.setFont(bf);
            p.setPen(Qt::white);
            p.drawText(QRectF(center.x() - badgeR, center.y() - badgeR, badgeR * 2, badgeR * 2), Qt::AlignCenter, moveQualityBadge_->glyph);
            p.restore();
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
        const auto squareAtPoint = [&](const QPointF& pt) -> int {
            const QRect square = boardRect();
            const int cell = square.width() / 8;
            if (cell <= 0) return -1;
            const int x = static_cast<int>(pt.x()) - square.x();
            const int y = static_cast<int>(pt.y()) - square.y();
            if (x < 0 || y < 0 || x >= cell * 8 || y >= cell * 8) return -1;
            const int col = x / cell, row = y / cell;
            return (flipped_ ? row : 7 - row) * 8 + (flipped_ ? 7 - col : col);
        };
        if (event->button() == Qt::RightButton) {
            rightDragFromSq_ = squareAtPoint(event->position());
            rightDragModifiers_ = event->modifiers();
            return;
        }
        if (!humanInputAllowed_) return;
        if (event->button() != Qt::LeftButton) return;
        clearUserAnnotations();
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
        if (event->button() == Qt::RightButton && rightDragFromSq_ >= 0) {
            const QRect square = boardRect();
            const int cell = square.width() / 8;
            const int fromSq = rightDragFromSq_;
            rightDragFromSq_ = -1;
            if (cell <= 0) return;
            const int x = static_cast<int>(event->position().x()) - square.x();
            const int y = static_cast<int>(event->position().y()) - square.y();
            if (x < 0 || y < 0 || x >= cell * 8 || y >= cell * 8) return;
            const int col = x / cell, row = y / cell;
            const int toSq = (flipped_ ? row : 7 - row) * 8 + (flipped_ ? 7 - col : col);
            QColor colArrow(21, 128, 61, 195);
            QColor colSq(21, 128, 61, 125);
            if (rightDragModifiers_ & Qt::ShiftModifier) {
                colArrow = QColor(220, 38, 38, 195);
                colSq = QColor(220, 38, 38, 125);
            } else if (rightDragModifiers_ & Qt::AltModifier) {
                colArrow = QColor(234, 179, 8, 205);
                colSq = QColor(234, 179, 8, 130);
            } else if (rightDragModifiers_ & Qt::ControlModifier) {
                colArrow = QColor(37, 99, 235, 195);
                colSq = QColor(37, 99, 235, 125);
            }
            if (fromSq == toSq) {
                const auto it = std::find_if(userHighlights_.begin(), userHighlights_.end(),
                                             [toSq](const SquareHighlight& h) { return h.square == toSq; });
                if (it != userHighlights_.end()) userHighlights_.erase(it);
                else userHighlights_.push_back(SquareHighlight{toSq, colSq});
            } else {
                const auto it = std::find_if(userArrows_.begin(), userArrows_.end(),
                                             [fromSq, toSq](const BoardArrow& a) { return a.from == fromSq && a.to == toSq; });
                if (it != userArrows_.end()) userArrows_.erase(it);
                else userArrows_.push_back(BoardArrow{fromSq, toSq, colArrow, 1.0});
            }
            update();
            return;
        }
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
    std::vector<BoardArrow> engineArrows_;
    std::vector<BoardArrow> userArrows_;
    std::vector<SquareHighlight> userHighlights_;
    std::optional<MoveQualityBadge> moveQualityBadge_;
    int rightDragFromSq_ = -1;
    Qt::KeyboardModifiers rightDragModifiers_ = Qt::NoModifier;
    int maxBoardSide_ = 0;
};
