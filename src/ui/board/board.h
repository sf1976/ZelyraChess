#pragma once
#include "core/game/game.h"
#include "core/notation/san.h"
#include <QAction>
#include <QApplication>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QStatusBar>
#include <QSvgRenderer>
#include <map>
#include <memory>
#include <cctype>
#include <QWidget>
#include <algorithm>
#include <vector>
using namespace zelyrachess::chess;
using zelyrachess::game::Game;
using zelyrachess::game::Outcome;
using zelyrachess::game::DrawClaim;

class Board : public QWidget {
public:
    explicit Board(QWidget* parent = nullptr) : QWidget(parent), game_(*Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")) {
        setMinimumSize(320, 320);
        setFocusPolicy(Qt::StrongFocus);
        for (char piece : std::string_view("KQRBNPkqrbnp")) {
            const bool isWhite=piece>='A' && piece<='Z';
            const char type=static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            auto path=QString(":/zelyrachess/pieces/%1%2.svg").arg(isWhite ? "w" : "b", QChar::fromLatin1(type));
            pieces_.emplace(piece,std::make_unique<QSvgRenderer>(path));
        }
    }
    void undo() { if (game_.undo()) { selected_ = -1; refresh(); } }
    void redo() { if (game_.redo()) { selected_ = -1; refresh(); } }
    void reset() { game_.reset(); selected_ = -1; refresh(); }
    void flip() { flipped_ = !flipped_; update(); }
    void claimDraw() {
        struct Choice { DrawClaim claim; std::optional<Move> intended; };
        std::vector<Choice> choices;
        QStringList labels;
        for (auto claim : {DrawClaim::Threefold,DrawClaim::FiftyMove}) {
            QString reason=claim==DrawClaim::Threefold ? tr("Threefold repetition") : tr("50-move rule");
            if (game_.canClaim(claim)) { choices.push_back({claim,std::nullopt}); labels << reason; }
            for (auto move : game_.position().legalMoves()) {
                if (!game_.canClaim(claim,move)) continue;
                auto san=zelyrachess::notation::formatSan(game_.position(),move);
                if (san) { choices.push_back({claim,move}); labels << tr("%1 — intended move %2").arg(reason,QString::fromStdString(*san)); }
            }
        }
        if (choices.empty()) { QMessageBox::information(this,tr("Claim draw"),tr("No valid draw claim is available.")); return; }
        bool ok=false;
        auto selected=QInputDialog::getItem(this,tr("Claim draw"),tr("Choose the claim:"),labels,0,false,&ok);
        if (!ok) return;
        int index=labels.indexOf(selected);
        if (index>=0 && game_.claimDraw(choices[static_cast<std::size_t>(index)].claim,choices[static_cast<std::size_t>(index)].intended)) {
            selected_=-1; refresh();
        }
    }
    void refresh() {
        auto state=game_.status(); QString message;
        switch (state.outcome) {
        case Outcome::Checkmate: message=tr("Checkmate"); break;
        case Outcome::Stalemate: message=tr("Stalemate"); break;
        case Outcome::SeventyFiveMove: message=tr("Draw: 75-move rule"); break;
        case Outcome::FivefoldRepetition: message=tr("Draw: fivefold repetition"); break;
        case Outcome::ClaimedThreefold: message=tr("Draw claimed: threefold repetition"); break;
        case Outcome::ClaimedFiftyMove: message=tr("Draw claimed: 50-move rule"); break;
        case Outcome::InsufficientMaterial: message=tr("Draw: insufficient material"); break;
        case Outcome::Ongoing:
            message=game_.position().sideToMove()=='w' ? tr("White to move") : tr("Black to move");
            if (game_.position().inCheck(game_.position().sideToMove())) message+=tr(" — check");
            if (state.claimFiftyMove || state.claimThreefold) message+=tr(" — draw may be claimed");
            break;
        }
        if (auto* main=qobject_cast<QMainWindow*>(window())) main->statusBar()->showMessage(message);
        update();
    }
    void dark(bool enabled) { dark_ = enabled; update(); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        int size = std::min(width(), height()), cell = size / 8;
        int ox = (width()-cell*8)/2, oy = (height()-cell*8)/2;
        const auto& position = game_.position(); auto legal = position.legalMoves();
        for (int row = 0; row < 8; ++row) for (int col = 0; col < 8; ++col) {
            int file = flipped_ ? 7-col : col, rank = flipped_ ? row : 7-row, sq = rank*8+file;
            QRect rect(ox+col*cell, oy+row*cell, cell, cell);
            QColor light = dark_ ? QColor("#a4a8a4") : QColor("#eee1c6");
            QColor dark = dark_ ? QColor("#4d625d") : QColor("#779077");
            p.fillRect(rect, (file+rank)%2 ? light : dark);
            if (sq == selected_) p.fillRect(rect, QColor(246, 202, 71, 150));
            if (hasFocus() && sq == keyboardSquare_) { p.setPen(QPen(QColor("#1c5bba"),3)); p.setBrush(Qt::NoBrush); p.drawRect(rect.adjusted(2,2,-2,-2)); }
            if (selected_ >= 0 && std::any_of(legal.begin(),legal.end(),[&](Move m){return m.from==selected_ && m.to==sq;})) {
                p.setPen(Qt::NoPen); p.setBrush(QColor(30, 60, 42, 110)); p.drawEllipse(rect.center(),cell/8,cell/8);
            }
            char piece = position.at(file,rank);
            const auto renderer=pieces_.find(piece);
            if (renderer!=pieces_.end()) renderer->second->render(&p,QRectF(rect).adjusted(cell*0.04,cell*0.04,-cell*0.04,-cell*0.04));
        }
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        dragStart_ = event->position().toPoint();
        dragEnabled_ = true;
        int cell = std::min(width(),height())/8, ox=(width()-cell*8)/2, oy=(height()-cell*8)/2;
        int x=static_cast<int>(event->position().x())-ox, y=static_cast<int>(event->position().y())-oy;
        if (x<0 || y<0 || x>=cell*8 || y>=cell*8) return;
        int col=x/cell, row=y/cell, sq=(flipped_ ? row : 7-row)*8+(flipped_ ? 7-col : col);
        auto moves = game_.position().legalMoves();
        std::vector<Move> candidates;
        for (auto m : moves) if (m.from == selected_ && m.to == sq) candidates.push_back(m);
        if (!candidates.empty()) {
            Move chosen = candidates.front();
            if (candidates.size() > 1) {
                const QStringList choices{tr("Queen"),tr("Rook"),tr("Bishop"),tr("Knight")};
                bool ok = false; auto choice=QInputDialog::getItem(this,tr("Promotion"),tr("Promote to:"),choices,0,false,&ok);
                if (!ok) return;
                chosen.promotion = "qrbn"[choices.indexOf(choice)];
            }
            game_.play(chosen);
            selected_=-1;
        } else {
            selected_ = std::any_of(moves.begin(),moves.end(),[&](Move m){return m.from==sq;}) ? sq : -1;
        }
        refresh();
    }
    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button()!=Qt::LeftButton || !dragEnabled_) return;
        dragEnabled_=false;
        if ((event->position().toPoint()-dragStart_).manhattanLength()<QApplication::startDragDistance()) return;
        QMouseEvent click(QEvent::MouseButtonPress,event->position(),event->globalPosition(),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        mousePressEvent(&click);
        dragEnabled_=false;
    }
    void keyPressEvent(QKeyEvent* event) override {
        int file=keyboardSquare_%8, rank=keyboardSquare_/8;
        int direction=flipped_ ? -1 : 1;
        switch (event->key()) {
        case Qt::Key_Left: file=std::clamp(file-direction,0,7); break;
        case Qt::Key_Right: file=std::clamp(file+direction,0,7); break;
        case Qt::Key_Up: rank=std::clamp(rank+direction,0,7); break;
        case Qt::Key_Down: rank=std::clamp(rank-direction,0,7); break;
        case Qt::Key_Space: case Qt::Key_Return: case Qt::Key_Enter: {
            int cell=std::min(width(),height())/8, ox=(width()-cell*8)/2, oy=(height()-cell*8)/2;
            int col=flipped_ ? 7-file : file, row=flipped_ ? rank : 7-rank;
            QPointF point(ox+col*cell+cell/2,oy+row*cell+cell/2);
            QMouseEvent click(QEvent::MouseButtonPress,point,mapToGlobal(point.toPoint()),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            mousePressEvent(&click); dragEnabled_=false; return;
        }
        default: QWidget::keyPressEvent(event); return;
        }
        keyboardSquare_=rank*8+file;
        update();
    }
private:
    Game game_;
    std::map<char, std::unique_ptr<QSvgRenderer>> pieces_;
    int selected_ = -1;
    int keyboardSquare_ = 12;
    QPoint dragStart_;
    bool dragEnabled_ = false;
    bool flipped_ = false, dark_ = false;
};

