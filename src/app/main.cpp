#include "ui/board/board.h"
#include <QLocale>
#include <QTranslator>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTranslator translator;
    if (QLocale::system().language() == QLocale::German &&
        translator.load(QCoreApplication::applicationDirPath() + "/translations/zelyrachess_de.qm"))
        app.installTranslator(&translator);
    QMainWindow window; window.setWindowTitle(QObject::tr("ZelyraChess"));
    auto* board = new Board(&window); window.setCentralWidget(board);
    auto* game = window.menuBar()->addMenu(QObject::tr("Game"));
    auto* newGame=game->addAction(QObject::tr("New game")); QObject::connect(newGame,&QAction::triggered,board,&Board::reset);
    auto* undo=game->addAction(QObject::tr("Undo")); undo->setShortcut(QKeySequence::Undo); QObject::connect(undo,&QAction::triggered,board,&Board::undo);
    auto* redo=game->addAction(QObject::tr("Redo")); redo->setShortcut(QKeySequence::Redo); QObject::connect(redo,&QAction::triggered,board,&Board::redo);
    auto* claim=game->addAction(QObject::tr("Claim draw")); QObject::connect(claim,&QAction::triggered,board,&Board::claimDraw);
    auto* view=window.menuBar()->addMenu(QObject::tr("View"));
    auto* flip=view->addAction(QObject::tr("Flip board")); QObject::connect(flip,&QAction::triggered,board,&Board::flip);
    auto* dark=view->addAction(QObject::tr("Dark board")); dark->setCheckable(true); QObject::connect(dark,&QAction::toggled,board,&Board::dark);
    board->refresh();
    window.resize(800, 800); window.show(); return app.exec();
}
