#include "ui/board/board.h"
#include <QtTest>
#include <QTranslator>
class BoardTests : public QObject {
    Q_OBJECT
private slots:
    void svgResources() {
        for (auto color : {"w", "b"}) for (auto piece : {"K", "Q", "R", "B", "N", "P"}) {
            QSvgRenderer renderer(QString(":/zelyrachess/pieces/%1%2.svg").arg(color,piece));
            QVERIFY2(renderer.isValid(), "Invalid or missing SVG chess piece");
            QImage image(100,100,QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent);
            QPainter painter(&image); renderer.render(&painter); painter.end();
            int pixels=0;
            for (int y=0;y<image.height();++y) for (int x=0;x<image.width();++x) if (qAlpha(image.pixel(x,y))) ++pixels;
            QVERIFY2(pixels>100, "SVG did not render visible pixels");
        }
    }
    void germanTranslation() {
        QTranslator translator;
        QVERIFY(translator.load(QCoreApplication::applicationDirPath()+"/translations/zelyrachess_de.qm"));
        QCoreApplication::installTranslator(&translator);
        QCOMPARE(QObject::tr("Game"), QString::fromUtf8("Partie"));
        QMainWindow window; auto* board=new Board(&window); window.setCentralWidget(board); board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(), QString::fromUtf8("Weiß am Zug"));
        QCoreApplication::removeTranslator(&translator);
    }
    void movesAndHistory() {
        QMainWindow window;
        auto* board = new Board(&window);
        window.setCentralWidget(board);
        window.resize(640, 680);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        board->refresh();
        QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        int cell = std::min(board->width(),board->height())/8;
        int ox=(board->width()-cell*8)/2, oy=(board->height()-cell*8)/2;
        auto click=[&](int f,int r) { QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier, QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2)); };
        click(4,1); click(4,3); // e2-e4
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        click(4,1); click(4,2); // empty source, no move
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        board->undo(); QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        board->redo(); QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        board->reset(); QCOMPARE(window.statusBar()->currentMessage(), QString("White to move"));
        auto square=[&](int f,int r) { return QPoint(ox+f*cell+cell/2,oy+(7-r)*cell+cell/2); };
        QTest::mousePress(board, Qt::LeftButton, Qt::NoModifier, square(4,1));
        QTest::mouseMove(board, square(4,3));
        QTest::mouseRelease(board, Qt::LeftButton, Qt::NoModifier, square(4,3));
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
        board->reset(); board->setFocus();
        QTest::keyClick(board, Qt::Key_Space);
        QTest::keyClick(board, Qt::Key_Up); QTest::keyClick(board, Qt::Key_Up);
        QTest::keyClick(board, Qt::Key_Space);
        QCOMPARE(window.statusBar()->currentMessage(), QString("Black to move"));
    }
};
QTEST_MAIN(BoardTests)
#include "board_tests.moc"
