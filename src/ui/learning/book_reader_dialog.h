#pragma once

#include "core/game/game.h"
#include "core/notation/pgn.h"
#include "learning/book_library.h"
#include "learning/book_reader_store.h"
#include "ui/board/board.h"
#include "ui/widgets/dialog_window.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEventLoop>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>

namespace zelyrachess::ui {

// 1.5.1.1, 1.5.1.2, 1.5.1.3 & 1.5.1.7: Comfortable offline Book Reader with scalable
// typography, TOC, full-text search, reading progress, separate bookmarks/private notes,
// coupled interactive chessboard for chapter FENs/PGNs, and explicit transfer to analysis/training.
class BookReaderDialog final : public QDialog {
public:
    BookReaderDialog(learning::BookDocument book,
                     learning::BookReaderStore& readerStore,
                     std::function<void(const QString& fen)> onAnalyzePosition = {},
                     QWidget* parent = nullptr)
        : QDialog(parent), book_(std::move(book)), readerStore_(readerStore),
          onAnalyzePosition_(std::move(onAnalyzePosition)) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("bookReaderDialog"));
        setWindowTitle(QObject::tr("Book Reader — %1").arg(book_.metadata.title));
        setAccessibleName(QObject::tr("Interactive Chess Book Reader"));
        resize(1220, 740);

        const auto prog = readerStore_.readingProgress(book_.metadata.id);
        fontPointSize_ = prog.fontPointSize;

        auto* root = new QVBoxLayout(this);

        // Top toolbar: search, typography scale, chapter navigation, progress
        auto* topBar = new QHBoxLayout();
        searchEdit_ = new QLineEdit(this);
        searchEdit_->setObjectName(QStringLiteral("bookSearchEdit"));
        searchEdit_->setPlaceholderText(QObject::tr("Full-text search in book…"));
        auto* searchBtn = new QPushButton(QObject::tr("Search"), this);
        searchBtn->setObjectName(QStringLiteral("bookSearchButton"));

        auto* fontDecBtn = new QPushButton(QStringLiteral("A−"), this);
        fontDecBtn->setObjectName(QStringLiteral("bookFontSmallerButton"));
        auto* fontIncBtn = new QPushButton(QStringLiteral("A+"), this);
        fontIncBtn->setObjectName(QStringLiteral("bookFontLargerButton"));

        prevBtn_ = new QPushButton(QObject::tr("Previous"), this);
        prevBtn_->setObjectName(QStringLiteral("bookPrevChapterButton"));
        nextBtn_ = new QPushButton(QObject::tr("Next"), this);
        nextBtn_->setObjectName(QStringLiteral("bookNextChapterButton"));
        auto* wikiBtn = new QPushButton(QObject::tr("Load Wikipedia info"), this);
        wikiBtn->setObjectName(QStringLiteral("bookWikipediaButton"));
        wikiBtn->setToolTip(QObject::tr("Opt-in: fetch background article summary from Wikipedia (DE/EN) for this chess topic"));

        progressBar_ = new QProgressBar(this);
        progressBar_->setObjectName(QStringLiteral("bookReadingProgressBar"));
        progressBar_->setRange(0, 100);

        topBar->addWidget(searchEdit_, 1);
        topBar->addWidget(searchBtn);
        topBar->addWidget(fontDecBtn);
        topBar->addWidget(fontIncBtn);
        topBar->addWidget(prevBtn_);
        topBar->addWidget(nextBtn_);
        topBar->addWidget(wikiBtn);
        topBar->addWidget(progressBar_);
        root->addLayout(topBar);

        auto* splitter = new QSplitter(Qt::Horizontal, this);

        // Left: TOC & Search hits
        tocList_ = new QListWidget(splitter);
        tocList_->setObjectName(QStringLiteral("bookTocList"));
        tocList_->setMinimumWidth(220);

        // Center: Comfortable reading pane + separate bookmarks & private notes
        auto* centerPane = new QWidget(splitter);
        auto* centerLayout = new QVBoxLayout(centerPane);
        textView_ = new QTextBrowser(centerPane);
        textView_->setObjectName(QStringLiteral("bookReaderTextView"));
        textView_->setOpenExternalLinks(true);
        centerLayout->addWidget(textView_, 1);

        bookmarkCheck_ = new QCheckBox(QObject::tr("Bookmark this chapter"), centerPane);
        bookmarkCheck_->setObjectName(QStringLiteral("bookBookmarkCheck"));
        centerLayout->addWidget(bookmarkCheck_);

        privateNoteEdit_ = new QPlainTextEdit(centerPane);
        privateNoteEdit_->setObjectName(QStringLiteral("bookPrivateNoteEdit"));
        privateNoteEdit_->setPlaceholderText(QObject::tr("Private notes (stored separately from book source)…"));
        privateNoteEdit_->setMaximumHeight(90);
        centerLayout->addWidget(privateNoteEdit_);

        auto* noteRow = new QHBoxLayout();
        auto* saveNoteBtn = new QPushButton(QObject::tr("Save bookmark & private note"), centerPane);
        saveNoteBtn->setObjectName(QStringLiteral("bookSaveNoteButton"));
        statusLabel_ = new QLabel(centerPane);
        statusLabel_->setObjectName(QStringLiteral("bookReaderStatusLabel"));
        noteRow->addWidget(saveNoteBtn);
        noteRow->addWidget(statusLabel_, 1);
        centerLayout->addLayout(noteRow);

        // Right: Coupled interactive chessboard + variation replay + analyze/training transfer
        auto* boardPane = new QWidget(splitter);
        auto* boardLayout = new QVBoxLayout(boardPane);
        positionCombo_ = new QComboBox(boardPane);
        positionCombo_->setObjectName(QStringLiteral("bookPositionCombo"));
        boardLayout->addWidget(positionCombo_);

        board_ = new Board(boardPane);
        board_->setObjectName(QStringLiteral("bookReaderBoard"));
        board_->setMinimumSize(320, 320);
        boardLayout->addWidget(board_, 1);

        auto* stepRow = new QHBoxLayout();
        auto* stepStartBtn = new QPushButton(QStringLiteral("|◀"), boardPane);
        stepStartBtn->setObjectName(QStringLiteral("bookStepStartButton"));
        auto* stepBackBtn = new QPushButton(QStringLiteral("◀"), boardPane);
        stepBackBtn->setObjectName(QStringLiteral("bookStepBackButton"));
        plyLabel_ = new QLabel(QStringLiteral("0 / 0"), boardPane);
        plyLabel_->setAlignment(Qt::AlignCenter);
        plyLabel_->setMinimumWidth(52);
        auto* stepFwdBtn = new QPushButton(QStringLiteral("▶"), boardPane);
        stepFwdBtn->setObjectName(QStringLiteral("bookStepForwardButton"));
        auto* stepEndBtn = new QPushButton(QStringLiteral("▶|"), boardPane);
        stepEndBtn->setObjectName(QStringLiteral("bookStepEndButton"));
        auto* analyzeBtn = new QPushButton(QObject::tr("Analyze on main board"), boardPane);
        analyzeBtn->setObjectName(QStringLiteral("bookAnalyzePositionButton"));
        auto* adoptBtn = new QPushButton(QObject::tr("Adopt into training"), boardPane);
        adoptBtn->setObjectName(QStringLiteral("bookAdoptTrainingButton"));
        stepRow->addWidget(stepStartBtn);
        stepRow->addWidget(stepBackBtn);
        stepRow->addWidget(plyLabel_);
        stepRow->addWidget(stepFwdBtn);
        stepRow->addWidget(stepEndBtn);
        stepRow->addWidget(analyzeBtn);
        stepRow->addWidget(adoptBtn);
        boardLayout->addLayout(stepRow);

        splitter->addWidget(tocList_);
        splitter->addWidget(centerPane);
        splitter->addWidget(boardPane);
        splitter->setStretchFactor(0, 1);
        splitter->setStretchFactor(1, 2);
        splitter->setStretchFactor(2, 2);
        root->addWidget(splitter, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
        root->addWidget(buttons);

        QObject::connect(tocList_, &QListWidget::currentRowChanged, this, [this](int row) {
            if (row >= 0 && static_cast<std::size_t>(row) < displayedChapterIndices_.size()) {
                openChapter(displayedChapterIndices_[static_cast<std::size_t>(row)]);
            }
        });
        QObject::connect(searchBtn, &QPushButton::clicked, this, [this] { runFullTextSearch(); });
        QObject::connect(searchEdit_, &QLineEdit::returnPressed, this, [this] { runFullTextSearch(); });
        QObject::connect(fontDecBtn, &QPushButton::clicked, this, [this] {
            fontPointSize_ = std::max(9, fontPointSize_ - 1);
            renderActiveChapter();
            persistProgress();
        });
        QObject::connect(fontIncBtn, &QPushButton::clicked, this, [this] {
            fontPointSize_ = std::min(28, fontPointSize_ + 1);
            renderActiveChapter();
            persistProgress();
        });
        QObject::connect(prevBtn_, &QPushButton::clicked, this, [this] {
            if (activeChapterIdx_ > 0) openChapter(activeChapterIdx_ - 1);
        });
        QObject::connect(nextBtn_, &QPushButton::clicked, this, [this] {
            if (activeChapterIdx_ + 1 < book_.chapters.size()) openChapter(activeChapterIdx_ + 1);
        });
        QObject::connect(saveNoteBtn, &QPushButton::clicked, this, [this] {
            if (activeChapterIdx_ >= book_.chapters.size()) return;
            const auto& ch = book_.chapters[activeChapterIdx_];
            if (readerStore_.saveAnnotation(book_.metadata.id, ch.id, bookmarkCheck_->isChecked(), privateNoteEdit_->toPlainText())) {
                statusLabel_->setText(QObject::tr("Bookmark & private note saved separately."));
            }
        });
        QObject::connect(positionCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            loadSelectedPositionOrPgn(idx);
        });
        QObject::connect(wikiBtn, &QPushButton::clicked, this, [this] { fetchWikipediaSummary(); });
        QObject::connect(stepStartBtn, &QPushButton::clicked, this, [this] { jumpCoupledGame(0); });
        QObject::connect(stepBackBtn, &QPushButton::clicked, this, [this] { stepCoupledGame(-1); });
        QObject::connect(stepFwdBtn, &QPushButton::clicked, this, [this] { stepCoupledGame(1); });
        QObject::connect(stepEndBtn, &QPushButton::clicked, this, [this] {
            if (!coupledPositions_.empty()) jumpCoupledGame(static_cast<int>(coupledPositions_.size()) - 1);
        });
        QObject::connect(analyzeBtn, &QPushButton::clicked, this, [this] {
            if (onAnalyzePosition_) {
                onAnalyzePosition_(QString::fromStdString(board_->currentPosition().toFen()));
            }
        });
        QObject::connect(adoptBtn, &QPushButton::clicked, this, [this] {
            if (activeChapterIdx_ >= book_.chapters.size()) return;
            const auto& ch = book_.chapters[activeChapterIdx_];
            const auto fen = QString::fromStdString(board_->currentPosition().toFen());
            QString err;
            if (readerStore_.adoptPositionToTraining(book_.metadata, ch.title, fen, {}, &err)) {
                statusLabel_->setText(QObject::tr("Position adopted into local training (%1 total).")
                    .arg(static_cast<qulonglong>(readerStore_.adoptedTrainingExercises().size())));
            } else {
                statusLabel_->setText(QObject::tr("Could not adopt position: %1").arg(err));
            }
        });

        populateFullToc();
        if (!book_.chapters.empty()) {
            const std::size_t initialIdx = std::min<std::size_t>(
                static_cast<std::size_t>(prog.lastChapterIndex), book_.chapters.size() - 1);
            openChapter(initialIdx);
        }
    }

private:
    void populateFullToc() {
        tocList_->clear();
        displayedChapterIndices_.clear();
        for (std::size_t i = 0; i < book_.chapters.size(); ++i) {
            tocList_->addItem(book_.chapters[i].title);
            displayedChapterIndices_.push_back(i);
        }
    }

    void runFullTextSearch() {
        const auto q = searchEdit_->text().trimmed();
        if (q.isEmpty()) {
            populateFullToc();
            statusLabel_->clear();
            return;
        }
        const auto hits = learning::BookReaderStore::searchFullText(book_, q);
        tocList_->clear();
        displayedChapterIndices_.clear();
        for (const auto& h : hits) {
            tocList_->addItem(QStringLiteral("%1 — %2").arg(h.chapterTitle, h.snippet.left(48)));
            displayedChapterIndices_.push_back(h.chapterIndex);
        }
        statusLabel_->setText(QObject::tr("Full-text search: %1 matching chapter(s).").arg(static_cast<qulonglong>(hits.size())));
    }

    void openChapter(std::size_t idx) {
        if (idx >= book_.chapters.size()) return;
        activeChapterIdx_ = idx;
        renderActiveChapter();
        persistProgress();

        const auto& ch = book_.chapters[idx];
        const auto ann = readerStore_.lookupAnnotation(book_.metadata.id, ch.id);
        bookmarkCheck_->setChecked(ann && ann->bookmarked);
        privateNoteEdit_->setPlainText(ann ? ann->privateNote : QString());

        positionCombo_->blockSignals(true);
        positionCombo_->clear();
        chapterEntries_.clear();
        // Put playable PGN games/variations FIRST so ◀ / ▶ immediately step through moves!
        for (int i = 0; i < ch.extractedPgns.size(); ++i) {
            chapterEntries_.push_back({true, ch.extractedPgns[i]});
            positionCombo_->addItem(QObject::tr("Game / Variation PGN #%1").arg(i + 1));
        }
        for (int i = 0; i < ch.extractedFens.size(); ++i) {
            chapterEntries_.push_back({false, ch.extractedFens[i]});
            positionCombo_->addItem(QObject::tr("Diagram FEN #%1").arg(i + 1));
        }
        if (chapterEntries_.empty()) {
            chapterEntries_.push_back({false, QStringLiteral("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")});
            positionCombo_->addItem(QObject::tr("Starting position"));
        }
        positionCombo_->blockSignals(false);
        loadSelectedPositionOrPgn(0);
    }

    void renderActiveChapter() {
        if (activeChapterIdx_ >= book_.chapters.size()) return;
        const auto& ch = book_.chapters[activeChapterIdx_];
        const QString textColor = textView_->palette().color(QPalette::Text).name();
        const QString escapedBody = ch.contentText.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"));
        QString wikiBlock;
        if (!wikipediaHtml_.isEmpty()) {
            wikiBlock = QStringLiteral(
                "<hr style=\"border:0;border-top:1px solid rgba(128,128,128,0.35);margin:18px 0;\">"
                "<div style=\"padding:10px 12px;border-radius:8px;background:rgba(15,118,110,0.12);\">%1</div>")
                .arg(wikipediaHtml_);
        }
        const QString html = QStringLiteral(
            "<html><body style=\"font-family:sans-serif;font-size:%1pt;line-height:1.65;max-width:72ch;margin:14px auto;color:%4;\">"
            "<h2 style=\"margin-top:0;color:%4;\">%2</h2><p>%3</p>%5</body></html>")
            .arg(fontPointSize_)
            .arg(ch.title.toHtmlEscaped(), escapedBody, textColor, wikiBlock);
        textView_->setHtml(html);
        prevBtn_->setEnabled(activeChapterIdx_ > 0);
        nextBtn_->setEnabled(activeChapterIdx_ + 1 < book_.chapters.size());
    }

    void persistProgress() {
        if (activeChapterIdx_ >= book_.chapters.size()) return;
        (void)readerStore_.updateReadingProgress(
            book_.metadata.id, static_cast<int>(activeChapterIdx_),
            book_.chapters[activeChapterIdx_].id, fontPointSize_);
        const auto prog = readerStore_.readingProgress(book_.metadata.id);
        const int pct = prog.completionPercent(book_.chapters.size());
        progressBar_->setValue(pct);
        progressBar_->setFormat(QObject::tr("Progress: %1%").arg(pct));
    }

    void loadSelectedPositionOrPgn(int idx) {
        if (idx < 0 || static_cast<std::size_t>(idx) >= chapterEntries_.size()) return;
        const auto& [isPgn, payload] = chapterEntries_[static_cast<std::size_t>(idx)];
        const auto startPos = chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        if (!startPos) return;
        coupledPositions_.clear();
        if (isPgn) {
            const auto parsed = notation::parsePgn(payload.toStdString());
            chess::Position cur = parsed.game ? parsed.game->initialPosition : *startPos;
            coupledPositions_.push_back(cur);
            if (parsed.game) {
                for (const auto& ply : parsed.game->mainline.plies) {
                    if (const auto next = cur.played(ply.move)) {
                        cur = *next;
                        coupledPositions_.push_back(cur);
                    } else {
                        break;
                    }
                }
            }
            coupledPly_ = 0;
            board_->loadPosition(coupledPositions_.front());
        } else {
            const auto pos = chess::Position::fromFen(payload.toStdString()).value_or(*startPos);
            coupledPositions_.push_back(pos);
            coupledPly_ = 0;
            board_->loadPosition(pos);
        }
        updatePlyLabel();
    }

    void jumpCoupledGame(int targetPly) {
        if (coupledPositions_.empty()) return;
        const int maxPly = static_cast<int>(coupledPositions_.size()) - 1;
        coupledPly_ = std::clamp(targetPly, 0, maxPly);
        board_->loadPosition(coupledPositions_[static_cast<std::size_t>(coupledPly_)]);
        updatePlyLabel();
    }

    void stepCoupledGame(int delta) {
        if (coupledPositions_.size() > 1) {
            jumpCoupledGame(coupledPly_ + delta);
        } else if (board_) {
            if (delta < 0) board_->undo();
            else if (delta > 0) board_->redo();
        }
    }

    void updatePlyLabel() {
        if (!plyLabel_) return;
        const int maxPly = coupledPositions_.empty() ? 0 : static_cast<int>(coupledPositions_.size()) - 1;
        plyLabel_->setText(QStringLiteral("%1 / %2").arg(coupledPly_).arg(maxPly));
    }

    void fetchWikipediaSummary() {
        // Extract clean chess topic from book title (e.g. "C50 – Italian Game (Kompakt-Lehrbuch)" -> "Italian Game")
        QString topic = book_.metadata.title;
        topic.remove(QRegularExpression(QStringLiteral("^[A-E][0-9]{2}\\s*[–\\-:]\\s*")));
        topic.remove(QRegularExpression(QStringLiteral("\\s*\\([^)]*\\)\\s*$")));
        const int colonIdx = topic.indexOf(QLatin1Char(':'));
        if (colonIdx > 4) topic = topic.left(colonIdx).trimmed();
        topic = topic.trimmed();
        if (topic.isEmpty()) topic = QStringLiteral("Schach");

        statusLabel_->setText(QObject::tr("Loading Wikipedia background for \"%1\"…").arg(topic));
        QNetworkAccessManager nam;
        auto fetchJson = [&](const QUrl& url) -> QJsonObject {
            QNetworkRequest req(url);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("ZelyraChess/2.4 (https://zelyra.eu)"));
            QNetworkReply* reply = nam.get(req);
            QEventLoop loop;
            QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
            loop.exec();
            QJsonObject obj;
            if (reply->error() == QNetworkReply::NoError) {
                const auto doc = QJsonDocument::fromJson(reply->readAll());
                if (doc.isObject()) obj = doc.object();
            }
            reply->deleteLater();
            return obj;
        };

        auto queryWiki = [&](const QString& lang, const QString& query) -> bool {
            QUrl searchUrl(QStringLiteral("https://%1.wikipedia.org/w/api.php").arg(lang));
            QUrlQuery q;
            q.addQueryItem(QStringLiteral("action"), QStringLiteral("query"));
            q.addQueryItem(QStringLiteral("list"), QStringLiteral("search"));
            q.addQueryItem(QStringLiteral("srsearch"), query);
            q.addQueryItem(QStringLiteral("srlimit"), QStringLiteral("1"));
            q.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
            searchUrl.setQuery(q);
            const auto sObj = fetchJson(searchUrl);
            const auto hits = sObj.value(QStringLiteral("query")).toObject().value(QStringLiteral("search")).toArray();
            if (hits.isEmpty()) return false;
            const QString pageTitle = hits.first().toObject().value(QStringLiteral("title")).toString();
            if (pageTitle.isEmpty()) return false;

            QUrl extractUrl(QStringLiteral("https://%1.wikipedia.org/w/api.php").arg(lang));
            QUrlQuery eq;
            eq.addQueryItem(QStringLiteral("action"), QStringLiteral("query"));
            eq.addQueryItem(QStringLiteral("prop"), QStringLiteral("extracts|info"));
            eq.addQueryItem(QStringLiteral("exintro"), QStringLiteral("1"));
            eq.addQueryItem(QStringLiteral("explaintext"), QStringLiteral("1"));
            eq.addQueryItem(QStringLiteral("inprop"), QStringLiteral("url"));
            eq.addQueryItem(QStringLiteral("titles"), pageTitle);
            eq.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
            extractUrl.setQuery(eq);
            const auto eObj = fetchJson(extractUrl);
            const auto pages = eObj.value(QStringLiteral("query")).toObject().value(QStringLiteral("pages")).toObject();
            if (pages.isEmpty()) return false;
            const auto pageObj = pages.constBegin().value().toObject();
            const QString extract = pageObj.value(QStringLiteral("extract")).toString().trimmed();
            const QString fullUrl = pageObj.value(QStringLiteral("fullurl")).toString();
            if (extract.isEmpty()) return false;

            wikipediaHtml_ = QStringLiteral(
                "<h3 style=\"margin:0 0 6px 0;\">Wikipedia (%1): %2</h3>"
                "<p style=\"margin:0 0 8px 0;\">%3</p>"
                "<p style=\"margin:0;font-size:0.85em;opacity:0.85;\">"
                "<a href=\"%4\">%5 ↗</a> · Lizenz: CC-BY-SA-4.0</p>")
                .arg(lang.toUpper(),
                     pageTitle.toHtmlEscaped(),
                     extract.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br><br>")),
                     fullUrl.toHtmlEscaped(),
                     QObject::tr("Open full Wikipedia article in browser").toHtmlEscaped());
            return true;
        };

        const bool ok = queryWiki(QStringLiteral("de"), topic + QStringLiteral(" Schach"))
                     || queryWiki(QStringLiteral("en"), topic + QStringLiteral(" chess"))
                     || queryWiki(QStringLiteral("de"), topic);
        if (ok) {
            statusLabel_->setText(QObject::tr("Wikipedia background loaded (CC-BY-SA-4.0)."));
            renderActiveChapter();
        } else {
            statusLabel_->setText(QObject::tr("No matching Wikipedia article found for \"%1\".").arg(topic));
        }
    }

    learning::BookDocument book_;
    learning::BookReaderStore& readerStore_;
    std::function<void(const QString& fen)> onAnalyzePosition_;
    int fontPointSize_ = 13;
    std::size_t activeChapterIdx_ = 0;
    std::vector<std::size_t> displayedChapterIndices_;
    std::vector<std::pair<bool, QString>> chapterEntries_;
    std::vector<chess::Position> coupledPositions_;
    int coupledPly_ = 0;
    QString wikipediaHtml_;

    QLineEdit* searchEdit_ = nullptr;
    QPushButton* prevBtn_ = nullptr;
    QPushButton* nextBtn_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QListWidget* tocList_ = nullptr;
    QTextBrowser* textView_ = nullptr;
    QCheckBox* bookmarkCheck_ = nullptr;
    QPlainTextEdit* privateNoteEdit_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QComboBox* positionCombo_ = nullptr;
    QLabel* plyLabel_ = nullptr;
    Board* board_ = nullptr;
};

} // namespace zelyrachess::ui
