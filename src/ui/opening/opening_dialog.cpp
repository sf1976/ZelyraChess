#include "ui/opening/opening_dialog.h"
#include "ui/widgets/dialog_window.h"

#include "core/notation/san.h"

#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QDir>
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
#include <QPushButton>
#include <QSettings>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QtConcurrentRun>

#include <algorithm>
#include <iterator>
#include <tuple>

namespace zelyrachess::ui {
namespace {
constexpr auto bookSetting = "opening/selectedPolyglotBook_v1";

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
} // namespace

OpeningDialog::OpeningDialog(QSettings* settings, BoardGame game, SelectedDatabase database, QWidget* parent)
    : QDialog(parent), settings_(settings), boardGame_(std::move(game)), selectedDatabase_(std::move(database)),
      position_(boardGame_().position()), network_(new QNetworkAccessManager(this)), tabs_(new QTabWidget(this)) {
    enableDialogMaximizing(*this);
    setObjectName("openingWorkspace");
    setWindowTitle(tr("Opening workspace"));
    resize(860, 680);
    auto* layout = new QVBoxLayout(this);
    positionLabel_ = textLabel(this);
    positionLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    layout->addWidget(positionLabel_);
    makeBookTab();
    makeAdvisorTab();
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
    if (!previous.isEmpty()) openBook(previous);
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
    if (stop_) stop_->store(true);
    if (reply_) reply_->abort();
    QDialog::reject();
}

void OpeningDialog::showAdvisor(bool advisor) {
    tabs_->setCurrentIndex(advisor ? 1 : 0);
    showAndRaiseDialog(*this);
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

void OpeningDialog::makeAdvisorTab() {
    auto* page = new QWidget(tabs_);
    auto* layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel(tr("Book weights for the current position"), page));
    probabilities_ = table(page, {tr("Move"), tr("Weight"), tr("Book probability")}, "openingBookProbabilities");
    layout->addWidget(probabilities_, 2);
    auto* line = new QHBoxLayout;
    local_ = new QPushButton(tr("Search local database"), page);
    local_->setObjectName("openingLocalStatistics");
    online_ = new QPushButton(tr("Query Lichess"), page);
    line->addWidget(local_);
    line->addWidget(online_);
    layout->addLayout(line);
    auto* privacy = textLabel(page);
    privacy->setText(tr("Lichess receives the current position and its access token only after you choose Query Lichess."));
    layout->addWidget(privacy);
    source_ = textLabel(page);
    layout->addWidget(source_);
    stats_ = table(page, {tr("Move"), tr("Games"), tr("Wins"), tr("Draws"), tr("Losses"), tr("Unknown")}, "openingStatistics");
    layout->addWidget(stats_, 3);
    tabs_->addTab(page, tr("Opening advisor"));

    connect(local_, &QPushButton::clicked, this, &OpeningDialog::localStatistics);
    connect(online_, &QPushButton::clicked, this, &OpeningDialog::onlineStatistics);
    clearStatistics();
}

void OpeningDialog::updatePosition(const chess::Position& position) {
    if (position_.toFen() == position.toFen() && position_.isChess960() == position.isChess960()) return;
    position_ = position;
    ++positionGeneration_;
    if (reply_) reply_->abort();
    clearStatistics();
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
    probabilities_->clearContents();
    choices_.clear();
    visibleMoves_.clear();
    if (book_ && !position_.isChess960()) {
        choices_ = opening::bookChoices(*book_, position_);
        visibleMoves_ = position_.legalMoves();
    }
    const auto weighted = std::ranges::any_of(choices_, [](const auto& choice) { return choice.weight > 0; });
    bookMoves_->setRowCount(static_cast<int>(visibleMoves_.size()));
    probabilities_->setRowCount(static_cast<int>(choices_.size()));
    for (int i = 0; i < static_cast<int>(visibleMoves_.size()); ++i) {
        const auto& move = visibleMoves_[i];
        const auto choice = std::ranges::find(choices_, move, &opening::BookChoice::move);
        row(bookMoves_, i, {san(position_, move), choice == choices_.end() ? QStringLiteral("—") : number(choice->weight)});
    }
    for (int i = 0; i < static_cast<int>(choices_.size()); ++i) {
        const auto& choice = choices_[i];
        row(probabilities_, i, {san(position_, choice.move), number(choice.weight),
            weighted ? tr("%1%").arg(QLocale().toString(100 * choice.probability, 'f', 1)) : QStringLiteral("—")});
    }
    if (selected >= 0 && selected < bookMoves_->rowCount()) bookMoves_->selectRow(selected);
    refreshButtons();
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
    local_->setEnabled(ready && standard && !reply_);
    online_->setEnabled(ready && standard && !reply_ && nextOnline_.hasExpired());
    cancel_->setVisible((busy_ && !saving_) || reply_);
    cancel_->setEnabled(reply_ || (stop_ && !stop_->load()));
}

void OpeningDialog::clearStatistics() {
    stats_->setRowCount(0);
    source_->setText(position_.isChess960() ? tr("The opening advisor supports standard chess.")
                                          : tr("Statistics show wins, draws and losses for the side to move."));
}

void OpeningDialog::renderStatistics(const std::vector<opening::ObservedMove>& moves) {
    stats_->setRowCount(0);
    stats_->setRowCount(static_cast<int>(moves.size()));
    for (int i = 0; i < static_cast<int>(moves.size()); ++i) {
        const auto& entry = moves[i];
        const auto& s = entry.stats;
        row(stats_, i, {san(position_, entry.move), number(s.games), number(s.wins), number(s.draws),
                       number(s.losses), number(s.unknown)});
    }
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
    run(tr("Reading local game results…"), [file, position = position_](const auto& stop) {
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
    if (reply_ || !nextOnline_.hasExpired() || position_.isChess960()) return;
    if (onlineToken_.isEmpty()) {
        bool ok = false;
        const auto token = QInputDialog::getText(this, tr("Lichess access token"),
            tr("Create a personal token without extra permissions at lichess.org/account/oauth/token. "
               "The token is kept in memory while this window is open."),
            QLineEdit::Password, {}, &ok).trimmed();
        if (!ok) return;
        onlineToken_ = token.toUtf8();
    }
    const auto request = onlineOpeningRequest(position_, onlineToken_);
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
            const auto result = readOnlineOpeningStats(*bytes, position_);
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
