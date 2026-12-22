#include "ui/opening/opening_dialog.h"
#include "ui/board/board.h"
#include "ui/widgets/dialog_window.h"

#include "core/notation/san.h"
#include "opening/opening_catalog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QDialogButtonBox>
#include <QFutureWatcher>
#include <QGridLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLocale>
#include <QLineEdit>
#include <QLockFile>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QtConcurrentRun>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <mutex>
#include <tuple>

namespace zelyrachess::ui {
namespace {
constexpr auto bookSetting = "opening/selectedPolyglotBook_v1";
constexpr auto lichessTokenSetting = "opening/lichessToken_v1";
constexpr auto sharedOnlineLichessTokenSetting = "online/lichessToken_v1";
const QStringList tokenAttributes{QStringLiteral("application"), QStringLiteral("ZelyraChess"),
                                  QStringLiteral("service"), QStringLiteral("lichess-opening-explorer")};

QString san(const chess::Position& position, const chess::Move& move) {
    return QString::fromStdString(notation::formatSan(position, move).value_or("?"));
}

QString number(std::uint64_t value) { return QLocale().toString(static_cast<qulonglong>(value)); }

QLabel* textLabel(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}

QTableWidget* table(QWidget* parent, const QStringList& headings, const char* name) {
    auto* view = new QTableWidget(0, headings.size(), parent);
    view->setObjectName(QString::fromLatin1(name));
    view->setHorizontalHeaderLabels(headings);
    view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    view->verticalHeader()->hide();
    view->setAlternatingRowColors(true);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    return view;
}

void row(QTableWidget* view, int index, const QStringList& cells) {
    for (int col = 0; col < cells.size(); ++col) view->setItem(index, col, new QTableWidgetItem(cells[col]));
}

class ResultBar final : public QWidget {
public:
    ResultBar(const opening::OpeningMoveStatistics& stats, const QString& description, QWidget* parent)
        : QWidget(parent), counts_{stats.wins, stats.draws, stats.losses, stats.unknown}, games_(stats.games) {
        setAccessibleName(description);
        setToolTip(description);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        const auto bar = QRectF(rect()).adjusted(3, 5, -3, -5);
        if (!games_ || bar.isEmpty()) return;
        QPainter painter(this);
        const std::array colors{QColor("#26835e"), QColor("#aeb6bf"), QColor("#bd5945"), QColor("#645672")};
        auto x = bar.left();
        for (std::size_t outcome = 0; outcome < counts_.size(); ++outcome) {
            const auto part = bar.width() * static_cast<double>(counts_[outcome]) / static_cast<double>(games_);
            painter.fillRect(QRectF(x, bar.top(), part, bar.height()), colors[outcome]);
            x += part;
        }
    }

private:
    std::array<std::uint64_t, 4> counts_;
    std::uint64_t games_;
};

using Entries = opening::BookEntries;
QString ensureWritableDefaultBook() {
    const auto dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty()) return {};
    const QDir root(dataDirectory);
    if (!root.mkpath(QStringLiteral("openings"))) return {};
    const auto path = root.filePath(QStringLiteral("openings/default-v1.bin"));
    if (QFileInfo(path).isFile()) return path;

    QFile bundled(QStringLiteral(":/zelyrachess/openings/default.bin"));
    if (!bundled.open(QIODevice::ReadOnly)) return {};
    QSaveFile installed(path);
    if (!installed.open(QIODevice::WriteOnly)) return {};
    while (!bundled.atEnd()) {
        const auto block = bundled.read(64 * 1024);
        if (block.isEmpty() && bundled.error() != QFileDevice::NoError) {
            installed.cancelWriting();
            return {};
        }
        if (installed.write(block) != block.size()) {
            installed.cancelWriting();
            return {};
        }
    }
    return installed.commit() ? path : QString{};
}

std::expected<Entries, QString> combine(const Entries& current, Entries extra, const QString& limitMessage) {
    if (current.size() + extra.size() > bookByteLimit / 16) return std::unexpected(limitMessage);
    extra.insert(extra.end(), current.begin(), current.end());
    return opening::compactBook(std::move(extra), false);
}

std::shared_ptr<const opening::OpeningCatalog> sharedEcoCatalog() {
    struct State {
        std::once_flag once;
        std::shared_ptr<const opening::OpeningCatalog> catalog;
    };
    static State state;
    std::call_once(state.once, [] {
        constexpr std::array<const char*, 5> parts{"a", "b", "c", "d", "e"};
        std::vector<std::string> raw;
        raw.reserve(parts.size());
        for (const auto* part : parts) {
            QFile file(QStringLiteral(":/zelyrachess/openings/") + QString::fromLatin1(part) + QStringLiteral(".tsv"));
            if (!file.open(QIODevice::ReadOnly) || file.size() <= 0 || file.size() > 4 * 1024 * 1024) return;
            raw.push_back(file.readAll().toStdString());
        }
        std::vector<std::string_view> sections;
        sections.reserve(raw.size());
        for (const auto& s : raw) sections.push_back(s);
        opening::OpeningCatalogError err;
        if (auto parsed = opening::OpeningCatalog::fromTsvSections(sections, &err)) {
            state.catalog = std::make_shared<opening::OpeningCatalog>(std::move(*parsed));
        }
    });
    return state.catalog;
}

QString formatMoveLine(const game::Game& game) {
    const auto moves = game.allMoves();
    const auto limit = std::min(game.currentIndex(), moves.size());
    if (limit == 0) return {};
    QStringList parts;
    auto pos = game.initialPosition();
    for (std::size_t i = 0; i < limit; ++i) {
        const auto text = san(pos, moves[i]);
        if (pos.sideToMove() == 'w') {
            parts.push_back(QStringLiteral("%1. %2").arg((i / 2) + 1).arg(text));
        } else {
            if (i == 0) parts.push_back(QStringLiteral("1… %1").arg(text));
            else parts.push_back(text);
        }
        if (auto next = pos.played(moves[i])) pos = std::move(*next);
        else break;
    }
    return parts.join(QLatin1Char(' '));
}

QString analyzePositionPrinciples(const chess::Position& pos) {
    int whiteDev = 0, blackDev = 0;
    int whiteCenterPawns = 0, blackCenterPawns = 0;
    int wkFile = -1, wkRank = -1, bkFile = -1, bkRank = -1;
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char p = pos.at(file, rank);
            if (p == 'N' || p == 'B') {
                if (rank > 0) ++whiteDev;
            } else if (p == 'n' || p == 'b') {
                if (rank < 7) ++blackDev;
            } else if (p == 'P' && (file == 3 || file == 4) && (rank == 3 || rank == 4)) {
                ++whiteCenterPawns;
            } else if (p == 'p' && (file == 3 || file == 4) && (rank == 3 || rank == 4)) {
                ++blackCenterPawns;
            } else if (p == 'K') {
                wkFile = file; wkRank = rank;
            } else if (p == 'k') {
                bkFile = file; bkRank = rank;
            }
        }
    }
    const bool whiteCastled = (wkRank == 0 && (wkFile == 6 || wkFile == 2));
    const bool blackCastled = (bkRank == 7 && (bkFile == 6 || bkFile == 2));

    QStringList notes;
    notes.push_back(QObject::tr("Entwicklung (Leichtfiguren): Weiß %1/4 · Schwarz %2/4").arg(whiteDev).arg(blackDev));
    if (whiteCenterPawns > 0 || blackCenterPawns > 0) {
        notes.push_back(QObject::tr("Zentrumsbauern (d4/e4/d5/e5): Weiß %1 · Schwarz %2")
                            .arg(whiteCenterPawns).arg(blackCenterPawns));
    }
    QStringList kingNotes;
    if (whiteCastled) kingNotes.push_back(QObject::tr("Weiß rochiert"));
    if (blackCastled) kingNotes.push_back(QObject::tr("Schwarz rochiert"));
    if (!kingNotes.isEmpty()) {
        notes.push_back(QObject::tr("Königssicherheit: %1").arg(kingNotes.join(QStringLiteral(", "))));
    }
    return notes.join(QStringLiteral("  |  "));
}

QString moveRoleLabel(int index, double probability, bool weighted) {
    if (!weighted) return QObject::tr("Buchzug");
    const double pct = probability * 100.0;
    if (index == 0 && pct >= 35.0) return QObject::tr("Hauptvariante");
    if (pct >= 20.0) return QObject::tr("Hauptalternative");
    if (pct >= 8.0) return QObject::tr("Nebenvariante");
    return QObject::tr("Überraschung / selten");
}

QString friendlyBookName(const QString& path) {
    if (path.isEmpty()) return QObject::tr("Unbenanntes Buch");
    if (path.endsWith(QStringLiteral("/openings/default-v1.bin"))) {
        return QObject::tr("ZelyraChess Standardbuch (CC0)");
    }
    return QFileInfo(path).completeBaseName();
}
} // namespace

OpeningDialog::OpeningDialog(QSettings* settings, BoardGame game, SelectedDatabase database, QWidget* parent,
                             const QString& initialBook)
    : QDialog(parent), settings_(settings), boardGame_(std::move(game)), selectedDatabase_(std::move(database)),
      position_(boardGame_().position()), network_(new QNetworkAccessManager(this)),
      keyringTool_(QStandardPaths::findExecutable(QStringLiteral("secret-tool"))), tabs_(new QTabWidget(this)) {
    enableDialogMaximizing(*this);
    setObjectName("openingWorkspace");
    setWindowTitle(tr("Opening workspace"));
    resize(1120, 700);
    auto* layout = new QVBoxLayout(this);
    positionLabel_ = textLabel(this);
    positionLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    layout->addWidget(positionLabel_);
    makeBookTab();
    makeAdvisorTab();
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int tab) { positionLabel_->setVisible(tab == 0); });
    layout->addWidget(tabs_, 1);
    status_ = textLabel(this);
    status_->setObjectName("openingWorkspaceStatus");
    layout->addWidget(status_);
    auto* actions = new QHBoxLayout;
    cancel_ = new QPushButton(tr("Cancel operation"), this);
    connect(cancel_, &QPushButton::clicked, this, [this] {
        if (busy_ && !saving_) stop_->store(true);
        if (reply_) reply_->abort();
        refreshButtons();
    });
    auto* close = new QPushButton(tr("Close"), this);
    connect(close, &QPushButton::clicked, this, &OpeningDialog::reject);
    actions->addWidget(cancel_);
    actions->addStretch();
    actions->addWidget(close);
    layout->addLayout(actions);
    refresh();
    const auto previous = settings_ ? settings_->value(bookSetting).toString() : QString();
    if (!initialBook.isEmpty()) openBook(initialBook);
    else if (!previous.isEmpty()) openBook(previous);
    else {
        const auto bundled = ensureWritableDefaultBook();
        if (!bundled.isEmpty()) openBook(bundled);
        else showMessage(tr("The built-in opening book could not be copied to your user data directory."));
    }
}

OpeningDialog::~OpeningDialog() {
    if (stop_) stop_->store(true);
}

void OpeningDialog::reject() {
    if (saving_ || !allowDiscard()) return;
    ++positionGeneration_;
    if (stop_) stop_->store(true);
    if (reply_) reply_->abort();
    QDialog::reject();
}

void OpeningDialog::showAdvisor(bool advisor) {
    tabs_->setCurrentIndex(advisor ? 1 : 0);
    showAndRaiseDialog(*this);
}

void OpeningDialog::chooseBook(const QString& path) {
    if (busy_) {
        showMessage(tr("Wait for the current book operation to finish."));
        return;
    }
    if (allowDiscard()) openBook(path);
}

void OpeningDialog::reloadSavedLichessToken() {
    if (!settings_) return;
    QByteArray saved = settings_->value(lichessTokenSetting).toString().trimmed().toUtf8();
    if (saved.isEmpty()) saved = settings_->value(sharedOnlineLichessTokenSetting).toString().trimmed().toUtf8();
    if (validOnlineOpeningToken(saved)) {
        onlineToken_ = std::move(saved);
        lookedUpToken_ = true;
    } else {
        onlineToken_.clear();
    }
}

void OpeningDialog::makeBookTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);
    bookLabel_ = textLabel(page);
    bookLabel_->setObjectName(QStringLiteral("openingBookSummary"));
    bookLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(bookLabel_);
    auto* tools = new QGridLayout;
    new_ = new QPushButton(tr("New book"), page);
    new_->setObjectName("newOpeningBook");
    open_ = new QPushButton(tr("Open book…"), page);
    merge_ = new QPushButton(tr("Merge book…"), page);
    import_ = new QPushButton(tr("Import PGN…"), page);
    addGame_ = new QPushButton(tr("Add current line"), page);
    addGame_->setObjectName("addCurrentLineToBook");
    optimize_ = new QPushButton(tr("Clean up book"), page);
    save_ = new QPushButton(tr("Save book"), page);
    saveAs_ = new QPushButton(tr("Save as / export…"), page);
    const QList<QPushButton*> buttons{new_, open_, merge_, import_, addGame_, optimize_, save_, saveAs_};
    for (int i = 0; i < buttons.size(); ++i) tools->addWidget(buttons[i], i / 4, i % 4);
    layout->addLayout(tools);
    bookMoves_ = table(page, {tr("Move"), tr("Book weight")}, "openingBookMoves");
    layout->addWidget(bookMoves_, 1);
    auto* edits = new QHBoxLayout;
    edit_ = new QPushButton(tr("Set weight…"), page);
    remove_ = new QPushButton(tr("Remove move"), page);
    remove_->setObjectName("removeOpeningBookMove");
    edits->addWidget(edit_);
    edits->addWidget(remove_);
    edits->addStretch();
    layout->addLayout(edits);
    tabs_->addTab(page, tr("Polyglot book"));

    connect(new_, &QPushButton::clicked, this, [this] {
        if (allowDiscard()) adopt(std::make_shared<const Entries>(), {}, {}, false);
    });
    connect(open_, &QPushButton::clicked, this, [this] {
        if (!allowDiscard()) return;
        const auto file = QFileDialog::getOpenFileName(this, tr("Open Polyglot book"), path_, tr("Polyglot books (*.bin)"));
        if (!file.isEmpty()) openBook(file);
    });
    connect(merge_, &QPushButton::clicked, this, &OpeningDialog::mergeBook);
    connect(import_, &QPushButton::clicked, this, &OpeningDialog::importPgn);
    connect(addGame_, &QPushButton::clicked, this, &OpeningDialog::addCurrentGame);
    connect(optimize_, &QPushButton::clicked, this, &OpeningDialog::optimizeBook);
    connect(save_, &QPushButton::clicked, this, [this] { saveBook(false); });
    connect(saveAs_, &QPushButton::clicked, this, [this] { saveBook(true); });
    connect(edit_, &QPushButton::clicked, this, [this] { editMove(false); });
    connect(remove_, &QPushButton::clicked, this, [this] { editMove(true); });
    connect(bookMoves_, &QTableWidget::itemSelectionChanged, this, [this] { refreshButtons(); });
}

void OpeningDialog::reloadBoardAppearance() {
    advisorBoard_->setBoardAppearance(readBoardAppearance(settings_, BoardProfile::Opening));
}

void OpeningDialog::makeAdvisorTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);

    // Top bar: ECO / opening identification + quick book switcher
    auto* topBar = new QHBoxLayout;
    advisorOpeningBanner_ = textLabel(page);
    advisorOpeningBanner_->setObjectName(QStringLiteral("openingAdvisorBanner"));
    advisorOpeningBanner_->setStyleSheet(QStringLiteral(
        "font-weight: 650; font-size: 13px; padding: 6px 10px; border-radius: 6px; "
        "background: rgba(15, 118, 110, 0.12);"));
    topBar->addWidget(advisorOpeningBanner_, 1);

    topBar->addWidget(new QLabel(tr("Buch:"), page));
    advisorBookCombo_ = new QComboBox(page);
    advisorBookCombo_->setObjectName(QStringLiteral("openingAdvisorBookSelector"));
    advisorBookCombo_->setMinimumWidth(210);
    topBar->addWidget(advisorBookCombo_);
    auto* openBookQuick = new QPushButton(tr("Buch öffnen…"), page);
    connect(openBookQuick, &QPushButton::clicked, this, [this] {
        if (!allowDiscard()) return;
        const auto file = QFileDialog::getOpenFileName(this, tr("Open Polyglot book"), path_, tr("Polyglot books (*.bin)"));
        if (!file.isEmpty()) openBook(file);
    });
    topBar->addWidget(openBookQuick);
    layout->addLayout(topBar);

    auto* splitter = new QSplitter(Qt::Horizontal, page);
    splitter->setChildrenCollapsible(false);
    layout->addWidget(splitter, 1);

    auto* boardPane = new QWidget(splitter);
    auto* boardLayout = new QVBoxLayout(boardPane);
    boardLayout->setContentsMargins(0, 0, 4, 0);
    advisorPosition_ = textLabel(boardPane);
    advisorPosition_->setObjectName("openingAdvisorPosition");
    boardLayout->addWidget(advisorPosition_);
    advisorBoard_ = new Board(position_, boardPane);
    advisorBoard_->setObjectName("openingAdvisorBoard");
    reloadBoardAppearance();
    boardLayout->addWidget(advisorBoard_, 1);
    auto* navigation = new QHBoxLayout;
    advisorBack_ = new QPushButton(tr("Back"), boardPane);
    advisorForward_ = new QPushButton(tr("Forward"), boardPane);
    advisorFlip_ = new QPushButton(tr("Flip"), boardPane);
    auto* reset = new QPushButton(tr("Current game position"), boardPane);
    reset->setObjectName("openingAdvisorReset");
    advisorBack_->setObjectName("openingAdvisorBack");
    advisorForward_->setObjectName("openingAdvisorForward");
    navigation->addWidget(advisorBack_);
    navigation->addWidget(advisorForward_);
    navigation->addWidget(advisorFlip_);
    navigation->addWidget(reset);
    boardLayout->addLayout(navigation);

    auto* dataPane = new QWidget(splitter);
    auto* dataLayout = new QVBoxLayout(dataPane);
    dataLayout->setContentsMargins(4, 0, 0, 0);

    advisorInsight_ = textLabel(dataPane);
    advisorInsight_->setObjectName(QStringLiteral("openingAdvisorInsight"));
    advisorInsight_->setStyleSheet(QStringLiteral(
        "padding: 7px 9px; border-radius: 6px; border: 1px solid rgba(128, 128, 128, 0.28);"));
    dataLayout->addWidget(advisorInsight_);

    auto* bookHeadRow = new QHBoxLayout;
    bookHeadRow->addWidget(new QLabel(tr("Eröffnungsbuch – Kandidatenzüge & Varianten"), dataPane), 1);
    advisorPlayMove_ = new QPushButton(tr("Gewählten Zug spielen"), dataPane);
    advisorPlayMove_->setEnabled(false);
    bookHeadRow->addWidget(advisorPlayMove_);
    dataLayout->addLayout(bookHeadRow);

    probabilities_ = table(dataPane,
        {tr("Move"), tr("Weight"), tr("Book probability"), tr("Rolle"), tr("Führt zu (ECO & Eröffnung)")},
        "openingBookProbabilities");
    auto* probHeader = probabilities_->horizontalHeader();
    probHeader->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    probHeader->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    probHeader->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    probHeader->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    probHeader->setSectionResizeMode(4, QHeaderView::Stretch);
    dataLayout->addWidget(probabilities_, 2);

    auto* line = new QGridLayout;
    local_ = new QPushButton(tr("Search local database"), dataPane);
    local_->setObjectName("openingLocalStatistics");
    autoLocalStats_ = new QCheckBox(tr("Auto-DB bei Zugwechsel"), dataPane);
    autoLocalStats_->setObjectName(QStringLiteral("openingAutoLocalStats"));
    online_ = new QPushButton(tr("Query Lichess"), dataPane);
    online_->setObjectName("openingOnlineStatistics");
    tokenButton_ = new QPushButton(tr("Lichess token…"), dataPane);
    tokenButton_->setObjectName("openingLichessToken");
    line->addWidget(local_, 0, 0);
    line->addWidget(autoLocalStats_, 0, 1);
    line->addWidget(online_, 1, 0);
    line->addWidget(tokenButton_, 1, 1);
    dataLayout->addLayout(line);

    source_ = textLabel(dataPane);
    dataLayout->addWidget(source_);
    stats_ = table(dataPane,
        {tr("Move"), tr("Games"), tr("Wins"), tr("Draws"), tr("Losses"), tr("Unknown"), tr("Results"), tr("Score %")},
        "openingStatistics");
    auto* header = stats_->horizontalHeader();
    for (int column = 0; column < 6; ++column) header->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(6, QHeaderView::Stretch);
    header->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    dataLayout->addWidget(stats_, 3);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 1);
    tabs_->addTab(page, tr("Opening advisor"));

    connect(advisorBookCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (updatingBookCombo_ || index < 0) return;
        const auto target = advisorBookCombo_->itemData(index).toString();
        if (target.isEmpty() || target == path_) return;
        chooseBook(target);
    });
    advisorBoard_->setGameChangedHandler([this](bool) {
        ++positionGeneration_;
        if (reply_) reply_->abort();
        clearStatistics();
        refreshAdvisor();
        refreshButtons();
        if (autoLocalStats_ && autoLocalStats_->isChecked() && !busy_ && QFileInfo(selectedDatabase_()).isFile()) {
            localStatistics();
        }
    });
    connect(advisorBack_, &QPushButton::clicked, advisorBoard_, &Board::undo);
    connect(advisorForward_, &QPushButton::clicked, advisorBoard_, &Board::redo);
    connect(advisorFlip_, &QPushButton::clicked, this, [this] {
        advisorBoard_->setFlipped(!advisorBoard_->isFlipped());
    });
    connect(reset, &QPushButton::clicked, this, [this] { advisorBoard_->loadPosition(position_); });
    connect(probabilities_, &QTableWidget::itemSelectionChanged, this, [this] {
        if (!advisorPlayMove_) return;
        const int idx = probabilities_->currentRow();
        advisorPlayMove_->setEnabled(idx >= 0 && idx < static_cast<int>(advisorChoices_.size()));
    });
    connect(advisorPlayMove_, &QPushButton::clicked, this, [this] {
        const int idx = probabilities_->currentRow();
        if (idx >= 0 && idx < static_cast<int>(advisorChoices_.size())) {
            advisorBoard_->playMove(advisorChoices_[idx].move);
        }
    });
    connect(probabilities_, &QTableWidget::cellActivated, this, [this](int index, int) {
        if (index >= 0 && index < static_cast<int>(advisorChoices_.size())) advisorBoard_->playMove(advisorChoices_[index].move);
    });
    connect(stats_, &QTableWidget::cellActivated, this, [this](int index, int) {
        if (index >= 0 && index < static_cast<int>(observedMoves_.size())) advisorBoard_->playMove(observedMoves_[index].move);
    });
    connect(local_, &QPushButton::clicked, this, &OpeningDialog::localStatistics);
    connect(online_, &QPushButton::clicked, this, &OpeningDialog::onlineStatistics);
    connect(tokenButton_, &QPushButton::clicked, this, [this] { editToken(false); });
    clearStatistics();
}

void OpeningDialog::updatePosition(const chess::Position& position) {
    if (position_.toFen() == position.toFen() && position_.isChess960() == position.isChess960()) return;
    position_ = position;
    advisorBoard_->loadPosition(position_);
    refresh();
}

void OpeningDialog::refresh() {
    positionLabel_->setText(tr("Position %1").arg(QString::fromStdString(position_.toFen())));
    const auto displayPath = path_.endsWith(QStringLiteral("/openings/default-v1.bin"))
        ? tr("ZelyraChess standard opening book") : path_.isEmpty() ? tr("Untitled book") : path_;
    bookLabel_->setText(!book_ ? tr("Open or create a local Polyglot book.") :
        tr("%1 · %2 entries%3").arg(displayPath, number(book_->size()),
                                   dirty_ ? tr(" · unsaved changes") : QString()));
    const auto selected = bookMoves_->currentRow();
    bookMoves_->clearContents();
    choices_.clear();
    visibleMoves_.clear();
    if (book_ && !position_.isChess960()) {
        choices_ = opening::bookChoices(*book_, position_);
        visibleMoves_ = position_.legalMoves();
    }
    bookMoves_->setRowCount(static_cast<int>(visibleMoves_.size()));
    for (int i = 0; i < static_cast<int>(visibleMoves_.size()); ++i) {
        const auto& move = visibleMoves_[i];
        const auto choice = std::ranges::find(choices_, move, &opening::BookChoice::move);
        row(bookMoves_, i, {san(position_, move), choice == choices_.end() ? QStringLiteral("—") : number(choice->weight)});
    }
    if (selected >= 0 && selected < bookMoves_->rowCount()) bookMoves_->selectRow(selected);
    refreshAdvisor();
    refreshButtons();
}

void OpeningDialog::refreshBookSelector() {
    if (!advisorBookCombo_) return;
    updatingBookCombo_ = true;
    advisorBookCombo_->clear();
    QStringList seen;
    auto addCandidate = [&](const QString& candidatePath) {
        if (candidatePath.isEmpty()) return;
        const QString canonical = QFileInfo(candidatePath).absoluteFilePath();
        if (seen.contains(canonical) || !QFileInfo(canonical).isFile()) return;
        seen.push_back(canonical);
        advisorBookCombo_->addItem(friendlyBookName(canonical), canonical);
    };
    if (!path_.isEmpty()) addCandidate(path_);
    const auto dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!dataDir.isEmpty()) {
        for (const QString& sub : {QStringLiteral("openings"), QStringLiteral("library/openings")}) {
            QDirIterator it(QDir(dataDir).filePath(sub), QStringList{QStringLiteral("*.bin")},
                            QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) addCandidate(it.next());
        }
    }
    if (advisorBookCombo_->count() == 0) {
        advisorBookCombo_->addItem(tr("Kein Buch geladen"), QString{});
    } else if (!path_.isEmpty()) {
        const int idx = advisorBookCombo_->findData(QFileInfo(path_).absoluteFilePath());
        if (idx >= 0) advisorBookCombo_->setCurrentIndex(idx);
    }
    updatingBookCombo_ = false;
}

void OpeningDialog::updateAdvisorInsights() {
    if (!advisorInsight_) return;
    const auto& position = advisorBoard_->currentPosition();
    if (position.isChess960()) {
        advisorInsight_->setText(tr("Chess960: Standard-Eröffnungsbücher und ECO-Klassifikation gelten für Standardschach."));
        return;
    }
    QStringList lines;
    // 1. Book recommendation summary
    if (!advisorChoices_.empty()) {
        const auto& top = advisorChoices_.front();
        const bool weighted = std::ranges::any_of(advisorChoices_, [](const auto& c) { return c.weight > 0; });
        QString rec = tr("Buch-Empfehlung: %1").arg(san(position, top.move));
        if (weighted) {
            rec += tr(" (%1 %)").arg(QLocale().toString(100.0 * top.probability, 'f', 1));
        }
        if (advisorChoices_.size() > 1) {
            QStringList alts;
            for (std::size_t i = 1; i < std::min<std::size_t>(advisorChoices_.size(), 4); ++i) {
                alts.push_back(san(position, advisorChoices_[i].move));
            }
            rec += tr(" · Alternativen: %1").arg(alts.join(QStringLiteral(", ")));
        }
        lines.push_back(rec);
    } else {
        lines.push_back(tr("Buch verlassen: Für diese Stellung enthält das aktive Buch keine Fortsetzungen mehr."));
    }

    // 2. Observed statistics highlights (if loaded)
    if (!observedMoves_.empty()) {
        const auto& mostPopular = observedMoves_.front();
        const opening::ObservedMove* bestScore = nullptr;
        double bestScoreVal = -1.0;
        const opening::ObservedMove* safest = nullptr;
        double lowestLossRate = 2.0;
        for (const auto& entry : observedMoves_) {
            const auto decided = entry.stats.wins + entry.stats.draws + entry.stats.losses;
            if (decided < 3 && observedMoves_.size() > 1) continue;
            if (decided == 0) continue;
            const double sc = entry.stats.scorePercent();
            if (sc > bestScoreVal) { bestScoreVal = sc; bestScore = &entry; }
            const double lr = static_cast<double>(entry.stats.losses) / static_cast<double>(decided);
            if (lr < lowestLossRate) { lowestLossRate = lr; safest = &entry; }
        }
        QString statLine = tr("Praxis-Auswertung: Beliebtester Zug %1 (%2 Partien)")
            .arg(san(position, mostPopular.move), number(mostPopular.stats.games));
        if (bestScore) {
            statLine += tr(" · Erfolgreichster: %1 (%2 % Score)")
                .arg(san(position, bestScore->move), QLocale().toString(bestScoreVal, 'f', 1));
        }
        if (safest && safest != bestScore) {
            statLine += tr(" · Sicherster: %1 (%2 % Verlust)")
                .arg(san(position, safest->move), QLocale().toString(lowestLossRate * 100.0, 'f', 1));
        }
        lines.push_back(statLine);
    }

    // 3. Structural / opening principles summary
    lines.push_back(analyzePositionPrinciples(position));
    advisorInsight_->setText(lines.join(QLatin1Char('\n')));
}

void OpeningDialog::refreshAdvisor() {
    refreshBookSelector();
    const auto& position = advisorBoard_->currentPosition();
    const auto& advisorGame = advisorBoard_->game();
    advisorPosition_->setText(advisorBoard_->statusText());
    advisorPosition_->setToolTip(QString::fromStdString(position.toFen()));
    advisorBack_->setEnabled(advisorBoard_->canUndo());
    advisorForward_->setEnabled(advisorBoard_->canRedo());

    const auto catalog = sharedEcoCatalog();
    std::optional<opening::OpeningMatch> currentEco;
    if (catalog && !position.isChess960()) {
        auto playedMoves = advisorGame.allMoves();
        const auto lim = std::min(advisorGame.currentIndex(), playedMoves.size());
        playedMoves.resize(lim);
        currentEco = playedMoves.empty()
            ? catalog->find(position)
            : catalog->classify(advisorGame.initialPosition(), playedMoves);
        if (!currentEco) currentEco = catalog->find(position);
    }

    advisorChoices_ = book_ && !position.isChess960() ? opening::bookChoices(*book_, position)
                                                    : std::vector<opening::BookChoice>{};

    if (advisorOpeningBanner_) {
        const QString ecoText = currentEco
            ? QStringLiteral("%1 · %2").arg(QString::fromStdString(currentEco->eco),
                                            QString::fromStdString(currentEco->name))
            : (advisorGame.currentIndex() == 0 ? tr("Ausgangsstellung") : tr("Freie / unklassifizierte Stellung"));
        const QString bookBadge = advisorChoices_.empty()
            ? tr("Buch verlassen")
            : tr("Im Buch (%1 %2)").arg(advisorChoices_.size())
                  .arg(advisorChoices_.size() == 1 ? tr("Zug") : tr("Züge"));
        const QString lineText = formatMoveLine(advisorGame);
        QString banner = QStringLiteral("%1  —  %2").arg(ecoText, bookBadge);
        if (!lineText.isEmpty()) banner += QStringLiteral("\n%1").arg(lineText);
        advisorOpeningBanner_->setText(banner);
    }

    probabilities_->clearContents();
    probabilities_->setRowCount(static_cast<int>(advisorChoices_.size()));
    const auto weighted = std::ranges::any_of(advisorChoices_, [](const auto& choice) { return choice.weight > 0; });
    for (int i = 0; i < static_cast<int>(advisorChoices_.size()); ++i) {
        const auto& choice = advisorChoices_[i];
        QString targetOpening = QStringLiteral("—");
        if (catalog && !position.isChess960()) {
            if (const auto nextPos = position.played(choice.move)) {
                if (const auto match = catalog->find(*nextPos)) {
                    targetOpening = QStringLiteral("%1 · %2").arg(
                        QString::fromStdString(match->eco), QString::fromStdString(match->name));
                }
            }
        }
        row(probabilities_, i, {
            san(position, choice.move),
            number(choice.weight),
            weighted ? tr("%1%").arg(QLocale().toString(100 * choice.probability, 'f', 1)) : QStringLiteral("—"),
            moveRoleLabel(i, choice.probability, weighted),
            targetOpening
        });
    }
    if (advisorPlayMove_) advisorPlayMove_->setEnabled(false);
    updateAdvisorInsights();
}

void OpeningDialog::refreshButtons() {
    if (!cancel_) return;
    const bool ready = !busy_;
    const bool hasBook = ready && book_;
    const bool standard = !position_.isChess960();
    const auto row = bookMoves_->currentRow();
    const auto hasMove = hasBook && standard && row >= 0 && row < static_cast<int>(visibleMoves_.size());
    new_->setEnabled(ready);
    open_->setEnabled(ready);
    merge_->setEnabled(hasBook);
    import_->setEnabled(hasBook);
    addGame_->setEnabled(hasBook && standard && boardGame_().currentIndex() > 0);
    optimize_->setEnabled(hasBook && !book_->empty());
    save_->setEnabled(hasBook && dirty_);
    saveAs_->setEnabled(hasBook);
    edit_->setEnabled(hasMove);
    remove_->setEnabled(hasMove && std::ranges::find(choices_, visibleMoves_[row],
                                                     &opening::BookChoice::move) != choices_.end());
    const bool advisorReady = ready && !reply_ && !keyringOperation_ && !advisorBoard_->currentPosition().isChess960();
    local_->setEnabled(advisorReady);
    online_->setEnabled(advisorReady && nextOnline_.hasExpired());
    tokenButton_->setEnabled(!reply_ && !keyringOperation_);
    cancel_->setVisible((busy_ && !saving_) || reply_);
    cancel_->setEnabled(reply_ || (stop_ && !stop_->load()));
}

void OpeningDialog::clearStatistics() {
    observedMoves_.clear();
    stats_->setRowCount(0);
    source_->setText(advisorBoard_->currentPosition().isChess960() ? tr("The opening advisor supports standard chess.")
        : tr("Results are shown from the side to move. Activate a row to play its move on this board."));
}

void OpeningDialog::renderStatistics(const std::vector<opening::ObservedMove>& moves) {
    observedMoves_ = moves;
    const auto& position = advisorBoard_->currentPosition();
    stats_->setRowCount(0);
    stats_->setRowCount(static_cast<int>(moves.size()));
    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        const auto& entry = moves[i];
        const auto& s = entry.stats;
        const auto decided = s.wins + s.draws + s.losses;
        const QString scoreText = decided > 0
            ? tr("%1%").arg(QLocale().toString(s.scorePercent(), 'f', 1))
            : QStringLiteral("—");
        row(stats_, i, {san(position, entry.move), number(s.games), number(s.wins), number(s.draws),
                       number(s.losses), number(s.unknown), {}, scoreText});
        if (!s.games) continue;
        const auto percent = [games = s.games](std::uint64_t count) {
            return QLocale().toString(100.0 * static_cast<double>(count) / static_cast<double>(games), 'f', 1);
        };
        const auto description = tr("%1% wins · %2% draws · %3% losses · %4% unknown")
            .arg(percent(s.wins), percent(s.draws), percent(s.losses), percent(s.unknown));
        stats_->item(i, 6)->setToolTip(description);
        stats_->item(i, 6)->setData(Qt::AccessibleTextRole, description);
        auto* bar = new ResultBar(s, description, stats_);
        bar->setAttribute(Qt::WA_TransparentForMouseEvents);
        stats_->setCellWidget(i, 6, bar);
    }
    updateAdvisorInsights();
}

template<class Work, class Receiver>
void OpeningDialog::run(const QString& message, Work work, Receiver receiver, bool saving) {
    using Result = std::invoke_result_t<Work, const std::atomic_bool&>;
    stop_ = std::make_shared<std::atomic_bool>(false);
    auto* watcher = new QFutureWatcher<Result>(this);
    busy_ = true;
    saving_ = saving;
    showMessage(message);
    refreshButtons();
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, receiver] {
        busy_ = saving_ = false;
        if (stop_->load()) showMessage(tr("Operation cancelled."));
        else receiver(watcher->result());
        refreshButtons();
        watcher->deleteLater();
    });
    watcher->setFuture(QtConcurrent::run([work, stop = stop_] { return work(*stop); }));
}

void OpeningDialog::showMessage(const QString& message) { status_->setText(message); }

bool OpeningDialog::allowDiscard() {
    return !dirty_ || QMessageBox::question(this, tr("Unsaved book changes"),
        tr("Discard the current unsaved book changes?"), QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Cancel) == QMessageBox::Discard;
}

OpeningDialog::Stamp OpeningDialog::stamp(const QString& path) {
    const QFileInfo file(path);
    return file.exists() ? Stamp{file.size(), file.lastModified()} : Stamp{};
}

std::expected<Entries, QString> OpeningDialog::readBook(const QString& path) {
    opening::PolyglotError error;
    auto book = opening::PolyglotBook::load(path.toStdString(), &error, bookByteLimit);
    if (!book) return std::unexpected(QString::fromStdString(error.message));
    return std::move(*book).takeEntries();
}

void OpeningDialog::adopt(Book book, const QString& path, Stamp loaded, bool dirty) {
    book_ = std::move(book);
    path_ = path;
    stamp_ = std::move(loaded);
    dirty_ = dirty;
    if (!dirty && settings_) settings_->setValue(bookSetting, path_);
    refresh();
}

void OpeningDialog::openBook(const QString& path) {
    const auto changed = tr("The book file changed while it was being read.");
    run(tr("Opening Polyglot book…"), [path, changed](const auto&) -> std::expected<std::pair<Book, Stamp>, QString> {
        const auto before = stamp(path);
        auto loaded = readBook(path);
        if (!loaded) return std::unexpected(loaded.error());
        if (before != stamp(path)) return std::unexpected(changed);
        return std::pair{std::make_shared<const Entries>(std::move(*loaded)), before};
    }, [this, path](const auto& result) {
        if (!result) { showMessage(result.error()); return; }
        adopt(result->first, path, result->second, false);
        showMessage(tr("Book loaded."));
    });
}

void OpeningDialog::mergeBook() {
    const auto file = QFileDialog::getOpenFileName(this, tr("Choose a book to merge"), {}, tr("Polyglot books (*.bin)"));
    if (file.isEmpty()) return;
    const auto limit = tr("The combined book exceeds 64 MiB.");
    run(tr("Merging books…"), [file, current = book_, limit](const auto&) -> std::expected<Book, QString> {
        auto other = readBook(file);
        if (!other) return std::unexpected(other.error());
        auto combined = combine(*current, std::move(*other), limit);
        if (!combined) return std::unexpected(combined.error());
        return std::make_shared<const Entries>(std::move(*combined));
    }, [this](const auto& result) {
        if (!result) { showMessage(result.error()); return; }
        adopt(*result, path_, stamp_, true);
        showMessage(tr("Books merged."));
    });
}

void OpeningDialog::importPgn() {
    const auto file = QFileDialog::getOpenFileName(this, tr("Choose a PGN file"), {}, tr("Chess games (*.pgn)"));
    if (file.isEmpty()) return;
    const auto limit = tr("The combined book exceeds 64 MiB.");
    using Result = std::tuple<Book, std::size_t, std::size_t>;
    run(tr("Importing PGN…"), [file, current = book_, limit](const auto& stop) -> std::expected<Result, QString> {
        auto imported = importBookPgn(file, stop);
        if (!imported) return std::unexpected(imported.error());
        auto combined = combine(*current, std::move(imported->entries), limit);
        if (!combined) return std::unexpected(combined.error());
        return Result{std::make_shared<const Entries>(std::move(*combined)), imported->games, imported->rejected};
    }, [this](const auto& result) {
        if (!result) { showMessage(result.error()); return; }
        const auto& [book, games, ignored] = *result;
        adopt(book, path_, stamp_, true);
        showMessage(tr("%1 games imported · %2 skipped").arg(number(games), number(ignored)));
    });
}

void OpeningDialog::addCurrentGame() {
    const auto& game = boardGame_();
    const auto limit = tr("The combined book exceeds 64 MiB.");
    const auto invalid = tr("The current line has no usable standard-chess moves.");
    run(tr("Adding current line…"),
        [first = game.initialPosition(), moves = game.allMoves(), current = book_, limit, invalid](const auto&)
        -> std::expected<Book, QString> {
        auto entries = opening::bookLine(first, moves, openingImportPlies, 1);
        if (!entries || entries->empty()) return std::unexpected(invalid);
        auto combined = combine(*current, std::move(*entries), limit);
        if (!combined) return std::unexpected(combined.error());
        return std::make_shared<const Entries>(std::move(*combined));
    }, [this](const auto& result) {
        if (!result) { showMessage(result.error()); return; }
        adopt(*result, path_, stamp_, true);
        showMessage(tr("Current line added."));
    });
}

void OpeningDialog::editMove(bool remove) {
    const auto move = visibleMoves_.at(bookMoves_->currentRow());
    const auto position = position_;
    const auto choice = std::ranges::find(choices_, move, &opening::BookChoice::move);
    const auto existingWeight = choice == choices_.end() ? 1 : static_cast<int>(std::min<std::uint64_t>(choice->weight, 65535));
    std::optional<std::uint16_t> weight;
    if (!remove) {
        bool ok = false;
        const auto value = QInputDialog::getInt(this, tr("Book move weight"), tr("Weight for %1").arg(san(position, move)),
                                                existingWeight, 0, 65535, 1, &ok);
        if (!ok) return;
        weight = static_cast<std::uint16_t>(value);
    }
    run(tr("Updating book move…"), [position, move, weight, current = book_](const auto&) -> Book {
        auto updated = *current;
        if (!opening::setBookWeight(updated, position, move, weight) || updated.size() > bookByteLimit / 16) return {};
        return std::make_shared<const Entries>(std::move(updated));
    }, [this](const auto& result) {
        if (!result) { showMessage(tr("Could not update this book move.")); return; }
        adopt(result, path_, stamp_, true);
        showMessage(tr("Book move updated."));
    });
}

void OpeningDialog::optimizeBook() {
    run(tr("Cleaning up book…"), [current = book_](const auto&) {
        return std::make_shared<const Entries>(opening::compactBook(*current, true));
    }, [this](const auto& result) {
        const auto removed = book_->size() - result->size();
        adopt(result, path_, stamp_, true);
        showMessage(tr("Cleaned up %1 redundant or zero-weight entries.").arg(number(removed)));
    });
}

void OpeningDialog::saveBook(bool exportAs) {
    QString target = path_;
    if (target.isEmpty() || exportAs) {
        target = QFileDialog::getSaveFileName(this, tr("Save Polyglot book"), path_, tr("Polyglot books (*.bin)"));
        if (target.isEmpty()) return;
        if (QFileInfo(target).suffix().isEmpty()) {
            target += QStringLiteral(".bin");
            if (QFileInfo::exists(target) && QMessageBox::question(this, tr("Replace book file?"),
                tr("Replace %1?").arg(target), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        }
    }
    const auto expected = target == path_ ? stamp_ : stamp(target);
    const auto busy = tr("Another window is writing this book.");
    const auto changed = tr("The book changed on disk. Save to a different file to keep both versions.");
    run(tr("Saving Polyglot book…"), [target, expected, busy, changed, book = book_](const auto&) -> std::expected<Stamp, QString> {
        QLockFile lock(target + QStringLiteral(".lock"));
        if (!lock.tryLock(0)) return std::unexpected(busy);
        if (expected != stamp(target)) return std::unexpected(changed);
        opening::PolyglotError error;
        if (!opening::PolyglotBook::write(target.toStdString(), *book, &error))
            return std::unexpected(QString::fromStdString(error.message));
        return stamp(target);
    }, [this, target](const auto& result) {
        if (!result) { showMessage(result.error()); return; }
        adopt(book_, target, *result, false);
        showMessage(tr("Book saved."));
    }, true);
}

void OpeningDialog::localStatistics() {
    auto file = selectedDatabase_();
    if (!QFileInfo(file).isFile())
        file = QFileDialog::getOpenFileName(this, tr("Choose a chess database"), {}, tr("Chess databases (*.sqlite *.sqlite3 *.db)"));
    if (file.isEmpty()) return;
    clearStatistics();
    run(tr("Reading local game results…"), [file, position = advisorBoard_->currentPosition()](const auto& stop) {
        return readLocalOpeningStats(file, position, stop);
    }, [this, file, position = positionGeneration_](const auto& result) {
        if (position != positionGeneration_) { showMessage(tr("The board position changed.")); return; }
        if (!result) { showMessage(result.error()); return; }
        renderStatistics(result->moves);
        source_->setText(tr("Local database %1 · %2 games checked%3 · results for the side to move")
            .arg(QFileInfo(file).fileName(), number(result->games), result->limited ? tr(" (sample limit)") : QString()));
        showMessage(result->moves.empty() ? tr("No matching continuation in the local sample.") : QString());
    });
}

void OpeningDialog::onlineStatistics() {
    if (reply_ || keyringOperation_ || !nextOnline_.hasExpired() || advisorBoard_->currentPosition().isChess960()) return;
    if (onlineToken_.isEmpty() && settings_) {
        QByteArray saved = settings_->value(lichessTokenSetting).toString().trimmed().toUtf8();
        if (saved.isEmpty()) saved = settings_->value(sharedOnlineLichessTokenSetting).toString().trimmed().toUtf8();
        if (validOnlineOpeningToken(saved)) onlineToken_ = std::move(saved);
    }
    if (!onlineToken_.isEmpty()) { requestOnlineStatistics(); return; }
    if (lookedUpToken_ || keyringTool_.isEmpty()) { editToken(true); return; }
    lookedUpToken_ = true;
    runKeyring(QStringList{QStringLiteral("lookup")} + tokenAttributes, {},
        [this, generation = positionGeneration_](bool ok, QByteArray output) {
            auto token = output.trimmed();
            if (ok && validOnlineOpeningToken(token)) onlineToken_ = std::move(token);
            if (generation != positionGeneration_) return;
            if (onlineToken_.isEmpty()) editToken(true);
            else requestOnlineStatistics();
        });
}

void OpeningDialog::editToken(bool query) {
    if (keyringOperation_ || reply_) return;
    const auto generation = positionGeneration_;
    QDialog dialog(this);
    enableDialogMaximizing(dialog);
    dialog.setObjectName("lichessTokenDialog");
    dialog.setWindowTitle(tr("Lichess access token"));
    dialog.resize(520, 210);
    auto* layout = new QVBoxLayout(&dialog);
    auto* instructions = textLabel(&dialog);
    instructions->setText(tr("Create a personal token without extra permissions at lichess.org/account/oauth/token."));
    layout->addWidget(instructions);
    auto* token = new QLineEdit(&dialog);
    token->setObjectName("lichessAccessToken");
    token->setAccessibleName(tr("Lichess access token"));
    token->setPlaceholderText(tr("Personal access token"));
    token->setEchoMode(QLineEdit::Password);
    token->setMaxLength(512);
    if (!onlineToken_.isEmpty()) token->setText(QString::fromUtf8(onlineToken_));
    layout->addWidget(token);
    auto* hint = textLabel(&dialog);
    hint->setText(keyringTool_.isEmpty()
        ? tr("Ohne Desktop-Schlüsselbund wird der Schlüssel dauerhaft in deinen lokalen ZelyraChess-Einstellungen gespeichert.")
        : tr("Der Schlüssel kann dauerhaft im Desktop-Schlüsselbund (oder lokal als Fallback) gespeichert werden."));
    layout->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
    auto* session = buttons->addButton(tr("Use for this session"), QDialogButtonBox::AcceptRole);
    auto* save = buttons->addButton(keyringTool_.isEmpty() ? tr("Dauerhaft speichern") : tr("Save in keyring"),
                                    QDialogButtonBox::ActionRole);
    auto* forget = buttons->addButton(tr("Forget token"), QDialogButtonBox::DestructiveRole);
    save->setObjectName("saveLichessToken");
    forget->setObjectName("forgetLichessToken");
    layout->addWidget(buttons);
    enum class Action { Session, Save, Forget };
    Action action = Action::Session;
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(session, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(save, &QPushButton::clicked, &dialog, [&] { action = Action::Save; dialog.accept(); });
    connect(forget, &QPushButton::clicked, &dialog, [&] { action = Action::Forget; dialog.accept(); });
    const auto validate = [&] {
        const auto valid = validOnlineOpeningToken(token->text().trimmed().toUtf8());
        session->setEnabled(valid);
        save->setEnabled(valid && (!keyringTool_.isEmpty() || settings_ != nullptr));
    };
    connect(token, &QLineEdit::textChanged, &dialog, validate);
    const bool hasLocalSaved = settings_ && !settings_->value(lichessTokenSetting).toString().trimmed().isEmpty();
    forget->setEnabled(!keyringTool_.isEmpty() || !onlineToken_.isEmpty() || hasLocalSaved);
    validate();
    token->setFocus();
    if (dialog.exec() != QDialog::Accepted) return;

    lookedUpToken_ = true;
    if (action == Action::Forget) {
        onlineToken_.clear();
        if (settings_) {
            settings_->remove(lichessTokenSetting);
            settings_->sync();
        }
        if (keyringTool_.isEmpty()) { showMessage(tr("Lichess-Schlüssel wurde dauerhaft entfernt.")); return; }
        runKeyring(QStringList{QStringLiteral("clear")} + tokenAttributes, {}, [this](bool ok, const QByteArray&) {
            showMessage(ok ? tr("Lichess token removed from the keyring.")
                           : tr("The keyring did not confirm removal of a saved Lichess token."));
        });
        return;
    }
    auto entered = token->text().trimmed().toUtf8();
    if (!validOnlineOpeningToken(entered)) return;
    onlineToken_ = std::move(entered);
    if (action == Action::Session) {
        if (query && generation == positionGeneration_) requestOnlineStatistics();
        else showMessage(tr("Lichess token available for this session."));
        return;
    }
    if (keyringTool_.isEmpty()) {
        if (settings_) {
            settings_->setValue(lichessTokenSetting, QString::fromUtf8(onlineToken_));
            settings_->sync();
        }
        if (query && generation == positionGeneration_) requestOnlineStatistics();
        else showMessage(tr("Lichess-Schlüssel dauerhaft in den Einstellungen gespeichert."));
        return;
    }
    runKeyring(QStringList{QStringLiteral("store"), QStringLiteral("--label=ZelyraChess Lichess token")} + tokenAttributes,
        onlineToken_, [this, query, generation](bool ok, const QByteArray&) {
            if (!ok) {
                if (settings_) {
                    settings_->setValue(lichessTokenSetting, QString::fromUtf8(onlineToken_));
                    settings_->sync();
                    showMessage(tr("Schlüsselbund nicht verfügbar – Lichess-Schlüssel dauerhaft lokal gespeichert."));
                } else {
                    showMessage(tr("The keyring could not save the token. It is available for this session."));
                }
                if (query && generation == positionGeneration_) requestOnlineStatistics();
            } else if (query && generation == positionGeneration_) {
                requestOnlineStatistics();
            } else {
                showMessage(tr("Lichess token saved in the keyring."));
            }
        });
}

void OpeningDialog::runKeyring(const QStringList& arguments, QByteArray input,
                              std::function<void(bool, QByteArray)> finished) {
    auto* process = new QProcess(this);
    keyringOperation_ = process;
    process->setStandardErrorFile(QProcess::nullDevice());
    const auto complete = [this, process, finished = std::move(finished)](bool ok) {
        if (keyringOperation_ != process) return;
        keyringOperation_ = nullptr;
        auto output = process->readAllStandardOutput();
        process->deleteLater();
        refreshButtons();
        finished(ok, std::move(output));
    };
    connect(process, &QProcess::started, this, [process, input = std::move(input)] {
        if (!input.isEmpty()) process->write(input);
        process->closeWriteChannel();
    });
    connect(process, &QProcess::errorOccurred, this, [complete](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) complete(false);
    });
    connect(process, &QProcess::finished, this, [complete](int code, QProcess::ExitStatus status) {
        complete(status == QProcess::NormalExit && code == 0);
    });
    QTimer::singleShot(30000, process, [process] { if (process->state() != QProcess::NotRunning) process->kill(); });
    process->start(keyringTool_, arguments);
    refreshButtons();
}

void OpeningDialog::requestOnlineStatistics() {
    if (!isVisible() || busy_ || reply_ || !nextOnline_.hasExpired()) return;
    const auto request = onlineOpeningRequest(advisorBoard_->currentPosition(), onlineToken_);
    if (!request) {
        onlineToken_.clear();
        showMessage(tr("Enter a valid Lichess access token."));
        return;
    }
    clearStatistics();
    auto* reply = network_->get(*request);
    reply_ = reply;
    auto bytes = std::make_shared<QByteArray>();
    auto oversized = std::make_shared<bool>(false);
    const auto read = [reply, bytes, oversized] {
        bytes->append(reply->read(openingResponseLimit + 1 - bytes->size()));
        if (bytes->size() > openingResponseLimit) {
            *oversized = true;
            if (reply->isRunning()) reply->abort();
        }
    };
    connect(reply, &QNetworkReply::readyRead, this, read);
    QTimer::singleShot(15000, reply, [reply] { if (reply->isRunning()) reply->abort(); });
    connect(reply, &QNetworkReply::finished, this, [this, reply, bytes, oversized, read, generation = positionGeneration_] {
        if (!*oversized && reply->bytesAvailable()) read();
        reply_.clear();
        const auto http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (http == 429) {
            nextOnline_ = QDeadlineTimer(60000);
            QTimer::singleShot(60000, Qt::PreciseTimer, this, [this] { refreshButtons(); });
            showMessage(tr("Lichess has limited requests. Try again after one minute."));
        } else if (positionGeneration_ != generation) {
            showMessage(tr("The board position changed."));
        } else if (http == 401 || http == 403) {
            onlineToken_.clear();
            showMessage(tr("Lichess rejected the access token. Query again to enter a new one."));
        } else if (*oversized || http != 200 || reply->error() != QNetworkReply::NoError) {
            showMessage(tr("Lichess could not return game statistics."));
        } else {
            const auto result = readOnlineOpeningStats(*bytes, advisorBoard_->currentPosition());
            if (!result) showMessage(result.error());
            else {
                renderStatistics(result->moves);
                source_->setText(tr("Lichess rated games · %1 games at this position · results for the side to move")
                    .arg(number(result->games)));
                showMessage(result->moves.empty() ? tr("No matching continuation on Lichess.") : QString());
            }
        }
        refreshButtons();
    });
    showMessage(tr("Querying Lichess…"));
    refreshButtons();
}

} // namespace zelyrachess::ui
