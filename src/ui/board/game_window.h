#pragma once
#include "ui/board/board.h"
#include <QFileSystemWatcher>
#include <QStackedWidget>
#include "ui/board/captured_material_bar.h"
#include "ui/board/evaluation_graph.h"
#include "ui/board/game_accuracy_report.h"
#include "ui/board/pdf_game_report.h"
#include "ui/board/share_pgn_dialog.h"
#include "ui/opening/repertoire_drill_dialog.h"
#include "ui/variants/chess_variants_dialog.h"
#include "ui/xiangqi/xiangqi_dialog.h"
#include "ui/board/position_insight_card.h"
#include "ui/board/sidebar_insights.h"
#include "ui/board/game_preset_dialog.h"
#include "ui/board/position_editor_dialog.h"
#include "ui/board/position_tests_dialog.h"
#include "ui/board/session_store.h"
#include "ui/board/update_prompt.h"
#include "ui/board/analysis_job_dialog.h"
#include "ui/board/game_compare_dialog.h"
#include "ui/board/engine_install_dialog.h"
#include "ui/board/workspace_controller.h"
#include "ui/widgets/dialog_window.h"
#include "ui/donations/support_dialog.h"
#include "ui/board/recovery_queue.h"
#include "ui/board/recovery_status.h"
#include "engine/uci/uci_process.h"
#include "engine/uci/engine_match.h"
#include "engine/uci/analysis_manager.h"
#include "engine/uci/analysis_queue.h"
#include "engine/uci/database_batch_analyzer.h"
#include "engine/uci/uci_info.h"
#include "engine/uci/engine_registry.h"
#include "analysis/analysis_annotation.h"
#include "analysis/analysis_evidence.h"
#include "analysis/game_comparison.h"
#include "analysis/move_quality.h"
#include "analysis/opponent_preparation.h"
#include "core/notation/uci.h"
#include "core/notation/game_pgn.h"
#include "services/pgn_share_protocol.h"
#include "database/shared_games_store.h"
#include "database/database.h"
#include "database/game_search.h"
#include "database/legacy_format_probe.h"
#include "database/pgn_import.h"
#include "database/position_search.h"
#include "ui/library/position_search_dialog.h"
#include "ui/board/game_sounds.h"
#include "ui/library/database_file_operations.h"
#include "ui/library/database_manager_dialog.h"
#include "ui/library/database_registry_dialog.h"
#include "ui/library/duplicate_cleanup_dialog.h"
#include "ui/library/player_encyclopedia_dialog.h"
#include "ui/library/game_search_dialog.h"
#include "ui/library/local_library_dialog.h"
#include "ui/library/online_library_dialog.h"
#include "core/game/time_control.h"
#include "packages/package_store.h"
#include "packages/package_trust_store.h"
#include "packages/package_download.h"
#include "packages/library_catalog.h"
#include "opening/opening_catalog.h"
#include "opening/opening_statistics.h"
#include "opening/repertoire.h"
#include "tablebase/syzygy.h"
#include "tablebase/optional_package.h"

#include "learning/book_library.h"
#include "learning/book_reader_store.h"
#include "learning/exam_and_diploma.h"
#include "learning/fundamentals_courses.h"
#include "learning/historical_lessons.h"
#include "learning/learner_profile.h"
#include "learning/learning_model.h"
#include "learning/tactics_library.h"
#include "learning/training_and_strategy_courses.h"
#include "ui/hardware/electronic_board_dialog.h"
#include "ui/learning/academy_dialog.h"
#include "ui/learning/exam_studio_dialog.h"
#include "ui/learning/learning_center_dialog.h"
#include "ui/online/multi_board_broadcast_dialog.h"
#include "ui/online/online_play_dialog.h"
#include "ui/opening/opening_dialog.h"
#include "ui/opening/repertoire_report_dialog.h"
#include "ui/tablebase/endgame_dialog.h"
#include "ui/tournament/lab_dialog.h"
#include "ui/training/training_dialog.h"
#include <QActionGroup>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QVersionNumber>
#include <QProcess>
#include <QPlainTextEdit>
#include <QDialogButtonBox>
#include <QDesktopServices>
#include <QClipboard>
#include <QVBoxLayout>
#include <QTextCursor>
#include <QTimer>
#include <QKeyEvent>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QTreeWidget>
#include <QDropEvent>
#include <QLabel>
#include <QStatusBar>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QIcon>
#include <QToolBar>
#include <QFileDialog>
#include <QFile>
#include <QPushButton>
#include <QSpinBox>
#include <QFileInfo>
#include <QDir>
#include <QDialog>
#include <QButtonGroup>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QSplitter>
#include <QListWidget>
#include <QFormLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QLineEdit>
#include <QInputDialog>
#include <QLocale>
#include <QMap>
#include <QCryptographicHash>
#include <QSignalBlocker>
#include <QUrl>
#include <QPointer>
#include <mutex>
#include <span>
#include <QTabWidget>
#include <QTabBar>
#include <QScrollArea>
#include <QProgressDialog>
#include <QSlider>
#include <QToolButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QTextEdit>
#include <QDateTime>
#include <QRegularExpression>
#include <QRandomGenerator>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QUuid>
#include <utility>
#include <array>
#include <cctype>
#include <algorithm>
#include <filesystem>
#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <set>
#include <map>
#include <atomic>
#include <vector>

class VariationTreeWidget : public QTreeWidget {
public:
    using ReorderHandler = std::function<void()>;
    using NavigationHandler = std::function<void(int)>;
    explicit VariationTreeWidget(QWidget* parent = nullptr) : QTreeWidget(parent) {
        setDragEnabled(true);
        setAcceptDrops(true);
        setDropIndicatorShown(true);
        setDragDropMode(QAbstractItemView::InternalMove);
        setDefaultDropAction(Qt::MoveAction);
    }
    void setReorderHandler(ReorderHandler handler) { reorderHandler_ = std::move(handler); }
    void setNavigationHandler(NavigationHandler handler) { navigationHandler_ = std::move(handler); }
protected:
    void keyPressEvent(QKeyEvent* event) override {
        if (navigationHandler_ && (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right)) {
            navigationHandler_(event->key() == Qt::Key_Left ? -1 : 1);
            event->accept();
            return;
        }
        QTreeWidget::keyPressEvent(event);
    }
    void dropEvent(QDropEvent* event) override {
        QTreeWidget::dropEvent(event);
        if (reorderHandler_) reorderHandler_();
    }
private:
    ReorderHandler reorderHandler_;
    NavigationHandler navigationHandler_;
};

class MoveFigurineDelegate : public QStyledItemDelegate {
public:
    static constexpr int FigurineRole = Qt::UserRole + 1;
    static constexpr int kMaxFigurineSize = 32;
    static constexpr int kMinFigurineSize = 20;

    explicit MoveFigurineDelegate(QObject* parent = nullptr) : QStyledItemDelegate(parent) {
        for (const char piece : std::string_view("KQRBNPkqrbnp")) {
            const bool white = piece >= 'A' && piece <= 'Z';
            const char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            icons_.emplace(piece, QIcon(QStringLiteral(":/zelyrachess/pieces/%1%2.svg")
                .arg(white ? QStringLiteral("w") : QStringLiteral("b"), QChar::fromLatin1(type))));
        }
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& source, const QModelIndex& index) const override {
        const auto pieceValue = index.data(FigurineRole);
        const auto icon = icons_.find(static_cast<char>(pieceValue.toInt()));
        if (!pieceValue.isValid() || icon == icons_.end()) {
            QStyledItemDelegate::paint(painter, source, index);
            return;
        }

        QStyleOptionViewItem option(source);
        initStyleOption(&option, index);
        QRect textRect = option.widget
            ? option.widget->style()->subElementRect(QStyle::SE_ItemViewItemText, &option, option.widget)
            : option.rect.adjusted(6, 0, -6, 0);
        int iconSide = std::min(kMaxFigurineSize, std::max(kMinFigurineSize, textRect.height() - 4));
        constexpr int gap = 6;
        const QFontMetrics metrics(option.font);
        const int textWidth = metrics.horizontalAdvance(option.text);
        if (textWidth + gap + iconSide > textRect.width()) {
            const int available = textRect.width() - textWidth - gap;
            if (available < 16) {
                QStyledItemDelegate::paint(painter, source, index);
                return;
            }
            iconSide = available;
        }

        QStyleOptionViewItem background(option);
        background.text.clear();
        if (option.widget)
            option.widget->style()->drawControl(QStyle::CE_ItemViewItem, &background, painter, option.widget);
        painter->save();
        painter->setFont(option.font);
        const bool selected = option.state.testFlag(QStyle::State_Selected);
        painter->setPen(option.palette.color(QPalette::Active, selected ? QPalette::HighlightedText : QPalette::Text));
        // Align piece figurines right-justified in a clean vertical column per move column
        const QRect iconRect(textRect.right() - iconSide + 1,
                             textRect.center().y() - iconSide / 2, iconSide, iconSide);
        const int maxTextWidth = std::max(0, iconRect.left() - gap - textRect.left());
        const QString drawnText = metrics.elidedText(option.text, Qt::ElideRight, maxTextWidth);
        painter->drawText(QRect(textRect.left(), textRect.top(), maxTextWidth, textRect.height()),
                          Qt::AlignLeft | Qt::AlignVCenter, drawnText);
        icon->second.paint(painter, iconRect, Qt::AlignCenter, QIcon::Normal, QIcon::Off);
        painter->restore();
    }

private:
    std::map<char, QIcon> icons_;
};

class ActivePageStackedWidget : public QStackedWidget {
public:
    explicit ActivePageStackedWidget(QWidget* parent = nullptr) : QStackedWidget(parent) {
        connect(this, &QStackedWidget::currentChanged, this, [this](int) {
            for (int i = 0; i < count(); ++i) {
                if (auto* w = widget(i)) {
                    w->setSizePolicy(i == currentIndex() ? QSizePolicy::Expanding : QSizePolicy::Ignored,
                                     i == currentIndex() ? QSizePolicy::Expanding : QSizePolicy::Ignored);
                }
            }
            updateGeometry();
        });
    }
    [[nodiscard]] QSize sizeHint() const override {
        return currentWidget() ? currentWidget()->sizeHint() : QStackedWidget::sizeHint();
    }
    [[nodiscard]] QSize minimumSizeHint() const override {
        return currentWidget() ? currentWidget()->minimumSizeHint() : QStackedWidget::minimumSizeHint();
    }
};

class GameWindow : public QMainWindow {
public:
    using ClockSource = std::function<std::chrono::milliseconds()>;
    explicit GameWindow(QSettings* settings = nullptr, QString recoveryPath = {}, QWidget* parent = nullptr,
                        ClockSource clockSource = {}, QString analysisQueuePath = {})
        : QMainWindow(parent), board_(new Board(this)), settings_(settings),
          analysisQueue_(analysisQueuePath.isEmpty()
              ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/analysis-queue.json")
              : std::move(analysisQueuePath)),
          analysisEvidenceStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/analysis-evidence-v1.json")),
          bookmarkStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/bookmarks-notes-v1.json")),
          bookLearner_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/opening-book-learning-v1.json")),
          learningProgressStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/learning-progress-v1.json")),
          learnerProfileStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/learner-profiles-v1.json")),
          tacticsLibrary_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/tactics-library-v1.json")),
          historicalNoteStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/historical-lesson-notes-v1.json")),
          examHistoryStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/exam-history-v1.json")),
          localBookLibrary_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/book-library")),
          bookReaderStore_(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/book-library/book-notes-v1.json")),
          sessionStore_(std::move(recoveryPath)),
          recoveryLease_(std::make_shared<zelyrachess::ui::RecoveryLease>(sessionStore_.filePath())), clockSource_(std::move(clockSource)) {
        databaseBatchAnalyzer_ = std::make_unique<zelyrachess::engine::DatabaseBatchAnalyzer>(analysisManager_, this);
        if (settings_) {
            databaseCatalog_ = settings_->value(QStringLiteral("database/catalog")).toStringList();
            selectedDatabasePath_ = settings_->value(QStringLiteral("database/selectedPath")).toString();
            engineMatchDelayMs_ = settings_->value(QStringLiteral("game/engine_match_move_delay_ms_v1"), 1000).toInt();
            dualViewShowRightSidebar_ = settings_->value(QStringLiteral("ui/dualViewShowRightSidebar_v1"), true).toBool();
            clockPlacement_ = parseClockPlacement(settings_->value(QStringLiteral("ui/clockPlacement_v1"), QStringLiteral("status_bar")).toString());
            moveListTopToBottom_ = settings_->value(QStringLiteral("ui/moveListTopToBottom_v1"), false).toBool();
            moveListShowFigurines_ = settings_->value(QStringLiteral("ui/moveListShowFigurines_v1"), true).toBool();
        }
        if (engineMatchDelayMs_ != 0 && engineMatchDelayMs_ != 250 && engineMatchDelayMs_ != 500 &&
            engineMatchDelayMs_ != 1000 && engineMatchDelayMs_ != 2000 && engineMatchDelayMs_ != 5000)
            engineMatchDelayMs_ = 1000;
        centralSplitter_ = new QSplitter(Qt::Horizontal, this);
        centralSplitter_->setObjectName(QStringLiteral("gameCentralSplitter"));
        centralSplitter_->setChildrenCollapsible(false);
        centralSplitter_->setHandleWidth(7);
        whiteViewContainer_ = new QWidget(centralSplitter_);
        whiteViewContainer_->setObjectName(QStringLiteral("whiteBoardView"));
        whiteViewContainer_->setMinimumSize(0, 0);
        auto* whiteViewLayout = new QVBoxLayout(whiteViewContainer_);
        whiteViewLayout->setContentsMargins(0, 0, 0, 0);
        whiteViewLayout->setSpacing(6);
        whiteViewHeader_ = new QWidget(whiteViewContainer_);
        whiteViewHeader_->setObjectName(QStringLiteral("dualViewWhiteHeader"));
        auto* whiteHeaderRow = new QHBoxLayout(whiteViewHeader_);
        whiteHeaderRow->setContentsMargins(6, 4, 6, 0);
        whiteViewLabel_ = new QLabel(QObject::tr("White view"), whiteViewHeader_);
        whiteViewLabel_->setObjectName(QStringLiteral("dualViewWhiteLabel"));
        whiteViewLabel_->setAlignment(Qt::AlignCenter);
        dualViewSidebarBtn_ = new QToolButton(whiteViewHeader_);
        dualViewSidebarBtn_->setObjectName(QStringLiteral("dualViewSidebarToggleButton"));
        dualViewSidebarBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QObject::connect(dualViewSidebarBtn_, &QToolButton::clicked, this, [this] {
            setDualViewShowRightSidebar(!dualViewShowRightSidebar_);
        });
        whiteHeaderRow->addStretch(1);
        whiteHeaderRow->addWidget(whiteViewLabel_);
        whiteHeaderRow->addStretch(1);
        whiteHeaderRow->addWidget(dualViewSidebarBtn_);
        whiteViewStatus_ = new QLabel(whiteViewContainer_);
        whiteViewStatus_->setObjectName(QStringLiteral("dualViewWhiteTurnStatus"));
        whiteViewStatus_->setAlignment(Qt::AlignCenter);
        whiteViewHeader_->hide();
        whiteViewStatus_->hide();
        whiteViewLayout->addWidget(whiteViewHeader_);
        gameInfoBanner_ = new QLabel(whiteViewContainer_);
        gameInfoBanner_->setObjectName(QStringLiteral("mainBoardGameInfoBanner"));
        gameInfoBanner_->setWordWrap(true);
        gameInfoBanner_->setAlignment(Qt::AlignCenter);
        gameInfoBanner_->setStyleSheet(QStringLiteral(
            "padding: 5px 10px; border-radius: 7px; background: rgba(15, 118, 110, 0.12); "
            "border: 1px solid rgba(15, 118, 110, 0.25); font-size: 9pt;"));
        gameInfoBanner_->hide();
        whiteViewLayout->addWidget(gameInfoBanner_);
        boardClockArea_ = new QWidget(whiteViewContainer_);
        boardClockArea_->setObjectName(QStringLiteral("boardClockArea"));
        boardClockGrid_ = new QGridLayout(boardClockArea_);
        boardClockGrid_->setContentsMargins(0, 0, 0, 0);
        boardClockGrid_->setSpacing(8);
        boardColumn_ = new QWidget(boardClockArea_);
        boardColumn_->setObjectName(QStringLiteral("mainBoardColumn"));
        auto* boardColumnLayout = new QVBoxLayout(boardColumn_);
        boardColumnLayout->setContentsMargins(0, 0, 0, 0);
        boardColumnLayout->setSpacing(6);
        topCapturedBar_ = new zelyrachess::ui::CapturedMaterialBar(QStringLiteral("topCapturedMaterialBar"), boardColumn_);
        boardColumnLayout->addWidget(topCapturedBar_);
        tabs_ = new QTabWidget(boardColumn_);
        tabs_->setObjectName("gameTabs");
        tabs_->setTabsClosable(true);
        tabs_->setMovable(true);
        board_->setProperty("zelyraRecoveryId", 1);
        tabs_->addTab(board_, QWidget::tr("Game %1").arg(1));
        boardColumnLayout->addWidget(tabs_, 1);
        bottomCapturedBar_ = new zelyrachess::ui::CapturedMaterialBar(QStringLiteral("bottomCapturedMaterialBar"), boardColumn_);
        boardColumnLayout->addWidget(bottomCapturedBar_);
        boardClockGrid_->addWidget(boardColumn_, 1, 1);
        boardClockGrid_->setRowStretch(1, 1);
        boardClockGrid_->setColumnStretch(1, 1);
        boardClockPanel_ = new QFrame(boardClockArea_);
        boardClockPanel_->setObjectName(QStringLiteral("boardClockPanel"));
        boardClockPanel_->setCursor(Qt::OpenHandCursor);
        boardClockPanel_->setContextMenuPolicy(Qt::CustomContextMenu);
        boardClockPanel_->setStyleSheet(QStringLiteral(
            "QFrame#boardClockPanel { border: 1px solid palette(mid); border-radius: 10px; "
            "background: palette(window); }"));
        boardClockLayout_ = new QBoxLayout(QBoxLayout::TopToBottom, boardClockPanel_);
        boardClockLayout_->setContentsMargins(8, 8, 8, 8);
        boardClockLayout_->setSpacing(8);
        clockDragGrip_ = new QLabel(QStringLiteral("⋮⋮"), boardClockPanel_);
        clockDragGrip_->setObjectName(QStringLiteral("clockDragGrip"));
        clockDragGrip_->setAlignment(Qt::AlignCenter);
        clockDragGrip_->setCursor(Qt::OpenHandCursor);
        clockDragGrip_->setStyleSheet(QStringLiteral(
            "QLabel#clockDragGrip { color: palette(mid); font-size: 10pt; font-weight: 700; "
            "padding: 0px 4px; border: none; background: transparent; }"));
        clockDragGrip_->setToolTip(QObject::tr("Drag to move clocks around the board (right, left, top, bottom) or right-click for menu"));
        boardClockPanel_->setToolTip(clockDragGrip_->toolTip());
        boardClockLayout_->addWidget(clockDragGrip_);
        boardClockPanel_->hide();
        whiteViewLayout->addWidget(boardClockArea_, 1);
        whiteViewLayout->addWidget(whiteViewStatus_);
        dualViewContainer_ = new QWidget(centralSplitter_);
        dualViewContainer_->setObjectName(QStringLiteral("dualViewBlackBoardPanel"));
        dualViewContainer_->setMinimumSize(0, 0);
        auto* dualViewLayout = new QVBoxLayout(dualViewContainer_);
        dualViewLayout->setContentsMargins(0, 0, 0, 0);
        dualViewLayout->setSpacing(6);
        dualViewHeader_ = new QWidget(dualViewContainer_);
        dualViewHeader_->setObjectName(QStringLiteral("dualViewBlackHeader"));
        auto* dualHeaderRow = new QHBoxLayout(dualViewHeader_);
        dualHeaderRow->setContentsMargins(6, 4, 6, 0);
        dualViewLabel_ = new QLabel(QObject::tr("Black view"), dualViewHeader_);
        dualViewLabel_->setObjectName(QStringLiteral("dualViewBlackLabel"));
        dualViewLabel_->setAlignment(Qt::AlignCenter);
        dualViewDetachBtn_ = new QToolButton(dualViewHeader_);
        dualViewDetachBtn_->setObjectName(QStringLiteral("dualViewDetachButton"));
        dualViewDetachBtn_->setText(QObject::tr("Move to 2nd monitor"));
        dualViewDetachBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QObject::connect(dualViewDetachBtn_, &QToolButton::clicked, this, [this] {
            setDualViewDetached(!dualViewDetached_);
        });
        dualHeaderRow->addStretch(1);
        dualHeaderRow->addWidget(dualViewLabel_);
        dualHeaderRow->addStretch(1);
        dualHeaderRow->addWidget(dualViewDetachBtn_);
        dualTopCapturedBar_ = new zelyrachess::ui::CapturedMaterialBar(QStringLiteral("dualTopCapturedMaterialBar"), dualViewContainer_);
        dualBottomCapturedBar_ = new zelyrachess::ui::CapturedMaterialBar(QStringLiteral("dualBottomCapturedMaterialBar"), dualViewContainer_);
        dualViewStatus_ = new QLabel(dualViewContainer_);
        dualViewStatus_->setObjectName(QStringLiteral("dualViewTurnStatus"));
        dualViewStatus_->setAlignment(Qt::AlignCenter);
        dualViewBoard_ = new Board(dualViewContainer_);
        dualViewBoard_->setObjectName(QStringLiteral("dualViewBlackBoard"));
        dualViewBoard_->setMinimumSize(120, 120);
        dualViewBoard_->setFlipped(true);
        dualViewBoard_->setMoveRequestHandler([this](zelyrachess::chess::Move move) {
            return requestDualViewMove('b', move);
        });
        dualViewLayout->addWidget(dualViewHeader_);
        dualViewLayout->addWidget(dualTopCapturedBar_);
        dualViewLayout->addWidget(dualViewBoard_, 1);
        dualViewLayout->addWidget(dualBottomCapturedBar_);
        dualViewLayout->addWidget(dualViewStatus_);
        centralSplitter_->addWidget(whiteViewContainer_);
        centralSplitter_->addWidget(dualViewContainer_);
        centralSplitter_->setStretchFactor(0, 1);
        centralSplitter_->setStretchFactor(1, 1);
        centralSplitter_->installEventFilter(this);
        tabs_->installEventFilter(this);
        dualViewBoard_->installEventFilter(this);
        QObject::connect(centralSplitter_, &QSplitter::splitterMoved, this, [this](int, int) {
            if (dualViewActive_ && !dualViewDetached_) syncDualViewBoardGeometry(false);
        });
        dualViewContainer_->hide();
        updateDualViewSidebarControls();
        mainCenterStack_ = new ActivePageStackedWidget(this);
        mainCenterStack_->setObjectName(QStringLiteral("mainCenterStack"));
        mainCenterStack_->addWidget(centralSplitter_);
        setCentralWidget(mainCenterStack_);
        QObject::connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
            if (index < 0) return;
            auto* next = static_cast<Board*>(tabs_->widget(index));
            if (!next || next == board_) return;
            if ((mode_ != Mode::Local || pendingEngineMatchStart_ || pendingNewGameSetup_) && board_ && tabs_->indexOf(board_) >= 0) {
                const QSignalBlocker blocker(tabs_);
                tabs_->setCurrentWidget(board_);
                return;
            }
            if (board_) {
                clearPendingPremove();
                pauseClockForTabSwitch(board_);
                board_->setMaxBoardSide(0);
            }
            board_ = next;
            if (dualViewActive_) {
                board_->setFlipped(false);
                board_->setMinimumSize(140, 140);
            }
            applyGameBoardAppearance();
            analysisManager_.stop();
            activeAnalysisRequest_ = 0;
            activeAnalysisPosition_.reset();
            activeAnalysisPositionFen_.clear();
            resetEvaluationGraphForBoard(board_);
            installBoardHandler(board_);
            activateClockForTab(board_);
            updateMoves(); updateActions(); updateModeLabel(); updateOpeningLabel(); probeCurrentPosition();
            syncDualViewFromActiveBoard();
            if (dualViewActive_) scheduleDualViewGeometrySync(true);
        });
        QObject::connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) { closeGameTab(index); });
        recoveryStatus_ = new zelyrachess::ui::RecoveryStatus(this);
        statusBar()->addPermanentWidget(recoveryStatus_);
        dock_ = new QDockWidget(QObject::tr("Move history"), this);
        dock_->setObjectName("moveHistoryDock");
        dock_->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable |
                           QDockWidget::DockWidgetFloatable);
        moves_ = new VariationTreeWidget(dock_);
        moves_->setObjectName("moveHistory");
        moves_->setAccessibleName(QObject::tr("Move history"));
        moves_->setHeaderHidden(true);
        // Keep a long main line aligned; the variation label communicates branches.
        moves_->setIndentation(0);
        moves_->setRootIsDecorated(false);
        moves_->setAlternatingRowColors(true);
        // The start marker reserves a viewport-height tail so any selected move can scroll to the top.
        moves_->setUniformRowHeights(false);
        moves_->setSelectionBehavior(QAbstractItemView::SelectItems);
        moves_->setStyleSheet(QStringLiteral("QTreeWidget { font-size: 10.5pt; } QTreeWidget::item:selected { background-color: #247a63; color: #ffffff; border-radius: 4px; }"));
        moves_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        moves_->setSelectionMode(QAbstractItemView::SingleSelection);
        moves_->setItemDelegateForColumn(1, new MoveFigurineDelegate(moves_));
        moves_->setItemDelegateForColumn(2, new MoveFigurineDelegate(moves_));
        QObject::connect(moves_->selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex& current, const QModelIndex&) {
            if (!current.isValid() || rebuildingMoves_) return;
            QVariant nodeData = current.data(Qt::UserRole);
            if (!nodeData.isValid()) {
                for (int candidate = 1; candidate < moves_->columnCount() && !nodeData.isValid(); ++candidate)
                    nodeData = current.siblingAtColumn(candidate).data(Qt::UserRole);
                if (!nodeData.isValid()) nodeData = current.siblingAtColumn(0).data(Qt::UserRole);
            }
            const auto nodeId = nodeData.toULongLong();
            const QPointer<Board> target(board_);
            const auto generation = board_->sessionGeneration();
            QTimer::singleShot(0, this, [this, nodeId, target, generation] {
                if (!rebuildingMoves_ && target && target == board_ && target->sessionGeneration() == generation &&
                    canNavigateGame()) (void)target->selectGameNode(static_cast<std::size_t>(nodeId));
            });
        });
        moves_->setReorderHandler([this] { applyVariationOrder(); });
        moves_->setNavigationHandler([this](int direction) {
            if (!canNavigateGame()) return;
            const auto node = board_->game().currentNodeId();
            if (direction < 0) {
                if (const auto parent = board_->game().parentOf(node)) (void)board_->selectGameNode(*parent);
            } else {
                const auto children = board_->game().childrenOf(node);
                if (!children.empty()) (void)board_->selectGameNode(children.front());
            }
        });
        auto* moveHistoryContainer = new QWidget(dock_);
        auto* moveHistoryLayout = new QVBoxLayout(moveHistoryContainer);
        moveHistoryLayout->setContentsMargins(0, 0, 0, 0);
        moveHistoryLayout->setSpacing(4);
        auto* moveListControlsRow = new QHBoxLayout();
        moveListControlsRow->setContentsMargins(4, 4, 4, 2);
        moveListControlsRow->setSpacing(6);
        moveListOrderBtn_ = new QToolButton(moveHistoryContainer);
        moveListOrderBtn_->setObjectName(QStringLiteral("moveListOrderButton"));
        moveListOrderBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        moveListOrderBtn_->setMinimumHeight(26);
        moveListOrderBtn_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        QObject::connect(moveListOrderBtn_, &QToolButton::clicked, this, [this] {
            setMoveListTopToBottom(!moveListTopToBottom_);
        });
        moveListStyleBtn_ = new QToolButton(moveHistoryContainer);
        moveListStyleBtn_->setObjectName(QStringLiteral("moveListStyleButton"));
        moveListStyleBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        moveListStyleBtn_->setMinimumHeight(26);
        moveListStyleBtn_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        QObject::connect(moveListStyleBtn_, &QToolButton::clicked, this, [this] {
            setMoveListShowFigurines(!moveListShowFigurines_);
        });
        moveListControlsRow->addWidget(moveListOrderBtn_);
        moveListControlsRow->addStretch(1);
        moveListControlsRow->addWidget(moveListStyleBtn_);
        moveHistoryLayout->addLayout(moveListControlsRow);
        moves_->setContextMenuPolicy(Qt::CustomContextMenu);
        QObject::connect(moves_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
            if (moveListDisplayMenu_) moveListDisplayMenu_->exec(moves_->viewport()->mapToGlobal(pos));
        });
        moveHistoryLayout->addWidget(moves_, 1);

        moveNoteLabel_ = new QLabel(QObject::tr("Move note:"), moveHistoryContainer);
        moveNoteLabel_->setObjectName(QStringLiteral("moveNoteLabel"));
        moveNoteLabel_->setStyleSheet(QStringLiteral("font-weight: 600; padding: 2px 4px 0 4px;"));
        moveHistoryLayout->addWidget(moveNoteLabel_);

        moveNoteEdit_ = new QPlainTextEdit(moveHistoryContainer);
        moveNoteEdit_->setObjectName(QStringLiteral("moveNoteEdit"));
        moveNoteEdit_->setMaximumHeight(68);
        moveNoteEdit_->setPlaceholderText(QObject::tr("Add a personal note for the current move…"));
        QObject::connect(moveNoteEdit_, &QPlainTextEdit::textChanged, this, [this] {
            if (!board_ || updatingMoveNote_) return;
            const std::size_t nodeId = board_->game().currentNodeId();
            const QString text = moveNoteEdit_->toPlainText().trimmed();
            if (text.isEmpty()) {
                nodeMoveNotes_.erase(nodeId);
            } else {
                nodeMoveNotes_[nodeId] = text;
            }
            updateMoveNoteIndicator(nodeId);
        });
        moveHistoryLayout->addWidget(moveNoteEdit_);

        dock_->setWidget(moveHistoryContainer);
        addDockWidget(Qt::RightDockWidgetArea, dock_);

        engineDock_ = new QDockWidget(QObject::tr("Engine analysis"), this);
        engineDock_->setObjectName("engineAnalysisDock");
        auto* enginePanel = new QWidget(engineDock_);
        enginePanel->setObjectName("enginePanel");
        auto* engineLayout = new QVBoxLayout(enginePanel);
        engineLayout->setContentsMargins(8, 8, 8, 8);
        engineLayout->setSpacing(0);
        engineStatus_ = new QLabel(QObject::tr("No engine selected"), enginePanel);
        engineStatus_->setObjectName("engineStatus");
        engineStatus_->setWordWrap(true);
        engineScore_ = new QLabel(QObject::tr("No analysis yet"), enginePanel);
        engineScore_->setObjectName("engineScore");
        engineScore_->setWordWrap(true);
        engineScore_->setMinimumWidth(0);
        engineScore_->setAccessibleName(QObject::tr("Engine evaluation"));
        engineMetrics_ = new QLabel(enginePanel);
        engineMetrics_->setObjectName("engineMetrics");
        engineMetrics_->setWordWrap(true);
        engineMetrics_->setMinimumWidth(0);
        enginePv_ = new QLabel(enginePanel);
        enginePv_->setObjectName("enginePrincipalVariation");
        enginePv_->setTextFormat(Qt::RichText);
        enginePv_->setWordWrap(true);
        enginePv_->setMinimumWidth(0);
        enginePv_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        enginePv_->hide();
        tablebaseStatus_ = new QLabel(QObject::tr("Syzygy tablebases are not configured"), enginePanel);
        tablebaseStatus_->setObjectName("tablebaseStatus");
        tablebaseStatus_->setWordWrap(true);
        tablebaseStatus_->setMinimumWidth(0);
        evaluationGraph_ = new zelyrachess::ui::EvaluationGraph(enginePanel);
        evaluationGraph_->setNodeSelectionHandler([this](std::size_t nodeId) {
            if (canNavigateGame()) (void)board_->selectGameNode(nodeId);
        });
        liveEvaluationGraph_ = new zelyrachess::ui::EvaluationGraph(enginePanel);
        liveEvaluationGraph_->setObjectName(QStringLiteral("liveEvaluationGraph"));
        liveEvaluationGraph_->setMinimumHeight(140);
        liveEvaluationGraph_->setMaximumHeight(170);
        liveEvaluationGraph_->setNodeSelectionHandler([this](std::size_t nodeId) {
            if (canNavigateGame()) (void)board_->selectGameNode(nodeId);
        });
        analysisTree_ = new QTreeWidget(enginePanel);
        analysisTree_->setObjectName("multiEngineAnalysis");
        analysisTree_->setHeaderLabels({QObject::tr("Analysis engine and lines"), QObject::tr("Evaluation")});
        analysisTree_->setRootIsDecorated(true);
        analysisTree_->setAlternatingRowColors(true);
        analysisTree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        analysisTree_->setTextElideMode(Qt::ElideRight);
        analysisTree_->header()->setSectionResizeMode(QHeaderView::Stretch);
        analysisTree_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        analysisTree_->setMinimumHeight(120);
        QObject::connect(analysisTree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int) {
            playAnalysisVariation(item);
        });
        engineOutputDock_ = new QDockWidget(QWidget::tr("Engine log"), this);
        engineOutputDock_->setObjectName("engineOutputDock");
        engineOutput_ = new QPlainTextEdit(engineOutputDock_);
        engineOutput_->setObjectName("engineOutput");
        engineOutput_->setReadOnly(true);
        engineOutput_->document()->setMaximumBlockCount(400);
        engineOutputDock_->setWidget(engineOutput_);
        auto* engineControls = engineControlGroup_ = new QGroupBox(QWidget::tr("Position analysis controls"), enginePanel);
        engineControls->setObjectName("engineActionGroup");
        auto* controlsLayout = new QGridLayout(engineControls);
        engineActionsLayout_ = controlsLayout;
        controlsLayout->setObjectName(QStringLiteral("engineActionsLayout"));
        controlsLayout->setContentsMargins(6, 6, 6, 6);
        controlsLayout->setSpacing(6);
        chooseEngine_ = new QToolButton(engineControls);
        chooseEngine_->setText(QObject::tr("Choose engine…"));
        chooseEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        chooseEngine_->setToolTip(chooseEngine_->text());
        chooseEngine_->setAccessibleName(chooseEngine_->text());
        analyzeEngine_ = new QToolButton(engineControls);
        analyzeEngine_->setText(QObject::tr("Analyze position"));
        analyzeEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        analyzeEngine_->setToolTip(analyzeEngine_->text());
        analyzeEngine_->setAccessibleName(analyzeEngine_->text());
        analyzeEngine_->setObjectName("analyzeEngineButton");
        stopEngine_ = new QToolButton(engineControls);
        stopEngine_->setText(QObject::tr("Stop"));
        stopEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        stopEngine_->setToolTip(stopEngine_->text());
        stopEngine_->setAccessibleName(stopEngine_->text());
        stopEngine_->setObjectName("stopEngineButton");
        depth_ = new QSpinBox(engineControls); depth_->setObjectName("analysisDepth"); depth_->setRange(1,64); depth_->setValue(16);
        depth_->setPrefix(QObject::tr("Depth "));
        depth_->setMinimumHeight(30);
        continuousAnalysis_ = new QCheckBox(QObject::tr("Continuous"),engineControls);
        continuousAnalysis_->setObjectName("continuousAnalysis");
        autoLiveAnalysis_ = new QCheckBox(QObject::tr("Live +5/−5 graph"), engineControls);
        autoLiveAnalysis_->setToolTip(QObject::tr("Auto-analyze every move for the live +5/−5 evaluation graph"));
        autoLiveAnalysis_->setObjectName(QStringLiteral("autoLiveAnalysisCheck"));
        const bool defaultAutoLive = (QGuiApplication::platformName() != QLatin1String("offscreen"));
        if (settings_) {
            autoLiveAnalysis_->setChecked(settings_->value(QStringLiteral("engine/auto_live_graph_v1"), defaultAutoLive).toBool());
        } else {
            autoLiveAnalysis_->setChecked(defaultAutoLive);
        }
        liveAnalysisTimer_ = new QTimer(this);
        liveAnalysisTimer_->setSingleShot(true);
        liveAnalysisTimer_->setInterval(120);
        QObject::connect(liveAnalysisTimer_, &QTimer::timeout, this, [this] {
            if (!autoLiveAnalysis_ || !autoLiveAnalysis_->isChecked() || !board_) return;
            if (board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) return;
            if (engineProgram_.isEmpty()) {
                const auto profiles = availableEngineProfiles();
                if (!profiles.isEmpty()) {
                    engineProgram_ = profiles.front().program;
                    engineArguments_ = profiles.front().arguments;
                    engineStatus_->setText(profiles.front().name);
                }
            }
            if (!engineProgram_.isEmpty()) {
                analyzePosition();
            }
        });
        QObject::connect(autoLiveAnalysis_, &QCheckBox::toggled, this, [this](bool enabled) {
            if (settings_) settings_->setValue(QStringLiteral("engine/auto_live_graph_v1"), enabled);
            if (enabled) {
                liveAnalysisTimer_->start(40);
            } else {
                liveAnalysisTimer_->stop();
                if (engine_.isSearching()) (void)engine_.stopSearch();
            }
        });
        controlsLayout->addWidget(analyzeEngine_, 0, 0);
        controlsLayout->addWidget(stopEngine_, 0, 1);
        controlsLayout->addWidget(chooseEngine_, 1, 0);
        controlsLayout->addWidget(depth_, 1, 1);
        controlsLayout->addWidget(continuousAnalysis_, 2, 0);
        controlsLayout->addWidget(autoLiveAnalysis_, 2, 1);
        controlsLayout->setColumnStretch(0, 1);
        controlsLayout->setColumnStretch(1, 1);
        auto* engineSelectionControls = engineSelectionGroup_ = new QGroupBox(QWidget::tr("Analysis engines"), enginePanel);
        engineSelectionControls->setObjectName("analysisEngineGroup");
        auto* engineSelectionLayout = analysisEngineActionsLayout_ = new QGridLayout(engineSelectionControls);
        engineSelectionLayout->setObjectName(QStringLiteral("analysisEngineActionsLayout"));
        engineSelectionLayout->setContentsMargins(0, 0, 0, 0);
        engineSelectionLayout->setSpacing(6);

        auto* analysisControls = gameAnalysisGroup_ = new QGroupBox(QWidget::tr("Game analysis controls"), enginePanel);
        analysisControls->setObjectName("gameAnalysisGroup");
        auto* analysisControlsLayout = new QGridLayout(analysisControls);
        analysisActionsLayout_ = analysisControlsLayout;
        analysisControlsLayout->setObjectName(QStringLiteral("analysisActionsLayout"));
        analysisControlsLayout->setContentsMargins(0, 0, 0, 0);
        analysisControlsLayout->setSpacing(6);
        addAnalysisEngine_ = new QToolButton(engineSelectionControls);
        addAnalysisEngine_->setText(QObject::tr("Add analysis engine…"));
        addAnalysisEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        addAnalysisEngine_->setToolTip(addAnalysisEngine_->text());
        addAnalysisEngine_->setAccessibleName(addAnalysisEngine_->text());
        addAnalysisEngine_->setObjectName("addAnalysisEngineButton");
        removeAnalysisEngine_ = new QToolButton(engineSelectionControls);
        removeAnalysisEngine_->setText(QObject::tr("Remove engine"));
        removeAnalysisEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        removeAnalysisEngine_->setToolTip(removeAnalysisEngine_->text());
        removeAnalysisEngine_->setAccessibleName(removeAnalysisEngine_->text());
        removeAnalysisEngine_->setObjectName("removeAnalysisEngineButton");
        analyzeWithEngines_ = new QToolButton(analysisControls);
        analyzeWithEngines_->setText(QObject::tr("Analyze with engines"));
        analyzeWithEngines_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        analyzeWithEngines_->setToolTip(analyzeWithEngines_->text());
        analyzeWithEngines_->setAccessibleName(analyzeWithEngines_->text());
        analyzeWithEngines_->setObjectName("analyzeWithEnginesButton");
        analyzeFullGame_ = new QToolButton(analysisControls);
        analyzeFullGame_->setText(QObject::tr("Analyze full game"));
        analyzeFullGame_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        analyzeFullGame_->setToolTip(analyzeFullGame_->text());
        analyzeFullGame_->setAccessibleName(analyzeFullGame_->text());
        analyzeFullGame_->setObjectName("analyzeFullGameButton");
        stopAnalyses_ = new QToolButton(analysisControls);
        stopAnalyses_->setText(QObject::tr("Stop analyses"));
        stopAnalyses_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        stopAnalyses_->setToolTip(QObject::tr("Pause analysis"));
        stopAnalyses_->setAccessibleName(QObject::tr("Pause analysis"));
        stopAnalyses_->setObjectName("stopAnalysesButton");
        stopAnalyses_->setText(QObject::tr("Pause analysis"));
        resumeFullGame_ = new QToolButton(analysisControls);
        resumeFullGame_->setText(QObject::tr("Resume full-game analysis"));
        resumeFullGame_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        resumeFullGame_->setToolTip(resumeFullGame_->text());
        resumeFullGame_->setAccessibleName(resumeFullGame_->text());
        resumeFullGame_->setObjectName("resumeFullGameAnalysisButton");
        resumeFullGame_->setEnabled(false);
        analysisMultiPv_ = new QSpinBox(engineSelectionControls);
        analysisMultiPv_->setObjectName("multiEngineMultiPv");
        analysisMultiPv_->setRange(1,8);
        analysisMultiPv_->setPrefix(QObject::tr("Lines "));
        engineSelectionLayout->addWidget(addAnalysisEngine_, 0, 0);
        engineSelectionLayout->addWidget(removeAnalysisEngine_, 0, 1);
        engineSelectionLayout->addWidget(analysisMultiPv_, 1, 0);
        engineSelectionLayout->addWidget(analyzeWithEngines_, 1, 1);
        analysisControlsLayout->addWidget(analyzeFullGame_, 0, 0, 1, 2);
        analysisControlsLayout->addWidget(stopAnalyses_, 1, 0);
        analysisControlsLayout->addWidget(resumeFullGame_, 1, 1);
        for (auto* control : {chooseEngine_, analyzeEngine_, stopEngine_, addAnalysisEngine_, removeAnalysisEngine_,
                              analyzeWithEngines_, analyzeFullGame_, stopAnalyses_, resumeFullGame_}) {
            control->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            control->setMinimumHeight(30);
            control->setToolButtonStyle(Qt::ToolButtonTextOnly);
        }
        analysisWorkspace_ = new QTabWidget(enginePanel);
        analysisWorkspace_->setObjectName(QStringLiteral("analysisWorkspace"));
        analysisWorkspace_->setDocumentMode(true);
        analysisWorkspace_->setUsesScrollButtons(true);
        analysisWorkspace_->setMovable(false);
        analysisWorkspace_->setMinimumSize(0, 0);
        auto* positionPage = new QWidget(analysisWorkspace_);
        positionPage->setObjectName(QStringLiteral("positionAnalysisTab"));
        positionPage->setMinimumSize(0, 0);
        auto* positionLayout = positionLayout_ = new QVBoxLayout(positionPage);
        positionLayout->setContentsMargins(8, 6, 8, 8);
        positionLayout->setSpacing(8);

        customizeRightPanelButton_ = new QToolButton(analysisWorkspace_);
        customizeRightPanelButton_->setObjectName(QStringLiteral("customizeRightPanelButton"));
        customizeRightPanelButton_->setText(QStringLiteral("⚙"));
        customizeRightPanelButton_->setToolTip(QObject::tr("Customize right sidebar…"));
        customizeRightPanelButton_->setAccessibleName(QObject::tr("Customize right sidebar…"));
        customizeRightPanelButton_->setAutoRaise(true);
        customizeRightPanelButton_->setFixedSize(28, 26);
        customizeRightPanelButton_->setStyleSheet(QStringLiteral("font-size: 13pt; padding: 0;"));
        QObject::connect(customizeRightPanelButton_, &QToolButton::clicked, this, [this] { customizeRightPanelLayout(); });
        analysisWorkspace_->setCornerWidget(customizeRightPanelButton_, Qt::TopRightCorner);

        // Graphical real-time Position Telemetry & Advantage Gauge Card
        positionInsightCard_ = new zelyrachess::ui::PositionInsightCard(positionPage);

        auto* engineSummary = engineSummaryCard_ = new QFrame(positionPage);
        engineSummary->setObjectName(QStringLiteral("engineSummaryCard"));
        auto* summaryLayout = new QVBoxLayout(engineSummary);
        summaryLayout->setContentsMargins(10, 8, 10, 8);
        summaryLayout->setSpacing(6);
        auto* topSummaryRow = new QHBoxLayout();
        topSummaryRow->setContentsMargins(0, 0, 0, 0);
        topSummaryRow->setSpacing(8);
        rightPanelMultiPvCombo_ = new QComboBox(engineSummary);
        rightPanelMultiPvCombo_->setObjectName(QStringLiteral("rightPanelMultiPvCombo"));
        for (int n = 1; n <= 5; ++n) {
            rightPanelMultiPvCombo_->addItem(
                n == 1 ? QObject::tr("1 line") : QObject::tr("%1 lines").arg(n), n);
        }
        rightPanelMultiPvCombo_->setMinimumWidth(112);
        rightPanelMultiPvCombo_->setFixedHeight(32);
        rightPanelMultiPvCombo_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        const int initialRightMultiPv = (settings_ && settings_->contains(QStringLiteral("engine/limits/multipv_v1")))
            ? std::clamp(zelyrachess::engine::ResourceLimits::load(*settings_).multiPv, 1, 5)
            : 3;
        rightPanelMultiPvCombo_->setCurrentIndex(initialRightMultiPv - 1);
        rightPanelMultiPvCombo_->setToolTip(QObject::tr("Number of parallel engine analysis lines shown in this panel (1–5)"));
        QObject::connect(rightPanelMultiPvCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int idx) {
            if (idx < 0 || !rightPanelMultiPvCombo_) return;
            const int lines = std::clamp(rightPanelMultiPvCombo_->itemData(idx).toInt(), 1, 5);
            const int previousShown = static_cast<int>(enginePvLines_.size());
            if (settings_) {
                auto lim = zelyrachess::engine::ResourceLimits::load(*settings_);
                lim.multiPv = lines;
                lim.save(*settings_);
            }
            for (auto it = enginePvLines_.begin(); it != enginePvLines_.end(); ) {
                if (it->first > lines) it = enginePvLines_.erase(it);
                else ++it;
            }
            for (auto it = enginePvBestMoves_.begin(); it != enginePvBestMoves_.end(); ) {
                if (it->first > lines) it = enginePvBestMoves_.erase(it);
                else ++it;
            }
            refreshEnginePvDisplay();
            if (engine_.state() == zelyrachess::engine::UciProcess::State::Ready) {
                const bool wasSearching = engine_.isSearching();
                if (wasSearching) {
                    pendingRestartPositionAnalysis_ = true;
                    (void)engine_.stopSearch();
                } else {
                    applyRightPanelMultiPvToEngine();
                    // If a position was already analyzed (or more lines are now requested), immediately re-analyze so new lines populate!
                    if ((engineAnalyzedPosition_.has_value() || lines > previousShown) &&
                        !fairPlayEngineLocked_ && !gamePaused_ && clockResult_.isEmpty()) {
                        analyzePosition();
                    }
                }
            }
        });
        topSummaryRow->addWidget(engineScore_, 0);
        topSummaryRow->addStretch(1);
        topSummaryRow->addWidget(rightPanelMultiPvCombo_, 0);
        summaryLayout->addLayout(topSummaryRow);
        engineStatus_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        summaryLayout->addWidget(engineStatus_);
        engineMetrics_->setStyleSheet(QStringLiteral("font-size: 9pt; opacity: 0.80;"));
        summaryLayout->addWidget(engineMetrics_);
        summaryLayout->addWidget(enginePv_);
        engineControlsCard_ = engineControls;

        // Studio Quick-Launch Card (gives new users instant 1-click access to all flagship features)
        auto* quickCard = positionQuickActionsCard_ = new QFrame(positionPage);
        quickCard->setObjectName(QStringLiteral("positionQuickActionsCard"));
        auto* quickLayout = new QVBoxLayout(quickCard);
        quickLayout->setContentsMargins(12, 10, 12, 10);
        quickLayout->setSpacing(7);
        auto* quickTitle = new QLabel(QObject::tr("Studio Quick Access"), quickCard);
        quickTitle->setObjectName(QStringLiteral("positionQuickActionsTitle"));
        quickLayout->addWidget(quickTitle);
        auto* quickGrid = new QGridLayout();
        quickGrid->setContentsMargins(0, 0, 0, 0);
        quickGrid->setSpacing(6);
        auto makeQuickBtn = [&](const QString& objName, const QString& label, const QString& targetActionName) {
            auto* btn = new QToolButton(quickCard);
            btn->setObjectName(objName);
            btn->setText(label);
            btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            QObject::connect(btn, &QToolButton::clicked, this, [this, targetActionName] {
                if (auto* act = findChild<QAction*>(targetActionName)) act->trigger();
            });
            return btn;
        };
        quickGrid->addWidget(makeQuickBtn(QStringLiteral("quickLearningCenterBtn"), QObject::tr("Learning Center"), QStringLiteral("actionLearningCenter")), 0, 0);
        quickGrid->addWidget(makeQuickBtn(QStringLiteral("quickOpeningAdvisorBtn"), QObject::tr("Opening Advisor"), QStringLiteral("actionOpeningAdvisor")), 0, 1);
        quickGrid->addWidget(makeQuickBtn(QStringLiteral("quickTrainingStudioBtn"), QObject::tr("Training Studio"), QStringLiteral("actionTrainingStudio")), 1, 0);
        quickGrid->addWidget(makeQuickBtn(QStringLiteral("quickPositionEditorBtn"), QObject::tr("Position Editor"), QStringLiteral("actionEditPosition")), 1, 1);
        quickGrid->addWidget(makeQuickBtn(QStringLiteral("quickOnlinePlayBtn"), QObject::tr("Online Play (FICS / Lichess)"), QStringLiteral("actionOnlinePlay")), 2, 0, 1, 2);
        quickLayout->addLayout(quickGrid);

        loadRightPanelLayoutSettings();
        applyRightPanelLayout();

        auto* gamePage = new QWidget(analysisWorkspace_);
        gamePage->setObjectName(QStringLiteral("gameAnalysisTab"));
        gamePage->setMinimumSize(0, 0);
        auto* gameLayout = new QVBoxLayout(gamePage);
        gameLayout->setContentsMargins(8, 9, 8, 8);
        gameLayout->setSpacing(9);
        gameAnalysisNoEngineHint_ = new QLabel(
            QObject::tr("No analysis engine loaded yet. Open the \"Engines\" tab or \"Manage engines…\" to add one (e.g. Stockfish)."),
            gamePage);
        gameAnalysisNoEngineHint_->setObjectName(QStringLiteral("gameAnalysisNoEngineHint"));
        gameAnalysisNoEngineHint_->setWordWrap(true);
        gameAnalysisNoEngineHint_->setStyleSheet(QStringLiteral(
            "background: rgba(245, 158, 11, 0.14); border: 1px solid rgba(245, 158, 11, 0.4); border-radius: 8px; padding: 7px 10px; font-size: 9pt;"));
        gameLayout->addWidget(gameAnalysisNoEngineHint_);
        gameLayout->addWidget(analysisControls);
        evaluationGraph_->setMinimumHeight(170);
        gameLayout->addWidget(evaluationGraph_, 1);

        auto* enginesPage = new QWidget(analysisWorkspace_);
        enginesPage->setObjectName(QStringLiteral("analysisEnginesTab"));
        enginesPage->setMinimumSize(0, 0);
        auto* enginesLayout = new QVBoxLayout(enginesPage);
        enginesLayout->setContentsMargins(8, 9, 8, 8);
        enginesLayout->setSpacing(9);
        analysisEnginesHint_ = new QLabel(QWidget::tr("The selected engine appears here while analyzing. Add engines to compare evaluations and principal variations."), enginesPage);
        analysisEnginesHint_->setObjectName(QStringLiteral("analysisEnginesHint"));
        analysisEnginesHint_->setWordWrap(true);
        enginesLayout->addWidget(analysisEnginesHint_);
        enginesLayout->addWidget(engineSelectionControls);
        enginesLayout->addWidget(analysisTree_, 1);

        analysisWorkspace_->addTab(positionPage, QWidget::tr("Position"));
        analysisWorkspace_->addTab(gamePage, QWidget::tr("Game"));
        analysisWorkspace_->addTab(enginesPage, QWidget::tr("Engines"));
        QObject::connect(analysisWorkspace_, &QTabWidget::currentChanged, this, [this](int index) {
            if (settings_ && index >= 0) settings_->setValue(QStringLiteral("ui/analysisWorkspaceTab_v1"), index);
        });
        engineLayout->addWidget(analysisWorkspace_);
        auto* engineScroll = new QScrollArea(engineDock_);
        engineScroll->setObjectName(QStringLiteral("engineAnalysisScrollArea"));
        engineScroll->setWidgetResizable(true);
        engineScroll->setFrameShape(QFrame::NoFrame);
        engineScroll->setMinimumSize(0, 0);
        engineScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        enginePanel->setMinimumSize(0, 0);
        engineScroll->setWidget(enginePanel);
        engineDock_->setWidget(engineScroll);
        engineDock_->installEventFilter(this);
        engineScroll->viewport()->installEventFilter(this);
        reflowEngineActions();
        addDockWidget(Qt::RightDockWidgetArea, engineDock_);
        splitDockWidget(engineDock_, dock_, Qt::Vertical);
        addDockWidget(Qt::BottomDockWidgetArea, engineOutputDock_);
        engineOutputDock_->hide();
        fileMenu_ = menuBar()->addMenu(QObject::tr("File"));
        fileMenu_->setObjectName("fileMenu");
        databaseMenu_ = menuBar()->addMenu(QObject::tr("Database"));
        databaseMenu_->setObjectName("databaseMenu");
        updateDatabaseMenu();
        engineMenu_ = menuBar()->addMenu(QObject::tr("Engine"));
        engineMenu_->setObjectName("engineMenu");
        enginePlayMenu_ = engineMenu_->addMenu(QObject::tr("Play and tournaments"));
        enginePlayMenu_->setObjectName("enginePlayMenu");
        engineAnalysisMenu_ = engineMenu_->addMenu(QObject::tr("Analysis"));
        engineAnalysisMenu_->setObjectName("engineAnalysisMenu");
        engineManageMenu_ = engineMenu_->addMenu(QObject::tr("Engine management"));
        engineManageMenu_->setObjectName("engineManageMenu");
        engineOpeningMenu_ = engineMenu_->addMenu(QObject::tr("Opening and endgame"));
        engineOpeningMenu_->setObjectName("engineOpeningMenu");
        openingBookAction_ = engineOpeningMenu_->addAction(QObject::tr("Manage opening book…"), this,
            [this] { showOpeningWorkspace(false); });
        openingBookAction_->setObjectName("actionManageOpeningBook");
        openingAdvisorAction_ = engineOpeningMenu_->addAction(QObject::tr("Opening advisor…"), this,
            [this] { showOpeningWorkspace(true); });
        openingAdvisorAction_->setObjectName("actionOpeningAdvisor");
        openingResearchAction_ = engineOpeningMenu_->addAction(QObject::tr("Opening tree & repertoire reports…"), this, [this] { showOpeningResearch(); });
        repertoireDrillAction_ = engineOpeningMenu_->addAction(QObject::tr("Opening repertoire drill trainer…"), this, [this] { openRepertoireDrill(); });
        repertoireDrillAction_->setObjectName(QStringLiteral("actionRepertoireDrill"));
        openingResearchAction_->setObjectName("actionOpeningResearch");
        endgameAction_ = engineOpeningMenu_->addAction(QObject::tr("Endgame explorer…"), this,
            [this] { showEndgameExplorer(); });
        endgameAction_->setObjectName("actionEndgameExplorer");
        manageTablebasesAction_ = engineOpeningMenu_->addAction(QObject::tr("Manage Syzygy tablebases…"), this,
            [this] { manageSyzygyTablebases(); });
        manageTablebasesAction_->setObjectName("actionManageSyzygyTablebases");
        playEngineAction_ = enginePlayMenu_->addAction(QObject::tr("Play against engine…"), this, [this] { startEngineGame(); });
        playEngineAction_->setObjectName("actionPlayAgainstEngine");
        playEngineAction_->setEnabled(true);
        moveEngineNowAction_ = enginePlayMenu_->addAction(QObject::tr("Move now"), this, [this] { moveEngineNow(); });
        moveEngineNowAction_->setObjectName("actionMoveEngineNow");
        moveEngineNowAction_->setCheckable(true);
        moveEngineNowAction_->setEnabled(false);
        engineMatchAction_ = enginePlayMenu_->addAction(QObject::tr("Engine vs. engine…"), this, [this] { chooseEngineMatch(); });
        engineMatchAction_->setObjectName("actionEngineMatch");
        tournamentLabAction_ = enginePlayMenu_->addAction(QObject::tr("Engine laboratory…"), this, [this] {
            if (auto* existing = findChild<zelyrachess::ui::LabDialog*>()) {
                existing->showNormal();
                existing->raise();
                existing->activateWindow();
                return;
            }
            auto* dialog = new zelyrachess::ui::LabDialog(availableEngineProfiles(), this,
                [this](const QByteArray& pgn, QString* error) {
                    auto loaded = buildGameFromPgn({pgn.constData(), static_cast<std::size_t>(pgn.size())});
                    if (!loaded.game) {
                        if (error) *error = loaded.error;
                        return false;
                    }
                    return openGameInNewTab(std::move(*loaded.game), error);
                });
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->show();
        });
        tournamentLabAction_->setObjectName("actionEngineLaboratory");
        trainingStudioAction_ = enginePlayMenu_->addAction(QObject::tr("Training studio…"), this, [this] {
            showTrainingStudio();
        });
        trainingStudioAction_->setObjectName("actionTrainingStudio");
        learningCenterAction_ = enginePlayMenu_->addAction(QObject::tr("Learning center…"), this, [this] { showLearningCenter(); });
        learningCenterAction_->setObjectName("actionLearningCenter");
        academyModeAction_ = enginePlayMenu_->addAction(QObject::tr("Coach, School & Club mode…"), this, [this] { showAcademyMode(); });
        academyModeAction_->setObjectName(QStringLiteral("actionAcademyMode"));
        examStudioAction_ = enginePlayMenu_->addAction(QObject::tr("Exam editor & exam mode…"), this, [this] { showExamStudio(); });
        examStudioAction_->setObjectName(QStringLiteral("actionExamStudio"));
        stopEngineMatchAction_ = enginePlayMenu_->addAction(QObject::tr("Stop engine match"), this, [this] { stopEngineMatch(); });
        stopEngineMatchAction_->setObjectName("actionStopEngineMatch");
        stopEngineMatchAction_->setEnabled(false);
        chooseEngineAction_=engineManageMenu_->addAction(chooseEngine_->text(),this,[this] { chooseEngine(); });
        chooseEngineAction_->setObjectName("actionChooseEngine");
        manageEnginesAction_ = engineManageMenu_->addAction(QObject::tr("Manage engines…"), this, [this] { showEngineManager(); });
        manageEnginesAction_->setObjectName("actionManageEngines");
        analyzeEngineAction_=engineAnalysisMenu_->addAction(analyzeEngine_->text(),this,[this] { analyzePosition(); });
        analyzeEngineAction_->setObjectName("actionAnalyzeEngine");
        stopEngineAction_=engineAnalysisMenu_->addAction(stopEngine_->text(),this,[this] { engine_.stopSearch(); });
        stopEngineAction_->setObjectName("actionStopAnalysis");
        analyzeWithEnginesAction_ = engineAnalysisMenu_->addAction(QObject::tr("Analyze with engines"), this,
            [this] { analyzeWithEngines(); });
        analyzeWithEnginesAction_->setObjectName("actionAnalyzeWithEngines");
        analyzeFullGameAction_ = engineAnalysisMenu_->addAction(QObject::tr("Analyze full game"), this,
            [this] { analyzeFullGame(); });
        analyzeFullGameAction_->setObjectName("actionAnalyzeFullGame");
        configureAnalysisJobAction_ = engineAnalysisMenu_->addAction(QObject::tr("Configure analysis job…"), this,
            [this] { configureAndStartAnalysisJob(); });
        configureAnalysisJobAction_->setObjectName("actionConfigureAnalysisJob");
        switchAnalysisEngineAction_ = engineAnalysisMenu_->addAction(QObject::tr("Switch analysis engine…"), this,
            [this] { switchSelectedAnalysisEngine(); });
        switchAnalysisEngineAction_->setObjectName("actionSwitchAnalysisEngine");
        pauseAnalysisAction_ = engineAnalysisMenu_->addAction(QObject::tr("Pause analysis"), this,
            [this] { stopMultiEngineAnalysis(); });
        pauseAnalysisAction_->setObjectName("actionPauseAnalysis");
        resumeFullGameAnalysisAction_ = engineAnalysisMenu_->addAction(QObject::tr("Resume full-game analysis"), this,
            [this] { resumeFullGameAnalysis(); });
        resumeFullGameAnalysisAction_->setObjectName("actionResumeFullGameAnalysis");
        engineOptionsAction_=engineManageMenu_->addAction(QObject::tr("Engine options…"),this,[this] { showEngineOptions(); });
        engineOptionsAction_->setObjectName("actionEngineOptions");
        engineOptionsAction_->setEnabled(false);
        cancelAnalysisQueueAction_ = engineAnalysisMenu_->addAction(QObject::tr("Cancel full-game analysis"), this, [this] {
            cancelFullGameAnalysis(tr("Full-game analysis cancelled."));
        });
        cancelAnalysisQueueAction_->setObjectName("actionCancelAnalysisQueue");
        cancelAnalysisQueueAction_->setEnabled(false);
        engineAnalysisMenu_->addSeparator();
        analyzeDatabaseAction_ = engineAnalysisMenu_->addAction(QObject::tr("Analyze database…"), this, [this] { analyzeDatabase(); });
        analyzeDatabaseAction_->setObjectName("actionAnalyzeDatabase");
        analyzeDatabaseAction_->setEnabled(analysisManager_.engineCount() > 0);
        pauseDatabaseAnalysisAction_ = engineAnalysisMenu_->addAction(QObject::tr("Pause database analysis"), this, [this] {
            if (databaseBatchAnalyzer_ && databaseBatchAnalyzer_->pause()) {
                pauseDatabaseAnalysisAction_->setEnabled(false);
                resumeDatabaseAnalysisAction_->setEnabled(true);
            }
        });
        pauseDatabaseAnalysisAction_->setObjectName("actionPauseDatabaseAnalysis");
        pauseDatabaseAnalysisAction_->setEnabled(false);
        resumeDatabaseAnalysisAction_ = engineAnalysisMenu_->addAction(QObject::tr("Resume database analysis"), this, [this] { resumeDatabaseAnalysis(); });
        resumeDatabaseAnalysisAction_->setObjectName("actionResumeDatabaseAnalysis");
        resumeDatabaseAnalysisAction_->setEnabled(false);
        cancelDatabaseAnalysisAction_ = engineAnalysisMenu_->addAction(QObject::tr("Cancel database analysis"), this, [this] {
            if (databaseBatchAnalyzer_ && databaseBatchAnalyzer_->cancel()) {
                cancelDatabaseAnalysisAction_->setEnabled(false);
                pauseDatabaseAnalysisAction_->setEnabled(false);
                resumeDatabaseAnalysisAction_->setEnabled(false);
            }
        });
        cancelDatabaseAnalysisAction_->setObjectName("actionCancelDatabaseAnalysis");
        cancelDatabaseAnalysisAction_->setEnabled(false);
        QObject::connect(databaseBatchAnalyzer_.get(), &zelyrachess::engine::DatabaseBatchAnalyzer::progressChanged,
                         this, [this](std::size_t completed, std::size_t total) {
            statusBar()->showMessage(tr("Database analysis: %1 of %2 positions")
                .arg(static_cast<qulonglong>(completed)).arg(static_cast<qulonglong>(total)));
        });
        QObject::connect(databaseBatchAnalyzer_.get(), &zelyrachess::engine::DatabaseBatchAnalyzer::finished,
                         this, [this](bool success, const QString& message) {
            analyzeDatabaseAction_->setEnabled(analysisManager_.engineCount() > 0);
            pauseDatabaseAnalysisAction_->setEnabled(false);
            cancelDatabaseAnalysisAction_->setEnabled(false);
            resumeDatabaseAnalysisAction_->setEnabled(databaseBatchAnalyzer_->state() == zelyrachess::engine::AnalysisQueue::State::Paused);
            if (closeAfterDatabaseAnalysis_) {
                closeAfterDatabaseAnalysis_ = false;
                closeApproved_ = true;
                QTimer::singleShot(0, this, [this] { close(); });
                return;
            }
            statusBar()->showMessage(message, 8000);
            if (!success) QMessageBox::warning(this, tr("Database analysis"), message);
        });
        resumeDatabaseAnalysisAction_->setEnabled(false);
        QObject::connect(databaseBatchAnalyzer_.get(), &zelyrachess::engine::DatabaseBatchAnalyzer::savedQueueLoaded,
                         this, [this](bool available) { resumeDatabaseAnalysisAction_->setEnabled(available); });
        (void)databaseBatchAnalyzer_->loadSavedQueue(databaseAnalysisQueuePath());
        strengthAction_=engineManageMenu_->addAction(QObject::tr("Playing strength…"),this,[this] { chooseStrengthProfile(); });
        strengthAction_->setObjectName("actionStrengthProfile"); strengthAction_->setEnabled(false);
        ponderAction_=engineManageMenu_->addAction(QObject::tr("Pondering"));
        ponderAction_->setObjectName("actionPondering"); ponderAction_->setCheckable(true); ponderAction_->setEnabled(false);
        QObject::connect(ponderAction_,&QAction::toggled,this,[this](bool enabled) { setPonderingEnabled(enabled); });
        engineLimitsAction_=engineManageMenu_->addAction(QObject::tr("Resource limits…"),this,[this] { showResourceLimits(); });
        engineLimitsAction_->setObjectName("actionEngineLimits");
        const auto assignShortcut = [](QAction* action, const char* sequence) {
            action->setShortcut(QKeySequence(QString::fromLatin1(sequence)));
            action->setShortcutContext(Qt::WindowShortcut);
        };
        assignShortcut(playEngineAction_, "Ctrl+E");
        assignShortcut(moveEngineNowAction_, "Ctrl+M");
        assignShortcut(engineMatchAction_, "Ctrl+Shift+E");
        assignShortcut(tournamentLabAction_, "Ctrl+Alt+E");
        assignShortcut(trainingStudioAction_, "Ctrl+Shift+T");
        assignShortcut(learningCenterAction_, "Ctrl+Shift+L");
        if (academyModeAction_) assignShortcut(academyModeAction_, "Ctrl+Alt+A");
        if (examStudioAction_) assignShortcut(examStudioAction_, "Ctrl+Alt+X");
        assignShortcut(stopEngineMatchAction_, "Ctrl+Shift+F9");
        assignShortcut(chooseEngineAction_, "F2");
        assignShortcut(manageEnginesAction_, "Ctrl+Shift+M");
        assignShortcut(analyzeEngineAction_, "F4");
        assignShortcut(stopEngineAction_, "Shift+F4");
        assignShortcut(analyzeWithEnginesAction_, "Ctrl+Shift+F4");
        assignShortcut(analyzeFullGameAction_, "Ctrl+Alt+F4");
        assignShortcut(configureAnalysisJobAction_, "Ctrl+Shift+J");
        assignShortcut(switchAnalysisEngineAction_, "Ctrl+Alt+F2");
        assignShortcut(pauseAnalysisAction_, "Ctrl+Shift+F5");
        assignShortcut(resumeFullGameAnalysisAction_, "Ctrl+Alt+F5");
        assignShortcut(cancelAnalysisQueueAction_, "Ctrl+Shift+F6");
        assignShortcut(analyzeDatabaseAction_, "Ctrl+Shift+D");
        assignShortcut(pauseDatabaseAnalysisAction_, "Ctrl+Shift+F7");
        assignShortcut(resumeDatabaseAnalysisAction_, "Ctrl+Alt+F7");
        assignShortcut(cancelDatabaseAnalysisAction_, "Ctrl+Shift+F8");
        assignShortcut(engineOptionsAction_, "Ctrl+Shift+O");
        assignShortcut(strengthAction_, "Ctrl+Alt+S");
        assignShortcut(ponderAction_, "Ctrl+Shift+P");
        assignShortcut(engineLimitsAction_, "Ctrl+Alt+R");
        assignShortcut(openingBookAction_, "Ctrl+Shift+B");
        assignShortcut(openingAdvisorAction_, "Ctrl+B");
        assignShortcut(openingResearchAction_, "Ctrl+Alt+O");
        assignShortcut(repertoireDrillAction_, "Ctrl+Alt+B");
        assignShortcut(endgameAction_, "Ctrl+Shift+G");
        assignShortcut(manageTablebasesAction_, "Ctrl+Alt+G");
        QObject::connect(chooseEngine_,&QToolButton::clicked,this,[this] { chooseEngine(); });
        QObject::connect(analyzeEngine_,&QToolButton::clicked,this,[this] { analyzePosition(); });
        QObject::connect(stopEngine_,&QToolButton::clicked,this,[this] { engine_.stopSearch(); });
        QObject::connect(addAnalysisEngine_, &QToolButton::clicked, this, [this] { chooseAnalysisEngine(); });
        QObject::connect(removeAnalysisEngine_, &QToolButton::clicked, this, [this] { removeSelectedAnalysisEngine(); });
        QObject::connect(analyzeWithEngines_, &QToolButton::clicked, this, [this] { analyzeWithEngines(); });
        QObject::connect(analyzeFullGame_, &QToolButton::clicked, this, [this] { analyzeFullGame(); });
        QObject::connect(stopAnalyses_, &QToolButton::clicked, this, [this] { stopMultiEngineAnalysis(); });
        QObject::connect(resumeFullGame_, &QToolButton::clicked, this, [this] { resumeFullGameAnalysis(); });
        removeAnalysisEngine_->setEnabled(false);
        analyzeWithEngines_->setEnabled(false);
        analyzeFullGame_->setEnabled(false);
        stopAnalyses_->setEnabled(false);
        analyzeWithEnginesAction_->setEnabled(false);
        analyzeFullGameAction_->setEnabled(false);
        pauseAnalysisAction_->setEnabled(false);
        resumeFullGameAnalysisAction_->setEnabled(false);
        cancelAnalysisQueueAction_->setEnabled(false);
        if (!analysisQueue_.load()) statusBar()->showMessage(QObject::tr("The saved analysis queue is invalid and was left untouched."), 6000);
        else if (analysisQueue_.state() == zelyrachess::engine::AnalysisQueue::State::Paused) {
            resumeFullGame_->setEnabled(true);
            resumeFullGameAnalysisAction_->setEnabled(true);
            cancelAnalysisQueueAction_->setEnabled(true);
        }
        QObject::connect(analysisTree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
            while (current && current->parent()) current = current->parent();
            removeAnalysisEngine_->setEnabled(current && current->data(0, Qt::UserRole).toULongLong() != 0);
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::engineAdded, this, [this](quint64 id, const QString& name) {
            auto* item = analysisEngineItem(id);
            if (!item) {
                item = new QTreeWidgetItem(analysisTree_);
                item->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(id));
            }
            item->setText(0, name);
            analyzeWithEngines_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeFullGame_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeWithEnginesAction_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeFullGameAction_->setEnabled(analysisManager_.engineCount() > 0);
            if (configureAnalysisJobAction_) configureAnalysisJobAction_->setEnabled(analysisManager_.engineCount() > 0);
            if (switchAnalysisEngineAction_) switchAnalysisEngineAction_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeDatabaseAction_->setEnabled(analysisManager_.engineCount() > 0);
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::engineRemoved, this, [this](quint64 id) {
            if (auto* item = analysisEngineItem(id)) delete item;
            evaluationSamples_.erase(id);
            refreshEvaluationGraph();
            analyzeWithEngines_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeFullGame_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeWithEnginesAction_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeFullGameAction_->setEnabled(analysisManager_.engineCount() > 0);
            if (configureAnalysisJobAction_) configureAnalysisJobAction_->setEnabled(analysisManager_.engineCount() > 0);
            if (switchAnalysisEngineAction_) switchAnalysisEngineAction_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeDatabaseAction_->setEnabled(analysisManager_.engineCount() > 0);
            std::erase(fullGameEngineIds_, id);
            if (fullGameAnalysisRunning_ && fullGamePendingEngines_.erase(id) > 0 && fullGamePendingEngines_.empty())
                QTimer::singleShot(0, this, [this] { advanceFullGameAnalysis(); });
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::engineStateChanged, this,
                         [this](quint64 id, zelyrachess::engine::UciProcess::State state) {
            if (auto* item = analysisEngineItem(id)) item->setText(0, analysisManager_.engineName(id) + QStringLiteral(" — ") + analysisStateText(state));
            stopAnalyses_->setEnabled(analysisManager_.engineCount() > 0);
            pauseAnalysisAction_->setEnabled(analysisManager_.engineCount() > 0);
            if (fullGameAnalysisRunning_ && state == zelyrachess::engine::UciProcess::State::Failed &&
                fullGamePendingEngines_.erase(id) > 0) {
                std::erase(fullGameEngineIds_, id);
                if (fullGamePendingEngines_.empty()) QTimer::singleShot(0, this, [this] { advanceFullGameAnalysis(); });
            }
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::analysisInfo, this,
                         [this](quint64 id, quint64 requestId, const QString& line) { updateAnalysisLine(id, requestId, line); });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::analysisFinished, this,
                         [this](quint64 id, quint64 requestId) { fullGameEngineFinished(id, requestId); });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::analysisCacheHit, this,
                         [this](quint64 id, quint64, const QJsonObject& provenance) {
            engineOutput_->appendPlainText(tr("Reused cached analysis for %1 (engine %2, depth %3, PV %4).")
                .arg(analysisManager_.engineName(id),
                     provenance.value(QStringLiteral("engineFingerprint")).toString().left(16),
                     QString::number(provenance.value(QStringLiteral("depth")).toInt()),
                     QString::number(provenance.value(QStringLiteral("multiPv")).toInt())));
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::engineError, this,
                         [this](quint64 id, const QString& message) {
            if (auto* item = analysisEngineItem(id)) item->setToolTip(0, message);
            engineOutput_->appendPlainText(tr("Analysis engine %1: %2").arg(analysisManager_.engineName(id), message));
            statusBar()->showMessage(message, 6000);
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::allEnginesStopped, this, [this] {
            if (closeApproved_) QTimer::singleShot(0, this, [this] { close(); });
        });
        QObject::connect(&engine_,&zelyrachess::engine::UciProcess::stateChanged,this,[this](auto state) {
            updateEngineStatus(state);
            playEngineAction_->setEnabled(true);
            analyzeEngine_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready);
            analyzeEngineAction_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready);
            engineOptionsAction_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready);
            strengthAction_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready);
            updatePonderAvailability();
            stopEngine_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready && engine_.isSearching());
            stopEngineAction_->setEnabled(state==zelyrachess::engine::UciProcess::State::Ready && engine_.isSearching());
            updateActions();
            if(state==zelyrachess::engine::UciProcess::State::Failed) engineOutput_->appendPlainText(engine_.errorString());
            if(state==zelyrachess::engine::UciProcess::State::Failed && mode_==Mode::Engine) {
                abortEngineGame();
                QMessageBox::warning(this,tr("Engine unavailable"),tr("The engine stopped responding. The game has been switched to local play."));
            }
            if(state==zelyrachess::engine::UciProcess::State::Ready && !engineConfigurationInitialized_) applySavedEngineOptions();
            if (state == zelyrachess::engine::UciProcess::State::Ready && pendingRestartPositionAnalysis_ && !engine_.isSearching()) {
                pendingRestartPositionAnalysis_ = false;
                if (!gamePaused_ && clockResult_.isEmpty()) {
                    QTimer::singleShot(0, this, [this] { analyzePosition(); });
                }
            }
            if (state == zelyrachess::engine::UciProcess::State::Ready && pendingNewGameSetup_)
                completePendingEngineGame();
            if (state == zelyrachess::engine::UciProcess::State::Failed && pendingNewGameSetup_) {
                clearPendingPremove();
                const auto message = engine_.errorString();
                pendingNewGameSetup_.reset();
                mode_ = Mode::Local;
                board_->setEnabled(true);
                updateModeLabel();
                updateActions();
                QMessageBox::warning(this, QObject::tr("Engine unavailable"),
                    message.isEmpty() ? QObject::tr("The selected engine could not be started.") : message);
            }
            if(state==zelyrachess::engine::UciProcess::State::Stopped && !pendingEngineProgram_.isEmpty()) {
                const auto program=std::exchange(pendingEngineProgram_,{});
                const auto arguments=std::exchange(pendingEngineArguments_,{});
                const auto argumentText=std::exchange(pendingEngineArgumentsText_,{});
                startEngineProgram(program,arguments,argumentText);
            }
            if(state==zelyrachess::engine::UciProcess::State::Stopped && closeApproved_) {
                engineShutdownComplete_=true;
                QTimer::singleShot(0,this,[this] { close(); });
            }
        });
        QObject::connect(&engine_,&zelyrachess::engine::UciProcess::analysisInfo,this,[this](quint64 generation,const QString& line) {
            if(generation!=activeAnalysisGeneration_ || !engineAnalyzedPosition_ ||
               engineAnalyzedPosition_->toFen()!=board_->game().position().toFen()) return;
            const auto info=zelyrachess::engine::parseUciInfo(line.toStdString());
            if(!info) return;
            auto* primaryEngineItem = analysisEngineItem(0);
            if (!primaryEngineItem) {
                primaryEngineItem = new QTreeWidgetItem;
                primaryEngineItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(0));
                analysisTree_->insertTopLevelItem(0, primaryEngineItem);
            }
            const auto primaryName = engine_.engineName().isEmpty()
                ? QFileInfo(engineProgram_).completeBaseName() : engine_.engineName();
            primaryEngineItem->setText(0, tr("Primary engine") + QStringLiteral(" — ") + primaryName);
            if (!info->pvUci.empty()) {
                QTreeWidgetItem* primaryLine = nullptr;
                for (int i = 0; i < primaryEngineItem->childCount(); ++i) {
                    if (primaryEngineItem->child(i)->data(0, Qt::UserRole + 1).toInt() == info->multiPv) {
                        primaryLine = primaryEngineItem->child(i);
                        break;
                    }
                }
                if (!primaryLine) {
                    primaryLine = new QTreeWidgetItem(primaryEngineItem);
                    primaryLine->setData(0, Qt::UserRole + 1, info->multiPv);
                }
                QStringList primarySan;
                for (const auto& move : zelyrachess::engine::formatPvSan(*engineAnalyzedPosition_, info->pvUci))
                    primarySan.push_back(QString::fromStdString(move));
                QString primaryDescription = tr("PV %1").arg(info->multiPv);
                if (info->depth) primaryDescription += QStringLiteral(" · ") + tr("Depth %1").arg(*info->depth);
                primaryLine->setText(0, primaryDescription + QStringLiteral("   ") + primarySan.join(QLatin1Char(' ')));
                QString primaryScore;
                if (info->scoreType) primaryScore = QString::fromStdString(zelyrachess::engine::formatWhiteScore(
                    zelyrachess::engine::toWhitePerspective(*info->scoreType, info->scoreValue,
                        info->bound, engineAnalyzedPosition_->sideToMove())));
                if (info->wdl) {
                    const auto primaryWdl = zelyrachess::engine::toWhitePerspective(*info->wdl,
                        engineAnalyzedPosition_->sideToMove());
                    const auto wdlText = QString::fromStdString(zelyrachess::engine::formatWhiteWdl(primaryWdl));
                    primaryScore = primaryScore.isEmpty() ? wdlText : primaryScore + QStringLiteral(" · ") + wdlText;
                }
                primaryLine->setText(1, primaryScore.isEmpty() ? QStringLiteral("—") : primaryScore);
                primaryLine->setToolTip(1, primaryLine->text(1));
                primaryLine->setData(0, Qt::UserRole + 2, [&] {
                    QStringList moves;
                    for (const auto& move : info->pvUci) moves.push_back(QString::fromStdString(move));
                    return moves;
                }());
                primaryLine->setToolTip(0, tr("Double-click to add this line to the game tree.") +
                    QStringLiteral("\n") + primaryLine->text(0));
                primaryEngineItem->setExpanded(true);
            }
            const auto wdl = info->wdl
                ? std::optional<zelyrachess::engine::WdlScore>(zelyrachess::engine::toWhitePerspective(
                      *info->wdl, engineAnalyzedPosition_->sideToMove()))
                : std::nullopt;
            if(info->scoreType && info->multiPv == 1) {
                const auto score=zelyrachess::engine::toWhitePerspective(*info->scoreType,info->scoreValue,info->bound,engineAnalyzedPosition_->sideToMove());
                recordEvaluation(0, engine_.engineName(), activeEngineNodeId_, score, wdl);
                QString detail;
                if(info->depth) detail+=tr("Depth %1").arg(*info->depth);
                if(info->selDepth) detail+=QStringLiteral("  ·  ")+tr("Selective depth %1").arg(*info->selDepth);
                if(info->nodes) detail+=QStringLiteral("  ·  ")+tr("Nodes %1").arg(QLocale().toString(static_cast<qulonglong>(*info->nodes)));
                if(info->nps) detail+=QStringLiteral("  ·  ")+tr("NPS %1").arg(QLocale().toString(static_cast<qulonglong>(*info->nps)));
                if(info->timeMs) detail+=QStringLiteral("  ·  ")+tr("Time %1 ms").arg(*info->timeMs);
                if(wdl) detail+=QStringLiteral("  ·  ")+QString::fromStdString(zelyrachess::engine::formatWhiteWdl(*wdl));
                const auto scoreText=QString::fromStdString(zelyrachess::engine::formatWhiteScore(score));
                engineScore_->setText(scoreText);
                engineMetrics_->setText(detail);
                if (positionInsightCard_ && board_) {
                    double evalPawns = 0.0;
                    if (score.type == zelyrachess::engine::ScoreType::Mate) {
                        evalPawns = score.value > 0 ? 12.0 : -12.0;
                    } else {
                        evalPawns = static_cast<double>(score.value) / 100.0;
                    }
                    const QString opening = (openingLabel_ && !openingLabel_->text().contains(QStringLiteral("not classified"), Qt::CaseInsensitive)
                                             && !openingLabel_->text().contains(QStringLiteral("nicht klassifiziert"), Qt::CaseInsensitive))
                        ? openingLabel_->text() : QString();
                    positionInsightCard_->updateFromPosition(board_->currentPosition(), opening, evalPawns, scoreText);
                }
            } else if (wdl && info->multiPv == 1) {
                engineScore_->setText(QString::fromStdString(zelyrachess::engine::formatWhiteWdl(*wdl)));
                engineMetrics_->clear();
            }
            if(!info->pvUci.empty()) {
                const int maxLines = currentRightPanelMultiPv();
                if (info->multiPv >= 1 && info->multiPv <= maxLines) {
                    const auto san=zelyrachess::engine::formatPvSan(*engineAnalyzedPosition_,info->pvUci, 7);
                    QStringList moves;
                    const std::size_t shownPlies = std::min<std::size_t>(san.size(), 6);
                    moves.reserve(static_cast<qsizetype>(shownPlies));
                    for (std::size_t k = 0; k < shownPlies; ++k) moves.push_back(QString::fromStdString(san[k]));
                    QString moveText = moves.join(QLatin1Char(' '));
                    if (info->pvUci.size() > shownPlies) moveText += QStringLiteral(" …");

                    QString scoreBadge = QStringLiteral("—");
                    int scoreSign = 0;
                    if (info->scoreType) {
                        const auto ws = zelyrachess::engine::toWhitePerspective(
                            *info->scoreType, info->scoreValue, info->bound, engineAnalyzedPosition_->sideToMove());
                        scoreBadge = QString::fromStdString(zelyrachess::engine::formatWhiteScore(ws));
                        if (ws.value > 25 || (ws.type == zelyrachess::engine::ScoreType::Mate && ws.value > 0)) {
                            scoreSign = 1;
                        } else if (ws.value < -25 || (ws.type == zelyrachess::engine::ScoreType::Mate && ws.value < 0)) {
                            scoreSign = -1;
                        }
                    } else if (wdl) {
                        scoreBadge = QString::fromStdString(zelyrachess::engine::formatWhiteWdl(*wdl));
                    }
                    enginePvLines_[info->multiPv] = EnginePvLineEntry{scoreBadge, scoreSign, moveText};
                    if (const auto mv = zelyrachess::notation::parseUci(*engineAnalyzedPosition_, info->pvUci.front())) {
                        enginePvBestMoves_[info->multiPv] = *mv;
                    }
                    refreshEnginePvDisplay();
                }
                if (board_ && shouldShowEngineArrowFor(*engineAnalyzedPosition_)) {
                    std::vector<Board::BoardArrow> arrows;
                    const std::array<QColor, 3> colors = {
                        QColor(15, 118, 110, 195),
                        QColor(59, 130, 246, 130),
                        QColor(217, 119, 6, 110)
                    };
                    const std::array<double, 3> weights = {1.0, 0.72, 0.55};
                    for (int k = 1; k <= 3; ++k) {
                        const auto it = enginePvBestMoves_.find(k);
                        if (it != enginePvBestMoves_.end()) {
                            arrows.push_back(Board::BoardArrow{it->second.from, it->second.to, colors[static_cast<std::size_t>(k - 1)], weights[static_cast<std::size_t>(k - 1)]});
                        }
                    }
                    board_->setEngineArrows(std::move(arrows));
                } else if (board_ && info->multiPv == 1) {
                    board_->clearEngineArrows();
                }
            }
        });
        QObject::connect(&engine_,&zelyrachess::engine::UciProcess::infoReceived,this,[this](const QString& line) { engineOutput_->appendPlainText(line); });
        QObject::connect(&engine_,&zelyrachess::engine::UciProcess::searchFinished,this,[this](quint64 generation,const QString& move,const QString& ponder) {
            stopEngine_->setEnabled(false); stopEngineAction_->setEnabled(false);
            updatePonderAvailability();
            updateActions();
            if (pendingRestartPositionAnalysis_) {
                pendingRestartPositionAnalysis_ = false;
                if (!gamePaused_ && clockResult_.isEmpty()) {
                    QTimer::singleShot(0, this, [this] { analyzePosition(); });
                }
                return;
            }
            if (gamePaused_ || !clockResult_.isEmpty()) { clearPendingPremove(); return; }
            if(generation!=activeAnalysisGeneration_) {
                if (mode_ == Mode::Engine) QTimer::singleShot(0, this, [this] { startEngineTurn(); });
                return;
            }
            if(!engineAnalyzedPosition_ || engineAnalyzedPosition_->toFen()!=board_->game().position().toFen()) {
                engineOutput_->appendPlainText(tr("Discarded an engine result for an old position."));
                if (mode_ == Mode::Engine) QTimer::singleShot(0, this, [this] { startEngineTurn(); });
                return;
            }
            if(move==QStringLiteral("0000") && engineAnalyzedPosition_->legalMoves().empty()) {
                clearPendingPremove();
                engineOutput_->appendPlainText(tr("The engine found no legal move."));
                return;
            }
            const auto checkedMove=zelyrachess::notation::parseUci(*engineAnalyzedPosition_,move.toStdString());
            if(!checkedMove) {
                clearPendingPremove();
                engineOutput_->appendPlainText(tr("The engine returned an illegal move: %1").arg(move));
                if(mode_==Mode::Engine) abortEngineGame();
                return;
            }
            std::optional<zelyrachess::chess::Move> legalPonder;
            if(!ponder.isEmpty()) {
                const auto replyPosition=engineAnalyzedPosition_->played(*checkedMove);
                if(!replyPosition || !(legalPonder=zelyrachess::notation::parseUci(*replyPosition,ponder.toStdString()))) {
                    engineOutput_->appendPlainText(tr("The engine returned an illegal ponder move: %1").arg(ponder));
                }
            }
            engineOutput_->appendPlainText(ponder.isEmpty() ? tr("Best move: %1").arg(move) : tr("Best move: %1 (ponder %2)").arg(move,ponder));
            if (mode_ == Mode::Engine && engineAnalyzedPosition_->sideToMove() != humanSide_) {
                if (const auto flagged = clock_.flaggedSide(clockNow())) {
                    expireClock(*flagged);
                    return;
                }
                if (board_->playMove(*checkedMove)) {
                    const auto requestedPremove = pendingPremove_;
                    clearPendingPremove();
                    if (requestedPremove) {
                        const auto resolved = zelyrachess::game::resolvePremoveIntent(
                            board_->game().position(), *requestedPremove);
                        if (resolved && board_->playMove(*resolved))
                            statusBar()->showMessage(tr("Premove played."), 4000);
                        else statusBar()->showMessage(tr("Premove was not legal and was discarded."), 5000);
                    } else if (legalPonder && !quickEngineMoves_ && ponderAction_->isChecked()) startPondering(*legalPonder);
                }
            }
        });
        QObject::connect(&engine_,&zelyrachess::engine::UciProcess::protocolError,this,[this](const QString& error) { engineOutput_->appendPlainText(tr("Engine protocol: %1").arg(error)); });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::readyChanged, this, [this](bool ready) {
            if (ready && pendingEngineMatchStart_) beginEngineMatch();
        });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::moveReady, this,
                         [this](char side, const QString& move) {
            if (mode_ != Mode::EngineMatch || gamePaused_ || !clockResult_.isEmpty() ||
                side != board_->game().position().sideToMove()) return;
            if (const auto flagged = clock_.flaggedSide(clockNow())) {
                expireClock(*flagged);
                return;
            }
            const auto checked = zelyrachess::notation::parseUci(board_->game().position(), move.toStdString());
            if (!checked) {
                engineMatch_.stop();
                mode_ = Mode::Local;
                board_->setEnabled(true);
                statusBar()->showMessage(tr("Engine match stopped because the returned move could not be applied."), 8000);
                updateModeLabel(); updateActions();
            } else (void)board_->playMove(*checked);
        });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::failed, this, [this](const QString& error) {
            engineOutput_->appendPlainText(error);
            const bool wasStarting = pendingEngineMatchStart_;
            pendingEngineMatchStart_ = false;
            if (mode_ == Mode::EngineMatch || wasStarting) {
                const bool matchWasRunning = mode_ == Mode::EngineMatch;
                engineMatch_.shutdown();
                if (matchWasRunning && !gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing &&
                    clockResult_.isEmpty() && clock_.control().enabled() && !clock_.snapshot().running &&
                    !clock_.snapshot().flagged) {
                    clock_.resume(clockNow());
                    clockTimer_.start();
                }
                mode_ = Mode::Local;
                board_->setEnabled(!gamePaused_ && clockResult_.isEmpty() &&
                    board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing);
                updateModeLabel(); updateActions();
            }
            QMessageBox::warning(this, tr("Engine match stopped"), error);
        });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::output, this,
                         [this](const QString& line) { engineOutput_->appendPlainText(line); });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::stopped, this, [this] {
            if (pendingEngineMatchStart_ && !closeApproved_) startPendingEngineMatchProcesses();
            else if (closeApproved_) QTimer::singleShot(0, this, [this] { close(); });
        });
        QObject::connect(&engineMatch_, &zelyrachess::engine::EngineMatch::searchDrained, this,
                         [this] { QTimer::singleShot(0, this, [this] { startEngineMatchTurn(); }); });
        engineMatchTurnTimer_.setSingleShot(true);
        QObject::connect(&engineMatchTurnTimer_, &QTimer::timeout, this, [this] { startEngineMatchTurn(); });

        gameMenu_ = menuBar()->addMenu(QObject::tr("Game"));
        gameMenu_->setObjectName(QStringLiteral("gameMenu"));
        newGame_ = gameMenu_->addAction(style()->standardIcon(QStyle::SP_FileIcon), QObject::tr("New game"));
        newGame_->setObjectName("actionNewGame"); newGame_->setShortcut(QKeySequence::New);
        QObject::connect(newGame_, &QAction::triggered, this, [this] { startLocalGame(); });
        fileMenu_->addAction(newGame_);
        positionTestsAction_ = fileMenu_->addAction(QObject::tr("Position tests…"), this, [this] {
            zelyrachess::ui::PositionTestsDialog dialog(board_->game().position(),
                [this](const zelyrachess::chess::Position& position) {
                    QString error;
                    (void)openGameInNewTab(zelyrachess::game::Game(position), &error);
                    return error;
                }, this);
            dialog.exec();
        });
        positionTestsAction_->setObjectName("actionPositionTests");
        followLivePgnAction_ = fileMenu_->addAction(QObject::tr("Follow live PGN broadcast…"), this, [this] {
            const QString path = QFileDialog::getOpenFileName(
                this, QObject::tr("Follow live PGN broadcast"), {},
                QObject::tr("PGN files (*.pgn);;All files (*)"));
            if (!path.isEmpty()) (void)startFollowingLivePgn(path);
        });
        followLivePgnAction_->setObjectName(QStringLiteral("actionFollowLivePgn"));
        stopLivePgnAction_ = fileMenu_->addAction(QObject::tr("Stop live PGN broadcast"), this, [this] {
            stopFollowingLivePgn();
        });
        stopLivePgnAction_->setObjectName(QStringLiteral("actionStopLivePgn"));
        stopLivePgnAction_->setEnabled(false);
        multiBoardBroadcastAction_ = fileMenu_->addAction(QObject::tr("Multi-board live broadcast…"), this, [this] {
            if (!multiBoardBroadcastDialog_) {
                const QString archiveDb = !selectedDatabasePath_.isEmpty()
                    ? selectedDatabasePath_
                    : (databaseCatalog_.isEmpty() ? QString() : databaseCatalog_.first());
                multiBoardBroadcastDialog_ = new zelyrachess::ui::MultiBoardBroadcastDialog(
                    gameBoardAppearance_,
                    archiveDb,
                    [this](const std::string& pgnText) {
                        auto parsed = buildGameFromPgn(pgnText);
                        if (!parsed.game) return;
                        QString error;
                        (void)openGameInNewTab(std::move(*parsed.game), &error);
                    },
                    [this] { updateDatabaseMenu(); },
                    this);
                multiBoardBroadcastDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
            }
            multiBoardBroadcastDialog_->show();
            multiBoardBroadcastDialog_->raise();
            multiBoardBroadcastDialog_->activateWindow();
        });
        multiBoardBroadcastAction_->setObjectName(QStringLiteral("actionMultiBoardBroadcast"));
        fileMenu_->addSeparator();
        lichessTokenAction_ = fileMenu_->addAction(QObject::tr("Lichess API key…"), this, [this] { manageGlobalLichessToken(); });
        lichessTokenAction_->setObjectName(QStringLiteral("actionManageLichessToken"));
        fileMenu_->addSeparator();
        installDataPackageAction_ = new QAction(QObject::tr("Install data package…"), this);
        installDataPackageAction_->setObjectName("actionInstallDataPackage");
        QObject::connect(installDataPackageAction_, &QAction::triggered, this, [this] { installDataPackage(); });
        browsePackageCatalogAction_ = new QAction(QObject::tr("Custom package catalog (URL)…"), this);
        browsePackageCatalogAction_->setObjectName("actionBrowsePackageCatalog");
        QObject::connect(browsePackageCatalogAction_, &QAction::triggered, this, [this] { browsePackageCatalog(); });
        managePackagesAction_ = new QAction(QObject::tr("Manage installed data packages…"), this);
        managePackagesAction_->setObjectName("actionManagePackages");
        QObject::connect(managePackagesAction_, &QAction::triggered, this, [this] { manageInstalledPackages(); });
        viewTrustedPackageKeysAction_ = new QAction(QObject::tr("View trusted keys…"), this);
        viewTrustedPackageKeysAction_->setObjectName(QStringLiteral("actionViewTrustedPackageKeys"));
        QObject::connect(viewTrustedPackageKeysAction_, &QAction::triggered, this, [this] { showTrustedPackageKeys(); });
        trustPackageKeyAction_ = new QAction(QObject::tr("Trust package publisher key…"), this);
        trustPackageKeyAction_->setObjectName("actionTrustPackageKey");
        QObject::connect(trustPackageKeyAction_, &QAction::triggered, this, [this] { trustPackagePublisherKey(); });
        revokePackageKeyAction_ = new QAction(QObject::tr("Revoke package publisher key…"), this);
        revokePackageKeyAction_->setObjectName("actionRevokePackageKey");
        QObject::connect(revokePackageKeyAction_, &QAction::triggered, this, [this] { revokePackagePublisherKey(); });
        updateDatabaseMenu();
        exitAction_ = fileMenu_->addAction(QObject::tr("Exit"), this, [this] { close(); });
        exitAction_->setObjectName("actionExit");
        exitAction_->setShortcut(QKeySequence::Quit);
        newChess960Game_ = gameMenu_->addAction(QObject::tr("New Chess960 game…"));
        newChess960Game_->setObjectName("actionNewChess960Game");
        QObject::connect(newChess960Game_, &QAction::triggered, this, [this] { startChess960Game(); });
        newTab_ = gameMenu_->addAction(QWidget::tr("New game tab"));
        newTab_->setObjectName("actionNewGameTab");
        newTab_->setShortcut(QKeySequence::AddTab);
        QObject::connect(newTab_, &QAction::triggered, this, [this] { addGameTab(); });
        closeTab_ = gameMenu_->addAction(QObject::tr("Close game tab"), this, [this] { closeGameTab(tabs_->currentIndex()); });
        closeTab_->setObjectName(QStringLiteral("actionCloseGameTab"));
        closeTab_->setShortcut(QKeySequence::Close);
        gameMenu_->addSeparator();
        undo_ = gameMenu_->addAction(style()->standardIcon(QStyle::SP_ArrowBack), QObject::tr("Undo"));
        undo_->setObjectName("actionUndo"); undo_->setShortcut(QKeySequence::Undo);
        QObject::connect(undo_, &QAction::triggered, this, [this] {
            if (isVariantEmbeddedActive()) { embeddedVariantView_->stepBack(); return; }
            if (isXiangqiEmbeddedActive()) { embeddedXiangqiView_->stepBack(); return; }
            if (canNavigateGame()) { clearPendingPremove(); board_->undo(); }
        });
        redo_ = gameMenu_->addAction(style()->standardIcon(QStyle::SP_ArrowForward), QObject::tr("Redo"));
        redo_->setObjectName("actionRedo"); redo_->setShortcut(QKeySequence::Redo);
        QObject::connect(redo_, &QAction::triggered, this, [this] {
            if (isVariantEmbeddedActive()) { embeddedVariantView_->stepForward(); return; }
            if (isXiangqiEmbeddedActive()) { embeddedXiangqiView_->stepForward(); return; }
            if (canNavigateGame()) { clearPendingPremove(); board_->redo(); }
        });
        gameMenu_->addSeparator();

        gameMatchMenu_ = gameMenu_->addMenu(QObject::tr("Match & clock"));
        gameMatchMenu_->setObjectName(QStringLiteral("menuGameMatch"));
        timeControlAction_ = gameMatchMenu_->addAction(QObject::tr("Time control…"), this, [this] { chooseTimeControl(); });
        timeControlAction_->setObjectName("actionTimeControl");
        pauseGameAction_ = gameMatchMenu_->addAction(QWidget::tr("Pause game"), this, [this] { toggleGamePause(); });
        pauseGameAction_->setObjectName("actionPauseGame");
        gameMatchMenu_->addSeparator();
        offerDraw_ = gameMatchMenu_->addAction(QObject::tr("Offer draw"), this, [this] { offerDraw(); });
        offerDraw_->setObjectName("actionOfferDraw");
        claimDraw_ = gameMatchMenu_->addAction(QObject::tr("Claim draw"));
        claimDraw_->setObjectName("actionClaimDraw");
        QObject::connect(claimDraw_, &QAction::triggered, this, [this] { if (board_) board_->claimDraw(); });
        resign_ = gameMatchMenu_->addAction(QObject::tr("Resign"), this, [this] { resign(); });
        resign_->setObjectName("actionResign");

        gamePositionMenu_ = gameMenu_->addMenu(QObject::tr("Position & notes"));
        gamePositionMenu_->setObjectName(QStringLiteral("menuGamePosition"));
        editPosition_ = gamePositionMenu_->addAction(QWidget::tr("Edit position…"));
        editPosition_->setObjectName("actionEditPosition");
        QObject::connect(editPosition_, &QAction::triggered, this, [this] { editPosition(); });
        copyFen_ = gamePositionMenu_->addAction(QWidget::tr("Copy FEN"));
        copyFen_->setObjectName("actionCopyFen");
        QObject::connect(copyFen_, &QAction::triggered, this, [this] {
            QApplication::clipboard()->setText(QString::fromStdString(board_->game().position().toFen()));
            statusBar()->showMessage(tr("Position FEN copied to clipboard."), 3000);
        });
        pasteFen_ = gamePositionMenu_->addAction(QWidget::tr("Paste FEN"));
        pasteFen_->setObjectName("actionPasteFen");
        QObject::connect(pasteFen_, &QAction::triggered, this, [this] { loadFen(QApplication::clipboard()->text()); });
        gamePositionMenu_->addSeparator();
        compareGamesAction_ = gamePositionMenu_->addAction(QObject::tr("Compare games & variations…"), this, [this] { compareOpenGames(); });
        compareGamesAction_->setObjectName("actionCompareGames");
        bookmarksNotesAction_ = gamePositionMenu_->addAction(QObject::tr("Bookmarks & note templates…"), this, [this] { showBookmarksAndNotes(); });
        bookmarksNotesAction_->setObjectName("actionBookmarksAndNotes");

        gameExportMenu_ = gameMenu_->addMenu(QObject::tr("Export & share"));
        gameExportMenu_->setObjectName(QStringLiteral("menuGameExport"));
        exportPgnToolbarAction_ = gameExportMenu_->addAction(style()->standardIcon(QStyle::SP_DialogSaveButton), QObject::tr("Export PGN…"), this, [this] { exportCurrentGamePgn(); });
        exportPgnToolbarAction_->setObjectName(QStringLiteral("actionExportCurrentPgn"));
        exportPgnToolbarAction_->setToolTip(QObject::tr("Save current game as PGN file"));
        exportPdfReportAction_ = gameExportMenu_->addAction(style()->standardIcon(QStyle::SP_FileDialogDetailedView), QObject::tr("Export game report as PDF…"), this, [this] { exportCurrentGamePdfReport(); });
        exportPdfReportAction_->setObjectName(QStringLiteral("actionExportPdfReport"));
        exportHtmlReportAction_ = gameExportMenu_->addAction(QObject::tr("Export game report as HTML…"), this, [this] { exportCurrentGameHtmlReport(); });
        exportHtmlReportAction_->setObjectName(QStringLiteral("actionExportHtmlReport"));
        exportJsonReportAction_ = gameExportMenu_->addAction(QObject::tr("Export game report as JSON…"), this, [this] { exportCurrentGameJsonReport(); });
        exportJsonReportAction_->setObjectName(QStringLiteral("actionExportJsonReport"));
        gameExportMenu_->addSeparator();
        shareGame_ = gameExportMenu_->addAction(QObject::tr("Share game…"), this, [this] { shareCurrentGame(); });
        shareGame_->setObjectName("actionShareGame");
        sharePgnOnlineAction_ = gameExportMenu_->addAction(QObject::tr("Share game as link on zelyra.eu…"), this, [this] { shareCurrentGameOnZelyra(); });
        sharePgnOnlineAction_->setObjectName(QStringLiteral("actionSharePgnOnline"));
        sharedGamesAction_ = gameExportMenu_->addAction(QObject::tr("Shared games…"), this, [this] { showSharedGames(); });
        sharedGamesAction_->setObjectName("actionSharedGames");

        gameHardwareMenu_ = gameMenu_->addMenu(QObject::tr("Boards & hardware"));
        gameHardwareMenu_->setObjectName(QStringLiteral("menuGameHardware"));
        electronicBoardAction_ = gameHardwareMenu_->addAction(QObject::tr("Electronic chessboard (DGT / ChessLink / Certabo / Chessnut)…"), this, [this] {
            if (!electronicBoardDialog_) {
                electronicBoardDialog_ = new zelyrachess::ui::ElectronicBoardDialog(
                    [this] { return board_ ? board_->currentPosition() : zelyrachess::chess::Position{}; },
                    [this](zelyrachess::chess::Move mv) { return board_ && board_->playMove(mv); },
                    this);
                electronicBoardDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
            }
            electronicBoardDialog_->show();
            electronicBoardDialog_->raise();
            electronicBoardDialog_->activateWindow();
        });
        electronicBoardAction_->setObjectName(QStringLiteral("actionElectronicBoard"));
        retryRecovery_ = gameMenu_->addAction(QObject::tr("Retry recovery"));
        retryRecovery_->setObjectName("actionRetryRecovery");
        retryRecovery_->setToolTip(QObject::tr("Available when the current game has no unsaved changes."));
        retryRecovery_->setVisible(false);
        QObject::connect(retryRecovery_, &QAction::triggered, this, [this] {
            if (!recoveryLockFailed_ || board_->hasUnsavedChanges()) return;
            recoveryLockFailed_ = false;
            recoveryBlocked_ = false;
            recoveryChecked_ = false;
            checkRecovery();
        });

        viewMenu_ = menuBar()->addMenu(QObject::tr("View"));
        viewMenu_->setObjectName(QStringLiteral("viewMenu"));
        flip_ = viewMenu_->addAction(style()->standardIcon(QStyle::SP_BrowserReload), QObject::tr("Flip board"));
        flip_->setObjectName("actionFlipBoard");
        QObject::connect(flip_, &QAction::triggered, this, [this] {
            if (isVariantEmbeddedActive()) { embeddedVariantView_->toggleFlip(); return; }
            if (isXiangqiEmbeddedActive()) { embeddedXiangqiView_->toggleFlip(); return; }
            if (board_ && !dualViewActive_) {
                board_->flip();
                updateCapturedMaterialBars();
                if (!shouldShowEngineArrowFor(board_->currentPosition())) {
                    board_->clearEngineArrows();
                }
            }
        });
        viewDualMenu_ = viewMenu_->addMenu(QObject::tr("Dual view"));
        viewDualMenu_->setObjectName(QStringLiteral("menuViewDualView"));
        dualViewAction_ = viewDualMenu_->addAction(QObject::tr("Dual view"));
        dualViewAction_->setObjectName(QStringLiteral("actionDualView"));
        dualViewAction_->setCheckable(true);
        detachDualViewAction_ = viewDualMenu_->addAction(QObject::tr("Dual view on 2nd monitor"));
        detachDualViewAction_->setObjectName(QStringLiteral("actionDetachDualView"));
        detachDualViewAction_->setCheckable(true);
        QObject::connect(detachDualViewAction_, &QAction::toggled, this, [this](bool detached) {
            setDualViewDetached(detached);
        });
        dualViewSidebarAction_ = viewDualMenu_->addAction(QObject::tr("Right sidebar in dual view"));
        dualViewSidebarAction_->setObjectName(QStringLiteral("actionDualViewSidebar"));
        dualViewSidebarAction_->setCheckable(true);
        dualViewSidebarAction_->setChecked(dualViewShowRightSidebar_);
        QObject::connect(dualViewSidebarAction_, &QAction::toggled, this, [this](bool showSidebar) {
            setDualViewShowRightSidebar(showSidebar);
        });
        QObject::connect(dualViewAction_, &QAction::toggled, this, [this](bool enabled) {
            if (enabled && mode_ != Mode::Local) {
                const QSignalBlocker blocker(dualViewAction_);
                dualViewAction_->setChecked(false);
                return;
            }
            setDualViewEnabled(enabled);
        });
        viewMenu_->addSeparator();

        viewBoardDisplayMenu_ = viewMenu_->addMenu(QObject::tr("Board & display"));
        viewBoardDisplayMenu_->setObjectName(QStringLiteral("menuViewBoardDisplay"));
        darkBoard_ = viewBoardDisplayMenu_->addAction(QObject::tr("Dark board"));
        boardThemeMenu_ = viewBoardDisplayMenu_->addMenu(QObject::tr("Board theme"));
        boardThemeMenu_->setObjectName(QStringLiteral("menuBoardTheme"));
        auto addBoardThemePreset = [this](const QString& label, const QString& objName, const QColor& light, const QColor& dark) {
            auto* act = boardThemeMenu_->addAction(label);
            act->setObjectName(objName);
            QObject::connect(act, &QAction::triggered, this, [this, light, dark] {
                gameBoardAppearance_.light = light;
                gameBoardAppearance_.dark = dark;
                if (settings_)
                    zelyrachess::ui::writeBoardAppearance(*settings_, zelyrachess::ui::BoardProfile::Game, gameBoardAppearance_);
                applyGameBoardAppearance();
            });
            return act;
        };
        boardThemeSlateAction_ = addBoardThemePreset(QObject::tr("Zelyra Slate (Default)"), QStringLiteral("actionBoardThemeSlate"), QColor(), QColor());
        boardThemeWoodAction_ = addBoardThemePreset(QObject::tr("Classic Wood"), QStringLiteral("actionBoardThemeWood"), QColor(QStringLiteral("#f0d9b5")), QColor(QStringLiteral("#b58863")));
        boardThemeGreenAction_ = addBoardThemePreset(QObject::tr("Tournament Green"), QStringLiteral("actionBoardThemeGreen"), QColor(QStringLiteral("#eeeed2")), QColor(QStringLiteral("#769656")));
        boardThemeBlueAction_ = addBoardThemePreset(QObject::tr("Blue Gray"), QStringLiteral("actionBoardThemeBlue"), QColor(QStringLiteral("#dee3e6")), QColor(QStringLiteral("#8ca2ad")));

        engineArrowMenu_ = viewBoardDisplayMenu_->addMenu(QObject::tr("Engine best-move arrow"));
        engineArrowMenu_->setObjectName(QStringLiteral("menuEngineArrow"));
        viewBoardDisplayMenu_->addSeparator();
        clockPlacementMenu_ = viewBoardDisplayMenu_->addMenu(QObject::tr("Chess clock position"));
        clockPlacementMenu_->setObjectName(QStringLiteral("menuClockPlacement"));
        auto* clockPlacementGroup = new QActionGroup(this);
        clockPlacementGroup->setExclusive(true);
        auto addClockPlacementAction = [this, clockPlacementGroup](const QString& label, const QString& objName, ClockPlacement placement) {
            auto* act = clockPlacementMenu_->addAction(label);
            act->setObjectName(objName);
            act->setCheckable(true);
            act->setChecked(clockPlacement_ == placement);
            clockPlacementGroup->addAction(act);
            QObject::connect(act, &QAction::triggered, this, [this, placement] {
                setClockPlacement(placement, true);
            });
            return act;
        };
        clockPlacementStatusAction_ = addClockPlacementAction(QObject::tr("Status bar (default)"), QStringLiteral("actionClockPlacementStatusBar"), ClockPlacement::StatusBar);
        clockPlacementRightAction_ = addClockPlacementAction(QObject::tr("Right of board (stacked)"), QStringLiteral("actionClockPlacementRight"), ClockPlacement::BoardRight);
        clockPlacementLeftAction_ = addClockPlacementAction(QObject::tr("Left of board (stacked)"), QStringLiteral("actionClockPlacementLeft"), ClockPlacement::BoardLeft);
        clockPlacementTopAction_ = addClockPlacementAction(QObject::tr("Above board (side by side)"), QStringLiteral("actionClockPlacementTop"), ClockPlacement::BoardTop);
        clockPlacementBottomAction_ = addClockPlacementAction(QObject::tr("Below board (side by side)"), QStringLiteral("actionClockPlacementBottom"), ClockPlacement::BoardBottom);
        moveListDisplayMenu_ = viewBoardDisplayMenu_->addMenu(QObject::tr("Move history display"));
        moveListDisplayMenu_->setObjectName(QStringLiteral("menuMoveListDisplay"));
        auto* moveOrderGroup = new QActionGroup(this);
        moveOrderGroup->setExclusive(true);
        moveListTopToBottomAction_ = moveListDisplayMenu_->addAction(QObject::tr("Top to bottom (1 → N)"));
        moveListTopToBottomAction_->setObjectName(QStringLiteral("actionMoveListTopToBottom"));
        moveListTopToBottomAction_->setCheckable(true);
        moveOrderGroup->addAction(moveListTopToBottomAction_);
        QObject::connect(moveListTopToBottomAction_, &QAction::triggered, this, [this] { setMoveListTopToBottom(true); });
        moveListBottomToTopAction_ = moveListDisplayMenu_->addAction(QObject::tr("Bottom to top (newest first)"));
        moveListBottomToTopAction_->setObjectName(QStringLiteral("actionMoveListBottomToTop"));
        moveListBottomToTopAction_->setCheckable(true);
        moveOrderGroup->addAction(moveListBottomToTopAction_);
        QObject::connect(moveListBottomToTopAction_, &QAction::triggered, this, [this] { setMoveListTopToBottom(false); });
        moveListDisplayMenu_->addSeparator();
        auto* moveStyleGroup = new QActionGroup(this);
        moveStyleGroup->setExclusive(true);
        moveListFigurinesAction_ = moveListDisplayMenu_->addAction(QObject::tr("With piece figurines"));
        moveListFigurinesAction_->setObjectName(QStringLiteral("actionMoveListFigurines"));
        moveListFigurinesAction_->setCheckable(true);
        moveStyleGroup->addAction(moveListFigurinesAction_);
        QObject::connect(moveListFigurinesAction_, &QAction::triggered, this, [this] { setMoveListShowFigurines(true); });
        moveListClassicAction_ = moveListDisplayMenu_->addAction(QObject::tr("Classic move list"));
        moveListClassicAction_->setObjectName(QStringLiteral("actionMoveListClassic"));
        moveListClassicAction_->setCheckable(true);
        moveStyleGroup->addAction(moveListClassicAction_);
        QObject::connect(moveListClassicAction_, &QAction::triggered, this, [this] { setMoveListShowFigurines(false); });
        updateMoveListDisplayControls();
        auto* arrowGroup = new QActionGroup(this);
        arrowGroup->setExclusive(true);
        const int savedArrowMode = settings_
            ? settings_->value(QStringLiteral("ui/engineArrowMode_v1"),
                               settings_->value(QStringLiteral("ui/showEngineArrow_v1"), true).toBool() ? 1 : 0).toInt()
            : 1;
        engineArrowMode_ = savedArrowMode == 0 ? EngineArrowMode::Off
                         : savedArrowMode == 2 ? EngineArrowMode::OpponentOnly
                         : EngineArrowMode::Both;
        auto addArrowModeAction = [this, arrowGroup](const QString& label, const QString& objName, EngineArrowMode mode) {
            auto* act = engineArrowMenu_->addAction(label);
            act->setObjectName(objName);
            act->setCheckable(true);
            act->setChecked(engineArrowMode_ == mode);
            arrowGroup->addAction(act);
            QObject::connect(act, &QAction::triggered, this, [this, mode] {
                setEngineArrowMode(mode);
            });
            return act;
        };
        engineArrowOffAction_ = addArrowModeAction(QObject::tr("Off"), QStringLiteral("actionEngineArrowOff"), EngineArrowMode::Off);
        engineArrowBothAction_ = addArrowModeAction(QObject::tr("Both sides"), QStringLiteral("actionEngineArrowBoth"), EngineArrowMode::Both);
        engineArrowOpponentAction_ = addArrowModeAction(QObject::tr("Opponent only"), QStringLiteral("actionEngineArrowOpponentOnly"), EngineArrowMode::OpponentOnly);
        showEngineArrowAction_ = engineArrowBothAction_;
        darkBoard_->setObjectName("actionDarkBoard");
        darkBoard_->setCheckable(true);
        QObject::connect(darkBoard_, &QAction::toggled, this, [this](bool enabled) {
            gameBoardAppearance_.shaded = enabled;
            if (settings_)
                zelyrachess::ui::writeBoardAppearance(*settings_, zelyrachess::ui::BoardProfile::Game, gameBoardAppearance_);
            applyGameBoardAppearance();
        });
        updateNetwork_ = new QNetworkAccessManager(this);
        helpMenu_ = menuBar()->addMenu(QObject::tr("Help"));
        updateAction_ = helpMenu_->addAction(QObject::tr("Check for updates…"));
        updateAction_->setObjectName(QStringLiteral("actionCheckForUpdates"));
        QObject::connect(updateAction_, &QAction::triggered, this, [this] { checkForUpdates(); });
        onlineAction_ = helpMenu_->addAction(QObject::tr("ZelyraChess Online"));
        onlineAction_->setObjectName(QStringLiteral("actionZelyraOnline"));
        onlineAction_->setData(QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess")));
        QObject::connect(onlineAction_, &QAction::triggered, this, [] {
            (void)QDesktopServices::openUrl(QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess")));
        });
        feedbackAction_ = helpMenu_->addAction(QObject::tr("Report bug / suggest improvement…"));
        feedbackAction_->setObjectName(QStringLiteral("actionReportFeedback"));
        feedbackAction_->setData(QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess#feedback")));
        QObject::connect(feedbackAction_, &QAction::triggered, this, [] {
            (void)QDesktopServices::openUrl(QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess#feedback")));
        });
        if (zelyrachess::ui::SupportDialog::isConfiguredPayPalMeUrl(QString::fromLatin1(ZELYRACHESS_PAYPAL_ME_URL))) {
            supportAction_ = helpMenu_->addAction(QObject::tr("Support development"));
            supportAction_->setObjectName(QStringLiteral("actionSupportDevelopment"));
            QObject::connect(supportAction_, &QAction::triggered, this, [this] {
                zelyrachess::ui::SupportDialog dialog(this);
                dialog.exec();
            });
        }
        aboutAction_ = helpMenu_->addAction(QObject::tr("About ZelyraChess"));
        aboutAction_->setObjectName("actionAbout");
        QObject::connect(aboutAction_, &QAction::triggered, this, [this] {
            QMessageBox box(QMessageBox::Information, QObject::tr("About ZelyraChess"),
                QObject::tr("Version %1 (GPL-3.0-or-later)").arg(QCoreApplication::applicationVersion()),
                QMessageBox::Close, this);
            QPushButton* supportButton = nullptr;
            if (supportAction_) supportButton = box.addButton(QObject::tr("Support development"), QMessageBox::ActionRole);
            box.exec();
            if (supportButton && box.clickedButton() == supportButton) {
                zelyrachess::ui::SupportDialog dialog(this);
                dialog.exec();
            }
        });

        // Keep the familiar order: File, Game, View, Engine, Database, Help.
        menuBar()->insertMenu(helpMenu_->menuAction(), databaseMenu_);
        menuBar()->insertMenu(databaseMenu_->menuAction(), engineMenu_);
        onlineMenu_ = menuBar()->addMenu(QObject::tr("Play Online"));
        onlineMenu_->setObjectName(QStringLiteral("onlineMenu"));
        onlinePlayZelyraAction_ = onlineMenu_->addAction(QObject::tr("Play over Internet (zelyra.eu)…"), this, [this] { showOnlinePlayDialog(0); });
        onlinePlayZelyraAction_->setObjectName(QStringLiteral("actionOnlinePlayZelyra"));
        onlinePlayZelyraAction_->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+O")));
        onlinePlayAction_ = onlineMenu_->addAction(QObject::tr("FICS (freechess.org)…"), this, [this] { showOnlinePlayDialog(1); });
        onlinePlayAction_->setObjectName(QStringLiteral("actionOnlinePlay"));
        onlinePlayLichessAction_ = onlineMenu_->addAction(QObject::tr("Lichess (Board API)…"), this, [this] { showOnlinePlayDialog(2); });
        onlinePlayLichessAction_->setObjectName(QStringLiteral("actionOnlinePlayLichess"));
        menuBar()->insertMenu(helpMenu_->menuAction(), onlineMenu_);

        toolbar_ = addToolBar(QObject::tr("Game"));
        toolbar_->setObjectName("gameToolbar"); toolbar_->setMovable(true);
        toolbar_->setToolButtonStyle(Qt::ToolButtonIconOnly);
        toolbar_->setIconSize(QSize(22, 22));
        // Icons for actions that are promoted into the toolbar.
        if (playEngineAction_) playEngineAction_->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        if (analyzeEngineAction_) analyzeEngineAction_->setIcon(style()->standardIcon(QStyle::SP_FileDialogContentsView));
        if (editPosition_) editPosition_->setIcon(style()->standardIcon(QStyle::SP_FileDialogListView));
        if (pauseGameAction_) pauseGameAction_->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
        if (gameExportMenu_) gameExportMenu_->menuAction()->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
        // Group 1 – game: New game (labelled primary button), Undo, Redo.
        toolbar_->addAction(newGame_);
        toolbar_->addAction(undo_);
        toolbar_->addAction(redo_);
        toolbar_->addSeparator();
        // Group 2 – board: flip, edit position.
        toolbar_->addAction(flip_);
        toolbar_->addAction(editPosition_);
        toolbar_->addSeparator();
        // Group 3 – opponent & analysis: play engine, analyze position, pause.
        toolbar_->addAction(playEngineAction_);
        toolbar_->addAction(analyzeEngineAction_);
        toolbar_->addAction(pauseGameAction_);
        toolbar_->addSeparator();
        // Group 4 – export & share as a single drop-down (PGN, PDF, HTML, JSON, links).
        toolbar_->addAction(gameExportMenu_->menuAction());
        if (auto* newButton = qobject_cast<QToolButton*>(toolbar_->widgetForAction(newGame_))) {
            newButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            newButton->setObjectName(QStringLiteral("toolbarNewGameButton"));
        }
        if (auto* exportButton = qobject_cast<QToolButton*>(toolbar_->widgetForAction(gameExportMenu_->menuAction())))
            exportButton->setPopupMode(QToolButton::InstantPopup);
        refreshToolbarToolTips();
        viewPanelsMenu_ = viewMenu_->addMenu(QObject::tr("Panels & toolbars"));
        viewPanelsMenu_->setObjectName(QStringLiteral("menuViewPanels"));
        moveHistoryVisibilityAction_ = new QAction(QObject::tr("Move history"), this);
        moveHistoryVisibilityAction_->setObjectName(QStringLiteral("actionToggleMoveHistoryDock"));
        moveHistoryVisibilityAction_->setCheckable(true);
        moveHistoryVisibilityAction_->setChecked(dock_->isVisible());
        QObject::connect(moveHistoryVisibilityAction_, &QAction::toggled, dock_, &QDockWidget::setVisible);
        // Qt reports child bars as hidden while the top-level window is minimized.
        // Defer synchronization until that transient state is over so the menu
        // actions do not turn a window-manager minimize into a user hide action.
        QObject::connect(dock_, &QDockWidget::visibilityChanged, this, [this](bool) {
            QTimer::singleShot(0, this, [this] {
                if (isMinimized()) return;
                const QSignalBlocker blocker(moveHistoryVisibilityAction_);
                moveHistoryVisibilityAction_->setChecked(dock_->isVisible());
                if (dualViewActive_ && !dualViewDetached_) syncDualViewBoardGeometry(true);
            });
        });
        viewPanelsMenu_->addAction(moveHistoryVisibilityAction_);
        engineVisibilityAction_ = new QAction(QObject::tr("Engine analysis"), this);
        engineVisibilityAction_->setObjectName(QStringLiteral("actionToggleEngineDock"));
        engineVisibilityAction_->setCheckable(true);
        engineVisibilityAction_->setChecked(engineDock_->isVisible());
        QObject::connect(engineVisibilityAction_, &QAction::toggled, engineDock_, &QDockWidget::setVisible);
        QObject::connect(engineDock_, &QDockWidget::visibilityChanged, this, [this](bool) {
            QTimer::singleShot(0, this, [this] {
                if (isMinimized()) return;
                const QSignalBlocker blocker(engineVisibilityAction_);
                engineVisibilityAction_->setChecked(engineDock_->isVisible());
                if (dualViewActive_ && !dualViewDetached_) syncDualViewBoardGeometry(true);
            });
        });
        viewPanelsMenu_->addAction(engineVisibilityAction_);
        engineLogVisibilityAction_ = new QAction(QWidget::tr("Engine log"), this);
        engineLogVisibilityAction_->setObjectName(QStringLiteral("actionToggleEngineLogDock"));
        engineLogVisibilityAction_->setCheckable(true);
        engineLogVisibilityAction_->setChecked(false);
        QObject::connect(engineLogVisibilityAction_, &QAction::toggled, this, [this](bool showDetached) {
            setEngineLogDetached(showDetached);
        });
        QObject::connect(engineOutputDock_, &QDockWidget::visibilityChanged, this, [this](bool visible) {
            QTimer::singleShot(0, this, [this, visible] {
                if (isMinimized()) return;
                if (!visible && engineLogDetached_) {
                    setEngineLogDetached(false);
                }
                const QSignalBlocker blocker(engineLogVisibilityAction_);
                engineLogVisibilityAction_->setChecked(engineLogDetached_ && engineOutputDock_->isVisible());
            });
        });
        viewPanelsMenu_->addAction(engineLogVisibilityAction_);
        viewPanelsMenu_->addSeparator();
        toolbarVisibilityAction_ = new QAction(QObject::tr("Game toolbar"), this);
        toolbarVisibilityAction_->setObjectName(QStringLiteral("actionToggleGameToolbar"));
        toolbarVisibilityAction_->setCheckable(true);
        toolbarVisibilityAction_->setChecked(toolbar_->isVisible());
        QObject::connect(toolbarVisibilityAction_, &QAction::toggled, toolbar_, &QToolBar::setVisible);
        QObject::connect(toolbar_, &QToolBar::visibilityChanged, this, [this](bool) {
            QTimer::singleShot(0, this, [this] {
                if (isMinimized()) return;
                const QSignalBlocker blocker(toolbarVisibilityAction_);
                toolbarVisibilityAction_->setChecked(toolbar_->isVisible());
            });
        });
        viewPanelsMenu_->addAction(toolbarVisibilityAction_);
        statusBarVisibilityAction_ = viewPanelsMenu_->addAction(QObject::tr("Status bar"));
        statusBarVisibilityAction_->setObjectName(QStringLiteral("actionToggleStatusBar"));
        statusBarVisibilityAction_->setCheckable(true);
        statusBarVisibilityAction_->setChecked(true);
        QObject::connect(statusBarVisibilityAction_, &QAction::toggled, statusBar(), &QStatusBar::setVisible);
        if (settings_) statusBarVisibilityAction_->setChecked(settings_->value("window/statusBarVisible_v1", true).toBool());

        viewLayoutsMenu_ = viewMenu_->addMenu(QObject::tr("Layout templates"));
        viewLayoutsMenu_->setObjectName(QStringLiteral("menuViewLayouts"));
        exportDefaultLayoutAction_ = viewLayoutsMenu_->addAction(QObject::tr("Save / export current layout as default…"), this, [this] {
            exportCurrentLayoutAsDefault();
        });
        exportDefaultLayoutAction_->setObjectName(QStringLiteral("actionExportDefaultLayout"));
        importDefaultLayoutAction_ = viewLayoutsMenu_->addAction(QObject::tr("Import layout template…"), this, [this] {
            importLayoutTemplate();
        });
        importDefaultLayoutAction_->setObjectName(QStringLiteral("actionImportDefaultLayout"));
        toolbar_->addSeparator();
        engineMatchPaceLabel_ = new QLabel(QObject::tr("Move pace"), toolbar_);
        engineMatchPaceLabel_->setObjectName(QStringLiteral("engineMatchPaceLabel"));
        toolbar_->addWidget(engineMatchPaceLabel_);
        engineMatchPace_ = new QComboBox(toolbar_);
        engineMatchPace_->setObjectName(QStringLiteral("engineMatchPace"));
        populateEngineMatchPace(engineMatchPace_, engineMatchDelayMs_);
        engineMatchPace_->setToolTip(QObject::tr("Pause before each engine turn so you can follow the moves."));
        toolbar_->addWidget(engineMatchPace_);
        engineMatchPaceLabel_->hide();
        engineMatchPace_->hide();
        QObject::connect(engineMatchPace_, &QComboBox::currentIndexChanged, this, [this](int index) {
            if (index < 0) return;
            engineMatchDelayMs_ = engineMatchPace_->currentData().toInt();
            if (settings_) settings_->setValue(QStringLiteral("game/engine_match_move_delay_ms_v1"), engineMatchDelayMs_);
            if (engineMatchTurnTimer_.isActive()) scheduleEngineMatchTurn();
        });

        setupSpecialistTabs();
        if (settings_) {
            const auto tab = settings_->value(QStringLiteral("ui/analysisWorkspaceTab_v1"), 0).toInt();
            analysisWorkspace_->setCurrentIndex(std::clamp(tab, 0, analysisWorkspace_->count() - 1));
        }
        workspaceController_ = new zelyrachess::ui::WorkspaceController(*this, *viewMenu_, *engineDock_,
            *dock_, *analysisWorkspace_, *darkBoard_, *statusBarVisibilityAction_, *dualViewAction_, settings_);
        installBoardHandler(board_);
        const auto syzygySetting = QStringLiteral("tablebase/syzygyPaths");
        if (settings_ && settings_->contains(syzygySetting)) {
            tablebasePaths_ = settings_->value(syzygySetting).toStringList();
        } else {
            const auto appendIfUsable = [this](const QString& path) {
                const QDir directory(path);
                if (!directory.exists()) return;
                const auto files = directory.entryList({QStringLiteral("*.rtbw"), QStringLiteral("*.rtbz")}, QDir::Files);
                if (files.isEmpty()) return;
                const auto normalized = QDir::cleanPath(directory.absolutePath());
                if (!tablebasePaths_.contains(normalized)) tablebasePaths_.push_back(normalized);
            };
#if defined(ZELYRACHESS_BUILTIN_SYZYGY_SOURCE_DIR)
            appendIfUsable(QStringLiteral(ZELYRACHESS_BUILTIN_SYZYGY_SOURCE_DIR));
#endif
            const auto installed = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                QStringLiteral("zelyrachess/tablebases/syzygy-3-4"), QStandardPaths::LocateDirectory);
            for (const auto& directory : installed) appendIfUsable(directory);
            if (settings_ && !tablebasePaths_.isEmpty()) settings_->setValue(syzygySetting, tablebasePaths_);
        }
        tablebaseWatcher_ = new QFutureWatcher<std::pair<quint64, zelyrachess::tablebase::Probe>>(this);
        QObject::connect(tablebaseWatcher_, &QFutureWatcher<std::pair<quint64, zelyrachess::tablebase::Probe>>::finished,
                         this, [this] { finishTablebaseProbe(); });
        updateTablebaseStatus();
        probeCurrentPosition();
        resetEvaluationGraphForBoard(board_);
        modeLabel_ = new QLabel(this);
        modeLabel_->setObjectName("gameModeStatus");
        statusBar()->addPermanentWidget(modeLabel_);
        openingLabel_ = new QLabel(this);
        openingLabel_->setObjectName(QStringLiteral("openingStatus"));
        openingLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        statusBar()->addPermanentWidget(openingLabel_, 1);
        updateModeLabel();
        updateOpeningLabel();
        statusClockContainer_ = new QWidget(this);
        statusClockContainer_->setObjectName(QStringLiteral("statusClockContainer"));
        statusClockLayout_ = new QHBoxLayout(statusClockContainer_);
        statusClockLayout_->setContentsMargins(0, 0, 0, 0);
        statusClockLayout_->setSpacing(6);
        whiteClockLabel_ = new QLabel(statusClockContainer_); whiteClockLabel_->setObjectName("whiteClock"); whiteClockLabel_->setAccessibleName(QWidget::tr("White clock"));
        blackClockLabel_ = new QLabel(statusClockContainer_); blackClockLabel_->setObjectName("blackClock"); blackClockLabel_->setAccessibleName(QWidget::tr("Black clock"));
        for (auto* clockLabel : {whiteClockLabel_, blackClockLabel_}) {
            clockLabel->setAlignment(Qt::AlignCenter);
            clockLabel->setCursor(Qt::OpenHandCursor);
            clockLabel->setContextMenuPolicy(Qt::CustomContextMenu);
            clockLabel->installEventFilter(this);
            QObject::connect(clockLabel, &QWidget::customContextMenuRequested, this, [this, clockLabel](const QPoint& pos) {
                if (clockPlacementMenu_) clockPlacementMenu_->exec(clockLabel->mapToGlobal(pos));
            });
        }
        if (boardClockPanel_) {
            boardClockPanel_->installEventFilter(this);
            QObject::connect(boardClockPanel_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
                if (clockPlacementMenu_) clockPlacementMenu_->exec(boardClockPanel_->mapToGlobal(pos));
            });
        }
        if (clockDragGrip_) clockDragGrip_->installEventFilter(this);
        statusBar()->addPermanentWidget(statusClockContainer_);
        applyClockPlacement();
        clockTimer_.setInterval(100);
        QObject::connect(&clockTimer_, &QTimer::timeout, this, [this] { updateClockDisplay(); });
        if (settings_) applyTimeControlPreset(settings_->value("game/time_control_preset_v1", 0).toInt());
        resetClock('w');
        updateActions();

        reloadBoardAppearance();
        if (settings_) {
            restoredGeometry_ = restoreGeometry(settings_->value("window/geometry_v1").toByteArray());
            const auto dockState = settings_->value("window/docks_v2").toByteArray();
            restoredDockLayout_ = !dockState.isEmpty() && restoreState(dockState, 2);
        }
        if (!restoredDockLayout_) {
            const auto state = zelyrachess::ui::studioDockState();
            restoredDockLayout_ = !state.isEmpty() && restoreState(state, 2);
        }
        if (!restoredDockLayout_) QTimer::singleShot(0, this, [this] {
            if (width() <= 0 || height() <= 0) return;
            resizeDocks({engineDock_}, {width() / 2}, Qt::Horizontal);
            resizeDocks({engineDock_, dock_}, {height() / 3, height() / 3}, Qt::Vertical);
        });
        // Keep engine log embedded inside the right sidebar "Log" tab by default (even if an older dock state tried to show it).
        if (!engineLogDetached_ && engineOutputDock_) {
            engineOutputDock_->hide();
        }
        QTimer::singleShot(250, this, [this] { autoStartDefaultEngine(false); });
    }

    [[nodiscard]] Board* board() const { return board_; }
    [[nodiscard]] QTabWidget* gameTabs() const { return tabs_; }
    [[nodiscard]] QMenu* viewMenu() const { return viewMenu_; }
    [[nodiscard]] QMenu* fileMenu() const { return fileMenu_; }
    [[nodiscard]] QAction* exitAction() const { return exitAction_; }
    void setGameSoundHandler(std::function<void(zelyrachess::ui::GameSound)> handler) {
        gameSoundHandler_ = std::move(handler);
    }
    void reloadBoardAppearance() {
        using namespace zelyrachess::ui;
        gameBoardAppearance_ = readBoardAppearance(settings_, BoardProfile::Game);
        dualBoardAppearance_ = readBoardAppearance(settings_, BoardProfile::Dual);
        {
            const QSignalBlocker blocker(darkBoard_);
            darkBoard_->setChecked(gameBoardAppearance_.shaded);
        }
        applyGameBoardAppearance();
        if (auto* training = findChild<TrainingDialog*>())
            training->setBoardAppearance(readBoardAppearance(settings_, BoardProfile::Training));
        if (openingWorkspace_) openingWorkspace_->reloadBoardAppearance();
    }
    [[nodiscard]] bool restoredGeometry() const { return restoredGeometry_; }
    [[nodiscard]] bool restoredDockLayout() const { return restoredDockLayout_; }
    bool startEngineProgram(const QString& program, const QStringList& arguments = {}, const QString& argumentsText = {}) {
        if(program.isEmpty() || engine_.state()!=zelyrachess::engine::UciProcess::State::Stopped) return false;
        engineDock_->show();
        startEngine(program,arguments,argumentsText);
        return engine_.state()!=zelyrachess::engine::UciProcess::State::Failed;
    }
    bool startEngineMatchProgram(const QString& whiteProgram, const QString& blackProgram,
                                 const QStringList& whiteArguments = {}, const QStringList& blackArguments = {},
                                 bool confirmDiscard = true, std::optional<zelyrachess::game::Game> preset = std::nullopt) {
        if (whiteProgram.isEmpty() || blackProgram.isEmpty() || pendingEngineMatchStart_ ||
            (confirmDiscard && !board_->confirmDiscard())) return false;
        pendingEngineMatchWhiteProgram_ = whiteProgram;
        pendingEngineMatchBlackProgram_ = blackProgram;
        pendingEngineMatchWhiteArguments_ = whiteArguments;
        pendingEngineMatchBlackArguments_ = blackArguments;
        pendingEngineMatchGame_ = std::move(preset);
        pendingEngineMatchStart_ = true;
        engineDock_->show();
        board_->setEnabled(false);
        if (engineMatch_.ready() && (whiteProgram != engineMatchWhiteProgram_ || blackProgram != engineMatchBlackProgram_ ||
            whiteArguments != engineMatchWhiteArguments_ || blackArguments != engineMatchBlackArguments_)) {
            engineMatch_.shutdown();
            updateActions();
            return true;
        }
        if (!engineMatch_.start(whiteProgram, whiteArguments, blackProgram, blackArguments)) {
            pendingEngineMatchStart_ = false;
            board_->setEnabled(true);
            updateActions();
            return false;
        }
        engineMatchWhiteProgram_ = whiteProgram;
        engineMatchBlackProgram_ = blackProgram;
        engineMatchWhiteArguments_ = whiteArguments;
        engineMatchBlackArguments_ = blackArguments;
        updateActions();
        if (engineMatch_.ready()) QTimer::singleShot(0, this, [this] { beginEngineMatch(); });
        return true;
    }
    void stopEngineMatch() {
        engineMatchTurnTimer_.stop();
        const bool wasStarting = pendingEngineMatchStart_;
        pendingEngineMatchStart_ = false;
        if (wasStarting) engineMatch_.shutdown();
        else engineMatch_.stop();
        if (mode_ == Mode::EngineMatch) mode_ = Mode::Local;
        if (!gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing &&
            clockResult_.isEmpty() && clock_.control().enabled() && !clock_.snapshot().running &&
            !clock_.snapshot().flagged) {
            clock_.resume(clockNow());
            clockTimer_.start();
        }
        board_->setEnabled(!gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing && clockResult_.isEmpty());
        updateModeLabel(); updateActions();
    }

    [[nodiscard]] bool recoveryPending() const { return recoveryQueue_.busy() || recoveryLoading_ || closing_; }
    bool openPgnFileFromPath(const QString& path) {
        const auto probe = zelyrachess::database::probeLegacyChessFormat(path);
        if (!probe.supportedDirectly && probe.format != zelyrachess::database::LegacyChessFormat::Unknown) {
            QMessageBox::information(this, QObject::tr("Unsupported legacy or proprietary format"),
                QObject::tr("<b>%1</b><br><br>%2<br><br><b>Recommended migration:</b> %3")
                    .arg(probe.formatName.toHtmlEscaped(),
                         probe.legalAndTechnicalSummary.toHtmlEscaped(),
                         probe.recommendedMigration.toHtmlEscaped()));
            return false;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, QObject::tr("Could not open PGN file"),
                QObject::tr("Failed to read %1: %2").arg(path, file.errorString()));
            return false;
        }
        constexpr qint64 maxDirectPgnBytes = 10 * 1024 * 1024;
        if (file.size() > maxDirectPgnBytes) {
            QMessageBox::warning(this, QObject::tr("Could not open PGN file"),
                QObject::tr("The file is larger than 10 MiB. Use Database → Import PGN for large archives."));
            return false;
        }
        const auto bytes = file.readAll();
        auto parsed = buildGameFromPgn({bytes.constData(), static_cast<std::size_t>(bytes.size())});
        if (!parsed.game) {
            QMessageBox::warning(this, QObject::tr("Could not open PGN file"), parsed.error);
            return false;
        }
        QString error;
        if (!openGameInNewTab(std::move(*parsed.game), &error)) {
            QMessageBox::warning(this, QObject::tr("Could not open PGN file"), error);
            return false;
        }
        return true;
    }
    bool startFollowingLivePgn(const QString& path) {
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile()) {
            statusBar()->showMessage(QObject::tr("Live PGN file not found: %1").arg(path), 4000);
            return false;
        }
        stopFollowingLivePgn();
        livePgnPath_ = info.absoluteFilePath();
        livePgnTargetBoard_ = board_;
        lastLivePgnBytes_.clear();
        if (!livePgnWatcher_) {
            livePgnWatcher_ = new QFileSystemWatcher(this);
            QObject::connect(livePgnWatcher_, &QFileSystemWatcher::fileChanged, this, [this](const QString&) {
                pollLivePgnBroadcast();
            });
        }
        livePgnWatcher_->addPath(livePgnPath_);
        if (!livePgnPollTimer_) {
            livePgnPollTimer_ = new QTimer(this);
            livePgnPollTimer_->setInterval(1500);
            QObject::connect(livePgnPollTimer_, &QTimer::timeout, this, [this] {
                pollLivePgnBroadcast();
            });
        }
        livePgnPollTimer_->start();
        if (stopLivePgnAction_) stopLivePgnAction_->setEnabled(true);
        (void)pollLivePgnBroadcast();
        return true;
    }
    void stopFollowingLivePgn() {
        if (livePgnPollTimer_) livePgnPollTimer_->stop();
        if (livePgnWatcher_ && !livePgnPath_.isEmpty()) {
            livePgnWatcher_->removePath(livePgnPath_);
        }
        const bool wasActive = !livePgnPath_.isEmpty();
        livePgnPath_.clear();
        livePgnTargetBoard_.clear();
        lastLivePgnBytes_.clear();
        if (stopLivePgnAction_) stopLivePgnAction_->setEnabled(false);
        if (wasActive) {
            statusBar()->showMessage(QObject::tr("Stopped following live PGN broadcast."), 3500);
        }
    }
    [[nodiscard]] bool isFollowingLivePgn() const { return !livePgnPath_.isEmpty(); }
    [[nodiscard]] QString livePgnPath() const { return livePgnPath_; }
    bool pollLivePgnBroadcast() {
        if (livePgnPath_.isEmpty()) return false;
        if (livePgnWatcher_ && !livePgnWatcher_->files().contains(livePgnPath_) && QFileInfo::exists(livePgnPath_)) {
            livePgnWatcher_->addPath(livePgnPath_);
        }
        QFile file(livePgnPath_);
        if (!file.open(QIODevice::ReadOnly)) return false;
        constexpr qint64 kMaxLivePgnBytes = 2 * 1024 * 1024;
        if (file.size() > kMaxLivePgnBytes) return false;
        const QByteArray bytes = file.readAll();
        if (bytes == lastLivePgnBytes_) return false;
        auto parsed = buildGameFromPgn({bytes.constData(), static_cast<std::size_t>(bytes.size())});
        if (!parsed.game) return false;
        lastLivePgnBytes_ = bytes;
        Board* target = livePgnTargetBoard_ ? livePgnTargetBoard_.data() : board_;
        if (!target) return false;
        // Walk to latest mainline node so the broadcast shows the newest move immediately
        std::size_t lastNode = 0;
        std::size_t plyCount = 0;
        auto children = parsed.game->childrenOf(0);
        while (!children.empty()) {
            lastNode = children.front();
            ++plyCount;
            children = parsed.game->childrenOf(lastNode);
        }
        target->loadGame(std::move(*parsed.game));
        (void)target->selectGameNode(lastNode);
        if (target == board_) {
            updateMoves();
            updateCapturedMaterialBars();
            updateOpeningLabel();
            syncDualViewFromActiveBoard();
        }
        statusBar()->showMessage(
            QObject::tr("Live PGN: %1 (%2 plies)").arg(QFileInfo(livePgnPath_).fileName()).arg(plyCount), 4000);
        return true;
    }
    void checkRecovery() {
        if (!sessionStore_.enabled() || recoveryChecked_) return;
        recoveryChecked_ = true;
        recoveryLoading_ = true;
        retryRecovery_->setVisible(false);
        setGameInputEnabled(false);
        showRecoveryActivity();
        const auto store = sessionStore_;
        const auto lease = recoveryLease_;
        recoveryQueue_.submit([store, lease] {
            if (!lease->acquire()) return zelyrachess::ui::RecoveryQueue::Result{};
            return zelyrachess::ui::RecoveryQueue::Result{true, store.load()};
        },
            [this](zelyrachess::ui::RecoveryQueue::Result result) {
                using LoadStatus = zelyrachess::ui::SessionStore::LoadStatus;
                auto loaded = result.load.value_or(zelyrachess::ui::SessionStore::LoadResult{LoadStatus::ReadError, std::nullopt});
                if (!result.ok) {
                    recoveryBlocked_ = true;
                    recoveryLockFailed_ = true;
                    retryRecovery_->setVisible(true);
                    setRecoveryWarningVisible(true);
                    QMessageBox::warning(this, QObject::tr("Recovery failed"),
                        QObject::tr("The recovery file could not be locked. Another instance may be using it, or the directory may be inaccessible. Automatic recovery is disabled until you retry successfully.\n%1")
                            .arg(QDir::toNativeSeparators(sessionStore_.filePath())));
                } else if (loaded.status == LoadStatus::Corrupted || loaded.status == LoadStatus::ReadError) {
                    recoveryBlocked_ = true;
                    setRecoveryWarningVisible(true);
                    QMessageBox::warning(this, QObject::tr("Recovery failed"),
                        QObject::tr("The recovery file could not be read or is invalid. It has been preserved at:\n%1\nAutomatic recovery is disabled for this session.")
                            .arg(QDir::toNativeSeparators(sessionStore_.filePath())));
                } else if (loaded.status == LoadStatus::Loaded) {
                    const auto answer = QMessageBox::question(this, QObject::tr("Restore game?"),
                        QObject::tr("An unsaved game from a previous session was found. Restore it?"),
                        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                    if (answer == QMessageBox::Yes && loaded.game) board_->loadGame(std::move(*loaded.game));
                    else queueRecoveryWrite(std::nullopt, false);
                }
                recoveryLoading_ = false;
                setGameInputEnabled(true);
                if (!recoveryBlocked_ && !recoveryQueue_.hasPending()) recoveryStatus_->clearStatus();
                restoreSavedTabs();
                restoreFullGameAnalysisQueue();
                if (closeWhenLoaded_) { closeWhenLoaded_ = false; QTimer::singleShot(0, this, [this] { close(); }); }
            });
    }

    void shareCurrentGame() {
        if (!board_ || pgnShareReply_) return;
        QMessageBox consent(this);
        consent.setIcon(QMessageBox::Information);
        consent.setWindowTitle(tr("Share game"));
        consent.setText(tr("The complete current game, including its moves and variations, will be uploaded to the ZelyraChess PGN viewer."));
        consent.setInformativeText(tr("Anyone who has the generated link will be able to view the PGN. Only the PGN is sent; no account details or other game data are included. Continue?"));
        auto* uploadButton = consent.addButton(tr("Upload PGN"), QMessageBox::AcceptRole);
        consent.addButton(QMessageBox::Cancel);
        consent.setDefaultButton(QMessageBox::Cancel);
        consent.exec();
        if (consent.clickedButton() != uploadButton) return;

        zelyrachess::notation::PgnError error;
        const auto openingTags = openingTagsForMainLine(board_->game());
        const auto pgn = zelyrachess::notation::formatGamePgn(
            board_->game(), &error, clockPgnOutcome_, clockPgnOutcomeNodeId_, openingTags);
        if (!pgn) {
            QMessageBox::warning(this, tr("Could not share game"),
                tr("The current game could not be exported as PGN: %1").arg(QString::fromStdString(error.message)));
            return;
        }
        shareGame_->setEnabled(false);
        auto* reply = zelyrachess::services::postPgnShare(
            *updateNetwork_, QByteArray::fromStdString(*pgn));
        if (!reply) {
            shareGame_->setEnabled(true);
            QMessageBox::warning(this, tr("PGN is too large"),
                tr("The PGN sharing request exceeds the 32 KiB limit. No data was uploaded."));
            return;
        }
        pgnShareReply_ = reply;
        reply->setReadBufferSize(64 * 1024);
        auto responseBody = std::make_shared<QByteArray>();
        auto responseTooLarge = std::make_shared<bool>(false);
        QObject::connect(reply, &QNetworkReply::readyRead, this, [reply, responseBody, responseTooLarge] {
            const auto part = reply->readAll();
            constexpr qsizetype maxResponseBytes = 64 * 1024;
            if (part.size() > maxResponseBytes - std::min(maxResponseBytes, responseBody->size())) {
                *responseTooLarge = true;
                reply->abort();
                return;
            }
            responseBody->append(part);
        });
        QObject::connect(reply, &QNetworkReply::finished, this,
            [this, reply, responseBody, responseTooLarge, pgn] {
                const auto tail = reply->readAll();
                constexpr qsizetype maxResponseBytes = 64 * 1024;
                if (!*responseTooLarge) {
                    if (tail.size() > maxResponseBytes - std::min(maxResponseBytes, responseBody->size()))
                        *responseTooLarge = true;
                    else responseBody->append(tail);
                }
                const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const auto result = zelyrachess::services::parsePgnShareResponse(
                    status, *responseBody, reply->error() != QNetworkReply::NoError, *responseTooLarge);
                const auto networkMessage = reply->errorString();
                pgnShareReply_ = nullptr;
                reply->deleteLater();

                using ShareStatus = zelyrachess::services::PgnShareResponse::Status;
                if (result.status == ShareStatus::Success) {
                    const QString sharedPgn = QString::fromStdString(*pgn);
                    const QString sharedUrl = result.viewerUrl.toString();
                    const auto storePath = sharedGamesDatabasePath();
                    auto* watcher = new QFutureWatcher<std::optional<zelyrachess::database::SharedGamesError>>(this);
                    QObject::connect(watcher, &QFutureWatcher<std::optional<zelyrachess::database::SharedGamesError>>::finished,
                        this, [this, watcher, viewerUrl = result.viewerUrl] {
                            const auto saveError = watcher->result();
                            watcher->deleteLater();
                            shareGame_->setEnabled(true);
                            showSharedGameResult(viewerUrl, saveError);
                        });
                    watcher->setFuture(QtConcurrent::run([storePath, sharedPgn, sharedUrl] {
                        return zelyrachess::database::SharedGamesStore::save(
                            std::filesystem::path(storePath.toStdString()), sharedPgn.toStdString(), sharedUrl.toStdString());
                    }));
                    return;
                }
                shareGame_->setEnabled(true);
                QString message;
                switch (result.status) {
                case ShareStatus::NetworkError:
                    message = tr("The PGN viewer could not be reached. Check your internet connection and try again."); break;
                case ShareStatus::TooLarge:
                    message = tr("The server response was unexpectedly large. No share link was accepted."); break;
                case ShareStatus::InvalidPgn:
                    message = tr("The PGN viewer rejected this game (HTTP 422). Check that the game can be represented as valid PGN."); break;
                case ShareStatus::RateLimited:
                    message = tr("The PGN viewer is temporarily rate limiting requests (HTTP 429). Please wait and try again."); break;
                case ShareStatus::HttpError:
                    message = tr("The PGN viewer returned an HTTP error (%1). Please try again later.").arg(status); break;
                case ShareStatus::InvalidResponse:
                    message = tr("The PGN viewer returned an invalid response or an unsafe link. No link was opened."); break;
                case ShareStatus::Success: break;
                }
                if (result.status == ShareStatus::NetworkError && !networkMessage.isEmpty())
                    message += QStringLiteral("\n") + networkMessage;
                QMessageBox::warning(this, tr("Could not share game"), message);
            });
    }

    QString sharedGamesDatabasePath() const {
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        return directory.isEmpty() ? QString{} : QDir(directory).filePath(QStringLiteral("shared-games.sqlite"));
    }

    void showSharedGameResult(const QUrl& viewerUrl,
                              const std::optional<zelyrachess::database::SharedGamesError>& saveError) {
        QMessageBox success(this);
        success.setIcon(saveError ? QMessageBox::Warning : QMessageBox::Information);
        success.setWindowTitle(saveError ? tr("Game shared, local save failed") : tr("Game shared and saved"));
        success.setText(saveError ? tr("The game was shared, but could not be saved to the local shared-games database.")
                                  : tr("The game and its public link were saved in your local shared-games database."));
        success.setInformativeText(viewerUrl.toString() + (saveError
            ? QStringLiteral("\n\n") + QString::fromStdString(saveError->message)
            : QStringLiteral("\n\n") + tr("You can find it later under Game → Shared games…")));
        auto* copy = success.addButton(tr("Copy link"), QMessageBox::ActionRole);
        auto* open = success.addButton(tr("Open in browser"), QMessageBox::ActionRole);
        success.addButton(QMessageBox::Close);
        success.exec();
        if (success.clickedButton() == copy) {
            QApplication::clipboard()->setText(viewerUrl.toString());
            statusBar()->showMessage(tr("Share link copied to clipboard."), 4000);
        } else if (success.clickedButton() == open && !QDesktopServices::openUrl(viewerUrl)) {
            QMessageBox::warning(this, tr("Could not open link"), tr("The link was created, but no browser could be opened."));
        }
    }

    void showSharedGames() {
        using Records = std::vector<zelyrachess::database::SharedGameRecord>;
        using Error = std::optional<zelyrachess::database::SharedGamesError>;
        using Result = std::pair<Records, Error>;
        auto* dialog = new QDialog(this);
        zelyrachess::ui::enableDialogMaximizing(*dialog);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(tr("Shared games"));
        dialog->setMinimumSize(780, 500);
        auto* layout = new QVBoxLayout(dialog);
        auto* hint = new QLabel(tr("Previously shared games are kept in a private local database on this device."), dialog);
        hint->setWordWrap(true);
        layout->addWidget(hint);
        auto* table = new QTableWidget(0, 3, dialog);
        table->setObjectName(QStringLiteral("sharedGamesTable"));
        table->setHorizontalHeaderLabels({tr("Shared"), tr("Opening"), tr("Public link")});
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSortingEnabled(false);
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        layout->addWidget(table, 1);
        auto* preview = new QPlainTextEdit(dialog);
        preview->setObjectName(QStringLiteral("sharedGamePgnPreview"));
        preview->setReadOnly(true);
        preview->setPlaceholderText(tr("Select a saved share to preview its PGN."));
        preview->setMaximumHeight(130);
        layout->addWidget(preview);
        auto* buttons = new QHBoxLayout;
        auto* copy = new QPushButton(tr("Copy link"), dialog);
        auto* open = new QPushButton(tr("Open in browser"), dialog);
        auto* load = new QPushButton(tr("Load game"), dialog);
        load->setObjectName(QStringLiteral("loadSharedGameButton"));
        auto* exportButton = new QPushButton(tr("Export PGN…"), dialog);
        auto* remove = new QPushButton(tr("Delete"), dialog);
        auto* close = new QPushButton(tr("Close"), dialog);
        for (auto* button : {copy, open, load, exportButton, remove}) button->setEnabled(false);
        buttons->addWidget(copy); buttons->addWidget(open); buttons->addWidget(load); buttons->addWidget(exportButton);
        buttons->addWidget(remove); buttons->addStretch(1); buttons->addWidget(close);
        layout->addLayout(buttons);
        auto records = std::make_shared<Records>();
        const auto selectedRecord = [table, records]() -> const zelyrachess::database::SharedGameRecord* {
            const int row = table->currentRow();
            return row >= 0 && static_cast<std::size_t>(row) < records->size() ? &(*records)[static_cast<std::size_t>(row)] : nullptr;
        };
        const auto updateSelection = [selectedRecord, preview, copy, open, load, exportButton, remove] {
            const auto* record = selectedRecord();
            const bool enabled = record != nullptr;
            copy->setEnabled(enabled); open->setEnabled(enabled); load->setEnabled(enabled);
            exportButton->setEnabled(enabled); remove->setEnabled(enabled);
            preview->setPlainText(record ? QString::fromStdString(record->pgn) : QString{});
        };
        QObject::connect(table, &QTableWidget::itemSelectionChanged, dialog, updateSelection);
        QObject::connect(copy, &QPushButton::clicked, dialog, [this, selectedRecord] {
            if (const auto* record = selectedRecord()) {
                QApplication::clipboard()->setText(QString::fromStdString(record->viewerUrl));
                statusBar()->showMessage(tr("Share link copied to clipboard."), 4000);
            }
        });
        QObject::connect(open, &QPushButton::clicked, dialog, [this, selectedRecord] {
            if (const auto* record = selectedRecord(); record && !QDesktopServices::openUrl(QUrl(QString::fromStdString(record->viewerUrl))))
                QMessageBox::warning(this, tr("Could not open link"), tr("No browser could be opened."));
        });
        QObject::connect(load, &QPushButton::clicked, dialog, [this, dialog, selectedRecord] {
            const auto* record = selectedRecord();
            if (!record) return;
            auto parsed = buildGameFromPgn(record->pgn);
            if (!parsed.game) {
                QMessageBox::warning(this, tr("Could not load game"), parsed.error);
                return;
            }
            QString error;
            if (!openGameInNewTab(*parsed.game, &error)) {
                QMessageBox::information(this, tr("Could not load game"), error);
                return;
            }
            statusBar()->showMessage(tr("Shared game loaded in a new tab."), 5000);
            dialog->accept();
        });
        QObject::connect(exportButton, &QPushButton::clicked, dialog, [this, selectedRecord] {
            const auto* record = selectedRecord(); if (!record) return;
            const auto path = QFileDialog::getSaveFileName(this, tr("Export shared game as PGN"), {}, tr("PGN files (*.pgn);;All files (*)"));
            if (path.isEmpty()) return;
            QFile file(path);
            const auto pgn = QByteArray::fromStdString(record->pgn);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(pgn) != pgn.size())
                QMessageBox::warning(this, tr("Could not export PGN"), tr("The PGN could not be written to the selected file."));
        });
        QObject::connect(remove, &QPushButton::clicked, dialog, [this, table, records, updateSelection] {
            const int row = table->currentRow();
            if (row < 0 || static_cast<std::size_t>(row) >= records->size()) return;
            const auto id = (*records)[static_cast<std::size_t>(row)].id;
            const auto error = zelyrachess::database::SharedGamesStore::remove(
                std::filesystem::path(sharedGamesDatabasePath().toStdString()), id);
            if (error) { QMessageBox::warning(this, tr("Could not delete shared game"), QString::fromStdString(error->message)); return; }
            table->removeRow(row);
            records->erase(records->begin() + row);
            updateSelection();
        });
        QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);
        auto* watcher = new QFutureWatcher<Result>(dialog);
        QObject::connect(watcher, &QFutureWatcher<Result>::finished, dialog,
            [this, dialog, watcher, table, records, updateSelection] {
                auto result = watcher->result();
                watcher->deleteLater();
                if (result.second) {
                    QMessageBox::warning(this, tr("Could not load shared games"), QString::fromStdString(result.second->message));
                    dialog->accept();
                    return;
                }
                *records = std::move(result.first);
                for (const auto& record : *records) {
                    const int row = table->rowCount(); table->insertRow(row);
                    auto* date = new QTableWidgetItem(QLocale().toString(
                        QDateTime::fromMSecsSinceEpoch(record.sharedAtUnixMs).toLocalTime(), QLocale::ShortFormat));
                    date->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(record.id));
                    table->setItem(row, 0, date);
                    QString opening = tr("Unknown opening");
                    const auto pgn = QString::fromStdString(record.pgn);
                    const QRegularExpression re(QStringLiteral("^\\[Opening \\\"((?:[^\\\\\\\"]|\\\\.)*)\\\"\\]"), QRegularExpression::MultilineOption);
                    const auto match = re.match(pgn);
                    if (match.hasMatch()) opening = match.captured(1);
                    table->setItem(row, 1, new QTableWidgetItem(opening));
                    auto* link = new QTableWidgetItem(QString::fromStdString(record.viewerUrl));
                    link->setToolTip(link->text());
                    table->setItem(row, 2, link);
                }
                updateSelection();
                if (table->rowCount() > 0) table->selectRow(0);
            });
        const auto path = sharedGamesDatabasePath();
        watcher->setFuture(QtConcurrent::run([path] {
            Result result;
            result.second = zelyrachess::database::SharedGamesStore::list(
                std::filesystem::path(path.toStdString()), result.first);
            return result;
        }));
        dialog->resize(920, 600);
        dialog->open();
    }

    void retranslateUi() {
        setWindowTitle(QObject::tr("ZelyraChess"));
        dock_->setWindowTitle(QObject::tr("Move history"));
        engineOutputDock_->setWindowTitle(QWidget::tr("Engine log"));
        moves_->setAccessibleName(QObject::tr("Move history"));
        gameMenu_->setTitle(QObject::tr("Game"));
        if (gameMatchMenu_) gameMatchMenu_->setTitle(QObject::tr("Match & clock"));
        if (gamePositionMenu_) gamePositionMenu_->setTitle(QObject::tr("Position & notes"));
        if (gameExportMenu_) gameExportMenu_->setTitle(QObject::tr("Export & share"));
        if (gameHardwareMenu_) gameHardwareMenu_->setTitle(QObject::tr("Boards & hardware"));
        if (closeTab_) closeTab_->setText(QObject::tr("Close game tab"));
        if (moveListDisplayMenu_) moveListDisplayMenu_->setTitle(QObject::tr("Move history display"));
        if (moveListTopToBottomAction_) moveListTopToBottomAction_->setText(QObject::tr("Top to bottom (1 → N)"));
        if (moveListBottomToTopAction_) moveListBottomToTopAction_->setText(QObject::tr("Bottom to top (newest first)"));
        if (moveListFigurinesAction_) moveListFigurinesAction_->setText(QObject::tr("With piece figurines"));
        if (moveListClassicAction_) moveListClassicAction_->setText(QObject::tr("Classic move list"));
        updateMoveListDisplayControls();
        fileMenu_->setTitle(QObject::tr("File"));
        if (lichessTokenAction_) lichessTokenAction_->setText(QObject::tr("Lichess API key…"));
        exitAction_->setText(QObject::tr("Exit"));
        installDataPackageAction_->setText(QObject::tr("Install data package…"));
        browsePackageCatalogAction_->setText(QObject::tr("Custom package catalog (URL)…"));
        if (moveNoteEdit_) moveNoteEdit_->setPlaceholderText(QObject::tr("Add a personal note for the current move…"));
        updateMoveNoteEditor();
        managePackagesAction_->setText(QObject::tr("Manage installed data packages…"));
        if (viewTrustedPackageKeysAction_) viewTrustedPackageKeysAction_->setText(QObject::tr("View trusted keys…"));
        trustPackageKeyAction_->setText(QObject::tr("Trust package publisher key…"));
        revokePackageKeyAction_->setText(QObject::tr("Revoke package publisher key…"));
        newGame_->setText(QObject::tr("New game"));
        positionTestsAction_->setText(QObject::tr("Position tests…"));
        if (followLivePgnAction_) followLivePgnAction_->setText(QObject::tr("Follow live PGN broadcast…"));
        if (stopLivePgnAction_) stopLivePgnAction_->setText(QObject::tr("Stop live PGN broadcast"));
        if (multiBoardBroadcastAction_) multiBoardBroadcastAction_->setText(QObject::tr("Multi-board live broadcast…"));
        if (electronicBoardAction_) electronicBoardAction_->setText(QObject::tr("Electronic chessboard (DGT / ChessLink / Certabo / Chessnut)…"));
        newChess960Game_->setText(QObject::tr("New Chess960 game…"));
        newTab_->setText(QWidget::tr("New game tab"));
        editPosition_->setText(QWidget::tr("Edit position…"));
        shareGame_->setText(QObject::tr("Share game…"));
        sharedGamesAction_->setText(QObject::tr("Shared games…"));
        for (int index = 0; index < tabs_->count(); ++index) {
            auto* tabBoard = static_cast<Board*>(tabs_->widget(index));
            if (!tabBoard) continue;
            const auto tabId = tabBoard->property("zelyraRecoveryId").toULongLong();
            tabs_->setTabText(index, QWidget::tr("Game %1").arg(static_cast<qulonglong>(tabId)));
        }
        copyFen_->setText(QWidget::tr("Copy FEN"));
        pasteFen_->setText(QWidget::tr("Paste FEN"));
        undo_->setText(QObject::tr("Undo"));
        redo_->setText(QObject::tr("Redo"));
        claimDraw_->setText(QObject::tr("Claim draw"));
        offerDraw_->setText(QObject::tr("Offer draw"));
        resign_->setText(QObject::tr("Resign"));
        timeControlAction_->setText(QObject::tr("Time control…"));
        pauseGameAction_->setText(gamePaused_ ? QWidget::tr("Resume game") : QWidget::tr("Pause game"));
        if (compareGamesAction_) compareGamesAction_->setText(QObject::tr("Compare games & variations…"));
        if (bookmarksNotesAction_) bookmarksNotesAction_->setText(QObject::tr("Bookmarks & note templates…"));
        if (exportPdfReportAction_) exportPdfReportAction_->setText(QObject::tr("Export game report as PDF…"));
        if (exportHtmlReportAction_) exportHtmlReportAction_->setText(QObject::tr("Export game report as HTML…"));
        if (exportJsonReportAction_) exportJsonReportAction_->setText(QObject::tr("Export game report as JSON…"));
        if (exportPgnToolbarAction_) exportPgnToolbarAction_->setText(QObject::tr("Export PGN…"));
        if (sharePgnOnlineAction_) sharePgnOnlineAction_->setText(QObject::tr("Share game as link on zelyra.eu…"));
        if (boardThemeMenu_) boardThemeMenu_->setTitle(QObject::tr("Board theme"));
        if (boardThemeSlateAction_) boardThemeSlateAction_->setText(QObject::tr("Zelyra Slate (Default)"));
        if (boardThemeWoodAction_) boardThemeWoodAction_->setText(QObject::tr("Classic Wood"));
        if (boardThemeGreenAction_) boardThemeGreenAction_->setText(QObject::tr("Tournament Green"));
        if (boardThemeBlueAction_) boardThemeBlueAction_->setText(QObject::tr("Blue Gray"));
        if (engineArrowMenu_) engineArrowMenu_->setTitle(QObject::tr("Engine best-move arrow"));
        if (engineArrowOffAction_) engineArrowOffAction_->setText(QObject::tr("Off"));
        if (engineArrowBothAction_) engineArrowBothAction_->setText(QObject::tr("Both sides"));
        if (engineArrowOpponentAction_) engineArrowOpponentAction_->setText(QObject::tr("Opponent only"));
        if (onlineMenu_) onlineMenu_->setTitle(QObject::tr("Play Online"));
        if (onlinePlayAction_) onlinePlayAction_->setText(QObject::tr("FICS (freechess.org)…"));
        if (onlinePlayLichessAction_) onlinePlayLichessAction_->setText(QObject::tr("Lichess (Board API)…"));
        if (customizeRightPanelButton_) {
            customizeRightPanelButton_->setToolTip(QObject::tr("Customize right sidebar…"));
            customizeRightPanelButton_->setAccessibleName(QObject::tr("Customize right sidebar…"));
        }
        retryRecovery_->setText(QObject::tr("Retry recovery"));
        retryRecovery_->setToolTip(QObject::tr("Available when the current game has no unsaved changes."));
        viewMenu_->setTitle(QObject::tr("View"));
        if (viewDualMenu_) viewDualMenu_->setTitle(QObject::tr("Dual view"));
        if (viewBoardDisplayMenu_) viewBoardDisplayMenu_->setTitle(QObject::tr("Board & display"));
        if (viewPanelsMenu_) viewPanelsMenu_->setTitle(QObject::tr("Panels & toolbars"));
        if (viewLayoutsMenu_) viewLayoutsMenu_->setTitle(QObject::tr("Layout templates"));
        flip_->setText(QObject::tr("Flip board"));
        if (dualViewAction_) dualViewAction_->setText(QObject::tr("Dual view"));
        if (detachDualViewAction_) detachDualViewAction_->setText(QObject::tr("Dual view on 2nd monitor"));
        if (dualViewSidebarAction_) dualViewSidebarAction_->setText(QObject::tr("Right sidebar in dual view"));
        if (clockPlacementMenu_) clockPlacementMenu_->setTitle(QObject::tr("Chess clock position"));
        if (clockPlacementStatusAction_) clockPlacementStatusAction_->setText(QObject::tr("Status bar (default)"));
        if (clockPlacementRightAction_) clockPlacementRightAction_->setText(QObject::tr("Right of board (stacked)"));
        if (clockPlacementLeftAction_) clockPlacementLeftAction_->setText(QObject::tr("Left of board (stacked)"));
        if (clockPlacementTopAction_) clockPlacementTopAction_->setText(QObject::tr("Above board (side by side)"));
        if (clockPlacementBottomAction_) clockPlacementBottomAction_->setText(QObject::tr("Below board (side by side)"));
        if (clockDragGrip_) {
            clockDragGrip_->setToolTip(QObject::tr("Drag to move clocks around the board (right, left, top, bottom) or right-click for menu"));
            if (boardClockPanel_) boardClockPanel_->setToolTip(clockDragGrip_->toolTip());
        }
        if (whiteViewLabel_) whiteViewLabel_->setText(QObject::tr("White view"));
        if (dualViewLabel_) dualViewLabel_->setText(QObject::tr("Black view"));
        if (dualViewDetachBtn_) {
            dualViewDetachBtn_->setText(dualViewDetached_
                ? QObject::tr("Dock back into main window")
                : QObject::tr("Move to 2nd monitor"));
        }
        updateDualViewSidebarControls();
        darkBoard_->setText(QObject::tr("Dark board"));
        moveHistoryVisibilityAction_->setText(QObject::tr("Move history"));
        engineVisibilityAction_->setText(QObject::tr("Engine analysis"));
        engineLogVisibilityAction_->setText(QWidget::tr("Engine log"));
        toolbarVisibilityAction_->setText(QObject::tr("Game toolbar"));
        statusBarVisibilityAction_->setText(QObject::tr("Status bar"));
        helpMenu_->setTitle(QObject::tr("Help"));
        updateAction_->setText(QObject::tr("Check for updates…"));
        onlineAction_->setText(QObject::tr("ZelyraChess Online"));
        if (feedbackAction_) feedbackAction_->setText(QObject::tr("Report bug / suggest improvement…"));
        if (supportAction_) supportAction_->setText(QObject::tr("Support development"));
        aboutAction_->setText(QObject::tr("About ZelyraChess"));
        toolbar_->setWindowTitle(QObject::tr("Game"));
        refreshToolbarToolTips();
        engineMenu_->setTitle(QObject::tr("Engine"));
        if (enginePlayMenu_) enginePlayMenu_->setTitle(QObject::tr("Play and tournaments"));
        if (engineAnalysisMenu_) engineAnalysisMenu_->setTitle(QObject::tr("Analysis"));
        if (engineManageMenu_) engineManageMenu_->setTitle(QObject::tr("Engine management"));
        if (engineOpeningMenu_) engineOpeningMenu_->setTitle(QObject::tr("Opening and endgame"));

        openingBookAction_->setText(QObject::tr("Manage opening book…"));
        openingAdvisorAction_->setText(QObject::tr("Opening advisor…"));
        if (openingResearchAction_) openingResearchAction_->setText(QObject::tr("Opening tree & repertoire reports…"));
        if (repertoireDrillAction_) repertoireDrillAction_->setText(QObject::tr("Opening repertoire drill trainer…"));
        endgameAction_->setText(QObject::tr("Endgame explorer…"));
        manageTablebasesAction_->setText(QObject::tr("Manage Syzygy tablebases…"));
        playEngineAction_->setText(QObject::tr("Play against engine…"));
        if (moveEngineNowAction_) moveEngineNowAction_->setText(QObject::tr("Move now"));
        engineMatchAction_->setText(QObject::tr("Engine vs. engine…"));
        tournamentLabAction_->setText(QObject::tr("Engine laboratory…"));
        trainingStudioAction_->setText(QObject::tr("Training studio…"));
        if (learningCenterAction_) learningCenterAction_->setText(QObject::tr("Learning center…"));
        if (academyModeAction_) academyModeAction_->setText(QObject::tr("Coach, School & Club mode…"));
        if (examStudioAction_) examStudioAction_->setText(QObject::tr("Exam editor & exam mode…"));
        if (rightPanelMultiPvCombo_) {
            for (int n = 1; n <= 5; ++n) {
                rightPanelMultiPvCombo_->setItemText(n - 1, n == 1 ? QObject::tr("1 line") : QObject::tr("%1 lines").arg(n));
            }
            rightPanelMultiPvCombo_->setToolTip(QObject::tr("Number of parallel engine analysis lines shown in this panel (1–5)"));
        }
        if (exportDefaultLayoutAction_) exportDefaultLayoutAction_->setText(QObject::tr("Save / export current layout as default…"));
        if (importDefaultLayoutAction_) importDefaultLayoutAction_->setText(QObject::tr("Import layout template…"));
        stopEngineMatchAction_->setText(QObject::tr("Stop engine match"));
        databaseMenu_->setTitle(QObject::tr("Database"));
        updateDatabaseMenu();
        engineDock_->setWindowTitle(QObject::tr("Engine analysis"));
        if (engineControlGroup_) engineControlGroup_->setTitle(QWidget::tr("Position analysis controls"));
        if (engineSelectionGroup_) engineSelectionGroup_->setTitle(QWidget::tr("Analysis engines"));
        if (gameAnalysisGroup_) gameAnalysisGroup_->setTitle(QWidget::tr("Game analysis controls"));
        if (analysisWorkspace_) {
            analysisWorkspace_->setTabText(0, QWidget::tr("Position"));
            analysisWorkspace_->setTabText(1, QWidget::tr("Game"));
            analysisWorkspace_->setTabText(2, QWidget::tr("Engines"));
            analysisWorkspace_->setTabText(3, QObject::tr("Opening"));
            analysisWorkspace_->setTabText(4, QObject::tr("Endgame"));
            analysisWorkspace_->setTabText(5, QObject::tr("Training"));
            if (analysisWorkspace_->count() > 6) {
                analysisWorkspace_->setTabText(6, QObject::tr("Log"));
                analysisWorkspace_->setTabToolTip(6, QObject::tr("Engine log (UCI)"));
            }
        }
        if (clearEngineLogBtn_) clearEngineLogBtn_->setText(QObject::tr("Clear"));
        if (detachEngineLogBtn_) {
            detachEngineLogBtn_->setText(engineLogDetached_
                ? QObject::tr("Dock in sidebar")
                : QObject::tr("Detach window"));
        }
        if (engineLogDetachedHint_) {
            engineLogDetachedHint_->setText(QObject::tr("Engine log is currently detached in a separate window."));
        }
        if (workspaceController_) workspaceController_->retranslate();
        if (analysisEnginesHint_)
            analysisEnginesHint_->setText(QWidget::tr("The selected engine appears here while analyzing. Add engines to compare evaluations and principal variations."));
        chooseEngine_->setText(QObject::tr("Choose engine…"));
        chooseEngine_->setToolTip(chooseEngine_->text()); chooseEngine_->setAccessibleName(chooseEngine_->text());
        playEngineAction_->setText(QObject::tr("Play against engine…"));
        analyzeEngine_->setText(QObject::tr("Analyze position"));
        analyzeEngine_->setToolTip(analyzeEngine_->text()); analyzeEngine_->setAccessibleName(analyzeEngine_->text());
        stopEngine_->setText(QObject::tr("Stop"));
        stopEngine_->setToolTip(stopEngine_->text()); stopEngine_->setAccessibleName(stopEngine_->text());
        continuousAnalysis_->setText(QObject::tr("Continuous"));
        chooseEngineAction_->setText(QObject::tr("Choose engine…"));
        manageEnginesAction_->setText(QObject::tr("Manage engines…"));
        analyzeEngineAction_->setText(QObject::tr("Analyze position"));
        stopEngineAction_->setText(QObject::tr("Stop"));
        analyzeWithEnginesAction_->setText(QObject::tr("Analyze with engines"));
        analyzeFullGameAction_->setText(QObject::tr("Analyze full game"));
        if (configureAnalysisJobAction_) configureAnalysisJobAction_->setText(QObject::tr("Configure analysis job…"));
        if (switchAnalysisEngineAction_) switchAnalysisEngineAction_->setText(QObject::tr("Switch analysis engine…"));
        pauseAnalysisAction_->setText(QObject::tr("Pause analysis"));
        resumeFullGameAnalysisAction_->setText(QObject::tr("Resume full-game analysis"));
        engineOptionsAction_->setText(QObject::tr("Engine options…"));
        strengthAction_->setText(QObject::tr("Playing strength…"));
        ponderAction_->setText(QObject::tr("Pondering"));
        engineLimitsAction_->setText(QObject::tr("Resource limits…"));
        analysisTree_->setHeaderLabels({QObject::tr("Analysis engine and lines"), QObject::tr("Evaluation")});
        addAnalysisEngine_->setText(QObject::tr("Add analysis engine…"));
        addAnalysisEngine_->setToolTip(addAnalysisEngine_->text()); addAnalysisEngine_->setAccessibleName(addAnalysisEngine_->text());
        removeAnalysisEngine_->setText(QObject::tr("Remove engine"));
        removeAnalysisEngine_->setToolTip(removeAnalysisEngine_->text()); removeAnalysisEngine_->setAccessibleName(removeAnalysisEngine_->text());
        analyzeWithEngines_->setText(QObject::tr("Analyze with engines"));
        analyzeWithEngines_->setToolTip(analyzeWithEngines_->text()); analyzeWithEngines_->setAccessibleName(analyzeWithEngines_->text());
        analyzeFullGame_->setText(QObject::tr("Analyze full game"));
        analyzeFullGame_->setToolTip(analyzeFullGame_->text()); analyzeFullGame_->setAccessibleName(analyzeFullGame_->text());
        stopAnalyses_->setText(QObject::tr("Pause analysis"));
        stopAnalyses_->setToolTip(stopAnalyses_->text()); stopAnalyses_->setAccessibleName(stopAnalyses_->text());
        resumeFullGame_->setText(QObject::tr("Resume full-game analysis"));
        resumeFullGame_->setToolTip(resumeFullGame_->text()); resumeFullGame_->setAccessibleName(resumeFullGame_->text());
        resumeFullGame_->setText(QObject::tr("Resume full-game analysis"));
        cancelAnalysisQueueAction_->setText(QObject::tr("Cancel full-game analysis"));
        analyzeDatabaseAction_->setText(QObject::tr("Analyze database…"));
        pauseDatabaseAnalysisAction_->setText(QObject::tr("Pause database analysis"));
        resumeDatabaseAnalysisAction_->setText(QObject::tr("Resume database analysis"));
        cancelDatabaseAnalysisAction_->setText(QObject::tr("Cancel database analysis"));
        analysisMultiPv_->setPrefix(QObject::tr("Lines "));
        updateEngineStatus(engine_.state());
        recoveryStatus_->retranslate();
        for (int i = 0; i < tabs_->count(); ++i)
            tabs_->setTabText(i, QWidget::tr("Game %1").arg(
                static_cast<Board*>(tabs_->widget(i))->property("zelyraRecoveryId").toULongLong()));
        updateMoves();
        updateModeLabel();
        updateOpeningLabel();
        whiteClockLabel_->setAccessibleName(QWidget::tr("White clock"));
        blackClockLabel_->setAccessibleName(QWidget::tr("Black clock"));
        updateClockDisplay();
        board_->refresh();
    }

    bool addAnalysisEngineProfile(const zelyrachess::engine::AnalysisEngineProfile& profile) {
        const auto before = analysisManager_.engineCount();
        addAnalysisEngine(profile);
        return analysisManager_.engineCount() > before;
    }
    void startMultiEngineAnalysisNow() { analyzeWithEngines(); }

protected:
    void closeEvent(QCloseEvent* event) override {
        if (updateProcess_ && updateProcess_->state() != QProcess::NotRunning) {
            event->ignore();
            QMessageBox::information(this, QObject::tr("Update in progress"),
                QObject::tr("Wait for the build and installation to finish before closing ZelyraChess."));
            return;
        }
        if ((packageCatalogWatcher_ && packageCatalogWatcher_->isRunning()) ||
            (packageDownloadWatcher_ && packageDownloadWatcher_->isRunning()) ||
            (optionalTablebaseWatcher_ && optionalTablebaseWatcher_->isRunning()) ||
            (optionalTablebaseRemovalWatcher_ && optionalTablebaseRemovalWatcher_->isRunning())) {
            closeAfterPackageNetwork_ = true;
            if (packageNetworkCancellation_) packageNetworkCancellation_->store(true, std::memory_order_relaxed);
            event->ignore();
            return;
        }
        if (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) {
            closeAfterPackageInstall_ = true;
            if (packageInstallCancellation_) packageInstallCancellation_->store(true, std::memory_order_relaxed);
            event->ignore();
            return;
        }
        if (closeApproved_) {
            if (databaseBatchAnalyzer_ && databaseBatchAnalyzer_->busy()) {
                event->ignore();
                closeAfterDatabaseAnalysis_ = true;
                (void)databaseBatchAnalyzer_->cancel();
                return;
            }
            if (!analysisManager_.allStopped()) {
                event->ignore();
                if (!analysisShutdownRequested_) {
                    analysisShutdownRequested_ = true;
                    analysisManager_.shutdown();
                }
                return;
            }
            if (!engineShutdownComplete_ && engine_.state()!=zelyrachess::engine::UciProcess::State::Stopped) {
                event->ignore();
                if (!engineShutdownRequested_) { engineShutdownRequested_=true; engine_.shutdown(); }
                return;
            }
            if (engineMatch_.whiteState()!=zelyrachess::engine::UciProcess::State::Stopped ||
                engineMatch_.blackState()!=zelyrachess::engine::UciProcess::State::Stopped) {
                event->ignore();
                engineMatch_.shutdown();
                return;
            }
            if (dualViewActive_) setDualViewEnabled(false);
            if (settings_) {
                settings_->setValue("window/geometry_v1",saveGeometry());
                settings_->setValue("window/docks_v2",saveState(2));
                settings_->setValue("window/statusBarVisible_v1", statusBarVisibilityAction_->isChecked());
            }
            event->accept(); return;
        }
        if (recoveryLoading_) { closeWhenLoaded_ = true; event->ignore(); return; }
        if (closing_ || !confirmAllTabs()) { event->ignore(); return; }
        if (!sessionStore_.enabled() || !recoveryChecked_ || recoveryBlocked_) { closeApproved_ = true; closeEvent(event); return; }
        closing_ = true;
        setGameInputEnabled(false);
        event->ignore();
        for (int i = 0; i < tabs_->count(); ++i) {
            auto* candidate = static_cast<Board*>(tabs_->widget(i));
            if (candidate != board_) queueRecoveryWrite(std::nullopt, false, candidate);
        }
        queueRecoveryWrite(std::nullopt, true, board_);
    }

private:
    enum class Mode { Local, Engine, EngineMatch };
    enum class SetupMode { Local, HumanVsEngine, EngineMatch };
    struct PendingGameSetup final {
        zelyrachess::engine::EngineProfile profile;
        zelyrachess::game::Game game;
        char humanSide = 'w';
        int difficulty = 4;
        std::string whitePlayer;
        std::string blackPlayer;
    };
    struct PgnGameBuildResult final {
        std::optional<zelyrachess::game::Game> game;
        QString error;
    };
    struct OwnGameSaveResult final {
        QString databasePath;
        QString error;
        std::size_t imported = 0;
        std::size_t duplicates = 0;
    };
    struct OwnGameListResult final {
        zelyrachess::database::GameSearchReport report;
        QString error;
    };
    struct FullGamePosition {
        std::size_t nodeId = 0;
        std::size_t parentId = 0;
        std::size_t ply = 0;
        QString san;
        QString fen;
        QString moveUci;
        char mover = '?';
    };
    struct FullGameSample {
        zelyrachess::analysis::Evaluation score;
        std::optional<zelyrachess::analysis::WdlScore> wdl;
    };
    bool requestDualViewMove(char side, zelyrachess::chess::Move move) {
        if (!dualViewActive_ || mode_ != Mode::Local || !board_ || gamePaused_ ||
            board_->game().position().sideToMove() != side ||
            board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing)
            return false;
        return board_->playMove(move);
    }
    void applyGameBoardAppearance() {
        for (int index = 0; index < tabs_->count(); ++index) {
            auto* tab = static_cast<Board*>(tabs_->widget(index));
            tab->setBoardAppearance(dualViewActive_ && tab == board_ ? dualBoardAppearance_ : gameBoardAppearance_);
        }
        dualViewBoard_->setBoardAppearance(dualBoardAppearance_);
    }
    void syncDualViewFromActiveBoard() {
        if (!dualViewActive_ || !board_ || !dualViewBoard_) return;
        dualViewBoard_->loadGame(board_->game());
        board_->setFlipped(false);
        dualViewBoard_->setFlipped(true);
        const char side = board_->game().position().sideToMove();
        const bool ongoing = !gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing;
        board_->setHumanInputAllowed(ongoing && clockResult_.isEmpty() && side == 'w');
        dualViewBoard_->setHumanInputAllowed(ongoing && clockResult_.isEmpty() && side == 'b');
        whiteViewStatus_->setText(side == 'w' ? tr("Your move") : tr("Waiting for White"));
        dualViewStatus_->setText(side == 'b' ? tr("Your move") : tr("Waiting for Black"));
        whiteViewLabel_->setProperty("activeTurn", side == 'w');
        dualViewLabel_->setProperty("activeTurn", side == 'b');
        whiteViewLabel_->style()->unpolish(whiteViewLabel_);
        whiteViewLabel_->style()->polish(whiteViewLabel_);
        dualViewLabel_->style()->unpolish(dualViewLabel_);
        dualViewLabel_->style()->polish(dualViewLabel_);
        updateCapturedMaterialBars();
        dualViewContainer_->updateGeometry();
    }
    void updateDualViewSidebarControls() {
        if (dualViewSidebarBtn_) {
            dualViewSidebarBtn_->setText(dualViewShowRightSidebar_
                ? QObject::tr("Hide right sidebar")
                : QObject::tr("Show right sidebar"));
            dualViewSidebarBtn_->setToolTip(QObject::tr("Show or hide the right sidebar in dual view"));
        }
        if (dualViewSidebarAction_) {
            const QSignalBlocker blocker(dualViewSidebarAction_);
            dualViewSidebarAction_->setChecked(dualViewShowRightSidebar_);
        }
    }
    void clearDualViewBoardSizeConstraint() {
        if (tabs_) {
            for (int i = 0; i < tabs_->count(); ++i) {
                if (auto* tabBoard = static_cast<Board*>(tabs_->widget(i))) tabBoard->setMaxBoardSide(0);
            }
        }
        if (board_) board_->setMaxBoardSide(0);
        if (dualViewBoard_) dualViewBoard_->setMaxBoardSide(0);
    }
    void syncDualViewBoardGeometry(bool equalizeSplitter = false) {
        if (!dualViewActive_ || dualViewDetached_ || !centralSplitter_ || !board_ || !dualViewBoard_) {
            clearDualViewBoardSizeConstraint();
            return;
        }
        if (dualViewSyncingGeometry_) return;
        dualViewSyncingGeometry_ = true;
        if (equalizeSplitter) {
            const int total = std::max(0, centralSplitter_->width() - centralSplitter_->handleWidth());
            if (total > 0) {
                const int half = total / 2;
                const auto cur = centralSplitter_->sizes();
                if (cur.size() != 2 || std::abs(cur[0] - half) > 1 || std::abs(cur[1] - (total - half)) > 1) {
                    centralSplitter_->setSizes({half, total - half});
                }
            }
        }
        if (centralSplitter_->layout()) centralSplitter_->layout()->activate();
        if (whiteViewContainer_ && whiteViewContainer_->layout()) whiteViewContainer_->layout()->activate();
        if (dualViewContainer_ && dualViewContainer_->layout()) dualViewContainer_->layout()->activate();
        const int w1 = board_->width();
        const int h1 = board_->height();
        const int w2 = dualViewBoard_->width();
        const int h2 = dualViewBoard_->height();
        if (w1 > 20 && h1 > 20 && w2 > 20 && h2 > 20) {
            const int commonLimit = std::max(8, std::min({w1, h1, w2, h2}) - 20);
            board_->setMaxBoardSide(commonLimit);
            dualViewBoard_->setMaxBoardSide(commonLimit);
        }
        dualViewSyncingGeometry_ = false;
    }
    void scheduleDualViewGeometrySync(bool equalizeSplitter = false) {
        syncDualViewBoardGeometry(equalizeSplitter);
        QTimer::singleShot(0, this, [this, equalizeSplitter] {
            syncDualViewBoardGeometry(equalizeSplitter);
        });
    }
    void applyDualViewSideDocks(bool showSidebar) {
        if (!dualViewActive_) return;
        if (!showSidebar) {
            if (!dualViewSideDocksHidden_) {
                savedSideDockVisibility_.clear();
                for (auto* dock : findChildren<QDockWidget*>()) {
                    const auto area = dockWidgetArea(dock);
                    if (area != Qt::LeftDockWidgetArea && area != Qt::RightDockWidgetArea) continue;
                    savedSideDockVisibility_.emplace_back(dock, dock->isVisible());
                }
            }
            for (const auto& [dock, wasVisible] : savedSideDockVisibility_) {
                Q_UNUSED(wasVisible);
                if (!dock) continue;
                dock->toggleViewAction()->setEnabled(false);
                dock->hide();
            }
            dualViewSideDocksHidden_ = true;
        } else {
            bool anyRestoredVisible = false;
            for (const auto& [dock, wasVisible] : savedSideDockVisibility_) {
                if (!dock) continue;
                dock->toggleViewAction()->setEnabled(true);
                dock->setVisible(wasVisible);
                if (wasVisible) anyRestoredVisible = true;
            }
            if (!anyRestoredVisible) {
                if (engineDock_) {
                    engineDock_->toggleViewAction()->setEnabled(true);
                    engineDock_->show();
                }
                if (dock_) {
                    dock_->toggleViewAction()->setEnabled(true);
                    dock_->show();
                }
            }
            dualViewSideDocksHidden_ = false;
        }
        if (moveHistoryVisibilityAction_) moveHistoryVisibilityAction_->setEnabled(!dualViewActive_ || showSidebar);
        if (engineVisibilityAction_) engineVisibilityAction_->setEnabled(!dualViewActive_ || showSidebar);
    }
    void setDualViewShowRightSidebar(bool showSidebar) {
        const bool changed = (dualViewShowRightSidebar_ != showSidebar);
        dualViewShowRightSidebar_ = showSidebar;
        if (settings_) settings_->setValue(QStringLiteral("ui/dualViewShowRightSidebar_v1"), dualViewShowRightSidebar_);
        updateDualViewSidebarControls();
        if (dualViewActive_ && (changed || dualViewSideDocksHidden_ == showSidebar)) {
            applyDualViewSideDocks(dualViewShowRightSidebar_);
            scheduleDualViewGeometrySync(true);
        }
    }
    void setDualViewEnabled(bool enabled) {
        if (enabled && mode_ != Mode::Local) return;
        if (dualViewActive_ == enabled) {
            if (enabled) {
                syncDualViewFromActiveBoard();
                scheduleDualViewGeometrySync(true);
            }
            return;
        }
        if (enabled) {
            previousBoardFlipped_ = board_ && board_->isFlipped();
            previousCentralSizes_ = centralSplitter_->sizes();
            savedSideDockVisibility_.clear();
            for (auto* dock : findChildren<QDockWidget*>()) {
                const auto area = dockWidgetArea(dock);
                if (area != Qt::LeftDockWidgetArea && area != Qt::RightDockWidgetArea) continue;
                savedSideDockVisibility_.emplace_back(dock, dock->isVisible());
            }
            dualViewActive_ = true;
            dualViewSideDocksHidden_ = false;
            if (!dualViewShowRightSidebar_) {
                applyDualViewSideDocks(false);
            }
            if (tabs_) {
                tabs_->tabBar()->setVisible(false);
                tabs_->setDocumentMode(true);
                tabs_->setStyleSheet(QStringLiteral("QTabWidget#gameTabs::pane { border: 0; top: 0px; background: transparent; }"));
            }
            if (board_) board_->setMinimumSize(140, 140);
            if (dualViewBoard_) dualViewBoard_->setMinimumSize(140, 140);
            if (whiteViewHeader_) whiteViewHeader_->show();
            whiteViewStatus_->show();
            dualViewContainer_->show();
            updateDualViewSidebarControls();
            if (dualViewAction_) {
                const QSignalBlocker blocker(dualViewAction_);
                dualViewAction_->setChecked(true);
            }
            syncDualViewFromActiveBoard();
            scheduleDualViewGeometrySync(true);
        } else {
            if (dualViewDetached_) setDualViewDetached(false);
            dualViewActive_ = false;
            dualViewContainer_->hide();
            if (whiteViewHeader_) whiteViewHeader_->hide();
            whiteViewStatus_->hide();
            clearDualViewBoardSizeConstraint();
            if (tabs_) {
                tabs_->tabBar()->setVisible(true);
                tabs_->setDocumentMode(false);
                tabs_->setStyleSheet(QString());
                for (int i = 0; i < tabs_->count(); ++i) {
                    if (auto* tabBoard = static_cast<Board*>(tabs_->widget(i))) tabBoard->setMinimumSize(240, 240);
                }
            }
            if (board_) {
                board_->setMinimumSize(240, 240);
                board_->setFlipped(previousBoardFlipped_);
                board_->setHumanInputAllowed(true);
            }
            updateCapturedMaterialBars();
            for (const auto& [dock, wasVisible] : savedSideDockVisibility_) {
                if (!dock) continue;
                dock->toggleViewAction()->setEnabled(true);
                if (dualViewSideDocksHidden_) dock->setVisible(wasVisible);
            }
            savedSideDockVisibility_.clear();
            dualViewSideDocksHidden_ = false;
            if (!previousCentralSizes_.isEmpty()) centralSplitter_->setSizes(previousCentralSizes_);
            if (dualViewAction_) {
                const QSignalBlocker blocker(dualViewAction_);
                dualViewAction_->setChecked(false);
            }
        }
        applyGameBoardAppearance();
        if (flip_) flip_->setEnabled(!dualViewActive_);
        if (moveHistoryVisibilityAction_) moveHistoryVisibilityAction_->setEnabled(!dualViewActive_ || dualViewShowRightSidebar_);
        if (engineVisibilityAction_) engineVisibilityAction_->setEnabled(!dualViewActive_ || dualViewShowRightSidebar_);
    }

    void setDualViewDetached(bool detached) {
        if (!dualViewContainer_) return;
        if (detached && !dualViewActive_) {
            if (mode_ != Mode::Local) {
                if (detachDualViewAction_) {
                    const QSignalBlocker blocker(detachDualViewAction_);
                    detachDualViewAction_->setChecked(false);
                }
                return;
            }
            setDualViewEnabled(true);
        }
        if (dualViewDetached_ == detached) return;
        dualViewDetached_ = detached;
        if (detached) {
            clearDualViewBoardSizeConstraint();
            dualViewContainer_->setParent(nullptr, Qt::Window);
            dualViewContainer_->setWindowTitle(QObject::tr("ZelyraChess — Black view (2nd monitor)"));
            QObject::connect(this, &QObject::destroyed, dualViewContainer_, &QWidget::close, Qt::UniqueConnection);
            const auto screens = QGuiApplication::screens();
            QScreen* targetScreen = nullptr;
            for (auto* scr : screens) {
                if (scr && scr != this->screen()) {
                    targetScreen = scr;
                    break;
                }
            }
            if (targetScreen) {
                const QRect geo = targetScreen->availableGeometry();
                dualViewContainer_->setGeometry(geo);
                dualViewContainer_->showMaximized();
            } else {
                dualViewContainer_->resize(760, 760);
                dualViewContainer_->show();
            }
            dualViewContainer_->raise();
        } else {
            dualViewContainer_->setParent(centralSplitter_);
            centralSplitter_->addWidget(dualViewContainer_);
            centralSplitter_->setStretchFactor(0, 1);
            centralSplitter_->setStretchFactor(1, 1);
            if (dualViewActive_) {
                dualViewContainer_->show();
                scheduleDualViewGeometrySync(true);
            } else {
                dualViewContainer_->hide();
            }
        }
        if (dualViewDetachBtn_) {
            dualViewDetachBtn_->setText(dualViewDetached_
                ? QObject::tr("Dock back into main window")
                : QObject::tr("Move to 2nd monitor"));
        }
        if (detachDualViewAction_) {
            const QSignalBlocker blocker(detachDualViewAction_);
            detachDualViewAction_->setChecked(dualViewDetached_);
        }
    }
    void checkForUpdates() {
        if (!updateNetwork_ || !updateAction_ || updateProcess_ || !updateAction_->isEnabled()) return;
        updateAction_->setEnabled(false);
        statusBar()->showMessage(QObject::tr("Checking GitHub for updates…"));
        fetchUpdateReleases(1, {});
    }
    void fetchUpdateReleases(int page, QJsonArray releases) {
        constexpr int perPage = 50;
        constexpr qsizetype maxResponse = 4 * 1024 * 1024;
        QNetworkRequest request(QUrl(QStringLiteral("https://api.github.com/repos/sf1976/ZelyraChess/releases?per_page=%1&page=%2")
                                        .arg(perPage).arg(page)));
        request.setHeader(QNetworkRequest::UserAgentHeader,
                          QStringLiteral("ZelyraChess/") + QCoreApplication::applicationVersion());
        request.setRawHeader("Accept", "application/vnd.github+json");
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setTransferTimeout(30000);
        auto* reply = updateNetwork_->get(request);
        auto response = std::make_shared<QByteArray>();
        QObject::connect(reply, &QNetworkReply::readyRead, this, [reply, response] {
            const auto part = reply->readAll();
            if (part.size() > maxResponse - response->size()) reply->abort();
            else response->append(part);
        });
        QObject::connect(reply, &QNetworkReply::finished, this, [this, reply, response, page, releases = std::move(releases)]() mutable {
            reply->deleteLater();
            if (closing_) return;
            const auto document = QJsonDocument::fromJson(*response);
            const bool success = reply->error() == QNetworkReply::NoError &&
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200;
            if (success && document.isArray()) {
                const auto entries = document.array();
                for (const auto& release : entries) releases.append(release);
                if (entries.size() == perPage && page < 20) {
                    fetchUpdateReleases(page + 1, std::move(releases));
                    return;
                }
                if (entries.size() < perPage) {
                    updateAction_->setEnabled(true);
                    statusBar()->clearMessage();
                    showUpdateReleases(releases);
                    return;
                }
            }
            updateAction_->setEnabled(true);
            statusBar()->clearMessage();
            QMessageBox::warning(this, QObject::tr("Update check failed"), success
                ? QObject::tr("GitHub returned invalid release data.")
                : QObject::tr("GitHub could not be reached or returned invalid release data: %1").arg(reply->errorString()));
        });
    }
    void showUpdateReleases(const QJsonArray& releases) {
        const auto current = zelyrachess::ui::parseUpdateVersion(QCoreApplication::applicationVersion());
        if (current.isNull()) {
            QMessageBox::warning(this, QObject::tr("Update check failed"), QObject::tr("The installed version could not be determined."));
            return;
        }
        const auto updates = zelyrachess::ui::availableUpdateReleases(releases, current);
        if (updates.empty()) {
            QMessageBox::information(this, QObject::tr("No update available"),
                QObject::tr("ZelyraChess is already up to date (version %1).").arg(QCoreApplication::applicationVersion()));
            return;
        }
        const auto tag = updates.front().tag;
        auto text = QObject::tr("Version %1 is available on GitHub.").arg(tag);
        for (const auto& update : updates) {
            text += QStringLiteral("\n\n%1\n%2").arg(update.tag, update.notes.trimmed().isEmpty()
                ? QObject::tr("Release notes are not available.") : update.notes.trimmed());
        }
        const auto installKind = zelyrachess::ui::detectInstallationKind(
            QCoreApplication::applicationFilePath(),
            qEnvironmentVariable("APPIMAGE"),
            qEnvironmentVariable("APPDIR"));
        if (installKind == zelyrachess::ui::InstallationKind::DebianPackage) {
            text += QStringLiteral("\n\n") + QObject::tr(
                "This installation is managed by the Debian package manager (APT).\n"
                "Update ZelyraChess without compiling via:\n"
                "  sudo apt update && sudo apt upgrade\n\n"
                "Setup instructions for the signed Zelyra APT repository:\n"
                "  https://zelyra.eu/software/zelyrachess#installation");
            zelyrachess::ui::UpdatePromptDialog prompt(
                QObject::tr("A new version is available"), text, this, QObject::tr("Open installation page"));
            if (prompt.exec() == QDialog::Accepted) {
                (void)QDesktopServices::openUrl(QUrl(QStringLiteral("https://zelyra.eu/software/zelyrachess#installation")));
            }
            return;
        }
        if (installKind == zelyrachess::ui::InstallationKind::AppImage) {
            const auto releaseUrl = QStringLiteral("https://github.com/sf1976/ZelyraChess/releases/tag/") + tag;
            text += QStringLiteral("\n\n") + QObject::tr(
                "ZelyraChess is running as an AppImage. Download the new AppImage for %1 from GitHub Releases and replace your current file:\n"
                "  %2").arg(tag, releaseUrl);
            zelyrachess::ui::UpdatePromptDialog prompt(
                QObject::tr("A new version is available"), text, this, QObject::tr("Open GitHub release"));
            if (prompt.exec() == QDialog::Accepted) {
                (void)QDesktopServices::openUrl(QUrl(releaseUrl));
            }
            return;
        }
        text += QStringLiteral("\n\n") + QObject::tr("It will be built and installed under %1.")
            .arg(QDir::homePath() + QStringLiteral("/.local"));
        zelyrachess::ui::UpdatePromptDialog prompt(QObject::tr("A new version is available"), text, this);
        if (prompt.exec() == QDialog::Accepted) startGithubUpdate(tag);
    }
    void closeUpdateProgressDialog() {
        if (!updateProgressDialog_) return;
        auto* dialog = updateProgressDialog_;
        updateProgressDialog_ = nullptr;
        updateLog_ = nullptr;
        if (auto* progress = dynamic_cast<zelyrachess::ui::UpdateProgressDialog*>(dialog)) {
            progress->finish();
        }
        dialog->hide();
        dialog->close();
        dialog->deleteLater();
    }
    void showUpdateInstalled() {
        closeUpdateProgressDialog();
        QMessageBox prompt(QMessageBox::Information, QObject::tr("Update installed"),
            QObject::tr("ZelyraChess was updated. Click OK to close and restart ZelyraChess with the new version."),
            QMessageBox::NoButton, this);
        prompt.setAttribute(Qt::WA_QuitOnClose, false);
        auto* restart = prompt.addButton(QMessageBox::Ok);
        auto* later = prompt.addButton(QObject::tr("Later"), QMessageBox::RejectRole);
        prompt.setDefaultButton(restart);
        prompt.setEscapeButton(later);
        prompt.exec();
        closeUpdateProgressDialog();
        if (prompt.clickedButton() == restart) {
            const auto updatedBinary = QDir::homePath() + QStringLiteral("/.local/bin/zelyrachess");
            const auto executable = QFileInfo::exists(updatedBinary) ? updatedBinary : QCoreApplication::applicationFilePath();
            (void)QProcess::startDetached(executable, {});
            close();
        }
    }
    void startGithubUpdate(const QString& tag) {
        QString script = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
            QStringLiteral("zelyrachess/scripts/update-from-github.sh"), QStandardPaths::LocateFile);
#ifdef ZELYRACHESS_UPDATE_SCRIPT_SOURCE
        if (script.isEmpty() && QFileInfo::exists(QStringLiteral(ZELYRACHESS_UPDATE_SCRIPT_SOURCE)))
            script = QStringLiteral(ZELYRACHESS_UPDATE_SCRIPT_SOURCE);
#endif
        if (script.isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Updater unavailable"),
                QObject::tr("The local update script could not be found. Reinstall this application from a complete package."));
            return;
        }
        auto* dialog = new zelyrachess::ui::UpdateProgressDialog(this);
        zelyrachess::ui::enableDialogMaximizing(*dialog);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(QObject::tr("Updating ZelyraChess"));
        dialog->setWindowModality(Qt::WindowModal);
        dialog->setWindowFlag(Qt::WindowCloseButtonHint, false);
        dialog->resize(720, 440);
        auto* layout = new QVBoxLayout(dialog);
        auto* log = new QPlainTextEdit(dialog);
        log->setReadOnly(true);
        log->setMaximumBlockCount(2000);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, dialog);
        buttons->button(QDialogButtonBox::Close)->setEnabled(false);
        layout->addWidget(log, 1);
        layout->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::accept);
        updateProgressDialog_ = dialog;
        updateLog_ = log;
        QObject::connect(dialog, &QDialog::finished, this, [this] {
            updateProgressDialog_ = nullptr;
            updateLog_ = nullptr;
        });
        updateProcess_ = new QProcess(this);
        updateProcess_->setProcessChannelMode(QProcess::MergedChannels);
        QObject::connect(updateProcess_, &QProcess::readyRead, this, [this] {
            if (!updateLog_ || !updateProcess_) return;
            const auto output = QString::fromLocal8Bit(updateProcess_->readAll());
            if (!output.isEmpty()) {
                updateLog_->moveCursor(QTextCursor::End);
                updateLog_->insertPlainText(output);
                updateLog_->moveCursor(QTextCursor::End);
            }
        });
        QObject::connect(updateProcess_, &QProcess::finished, this,
            [this, dialog, buttons, process = updateProcess_](int exitCode, QProcess::ExitStatus exitStatus) {
                if (updateProcess_ != process) return;
                const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;
                process->deleteLater();
                updateProcess_ = nullptr;
                updateAction_->setEnabled(true);
                dialog->finish();
                if (success) {
                    closeUpdateProgressDialog();
                    QTimer::singleShot(0, this, [this] { showUpdateInstalled(); });
                    return;
                }
                buttons->button(QDialogButtonBox::Close)->setEnabled(true);
                logUpdateFailure();
            });
        QObject::connect(updateProcess_, &QProcess::errorOccurred, this,
            [this, dialog, buttons, process = updateProcess_](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart || updateProcess_ != process) return;
                dialog->finish();
                if (updateLog_) updateLog_->appendPlainText(process->errorString());
                logUpdateFailure();
                buttons->button(QDialogButtonBox::Close)->setEnabled(true);
                updateAction_->setEnabled(true);
                process->deleteLater();
                updateProcess_ = nullptr;
            });
        updateAction_->setEnabled(false);
        log->setPlainText(QObject::tr("Source will be fetched from the official GitHub release tag %1. The application cannot be closed during replacement.").arg(tag) + QLatin1Char('\n'));
        updateProgressDialog_->show();
        updateProcess_->start(QStringLiteral("/bin/bash"),
            {script, tag, QDir::homePath() + QStringLiteral("/.local")});
    }
    void logUpdateFailure() {
        if (updateLog_) updateLog_->appendPlainText(
            QObject::tr("Update failed. The previous installation was restored when possible."));
    }
    void closeGameTab(int index) {
        if (index < 0 || closing_ || recoveryLoading_) return;
        QPointer<Board> candidate(static_cast<Board*>(tabs_->widget(index)));
        if (!candidate || candidate->property("zelyraRecoveryLoading").toBool()) return;
        const auto engineBusy = [this, &candidate] {
            return candidate == board_ && (pendingEngineMatchStart_ || pendingNewGameSetup_ ||
                (mode_ != Mode::Local && clockResult_.isEmpty() && candidate->game().status().outcome == zelyrachess::game::Outcome::Ongoing));
        };
        if (engineBusy()) {
            statusBar()->showMessage(QObject::tr("Stop the current engine game before closing its tab."), 5000);
            return;
        }
        if (!candidate->confirmDiscard(this) || !candidate || closing_ || engineBusy()) return;
        index = tabs_->indexOf(candidate);
        if (index < 0) return;
        if (candidate == board_) {
            if (mode_ == Mode::EngineMatch) stopEngineMatch();
            else if (mode_ == Mode::Engine) {
                if (engine_.isSearching()) (void)engine_.stopSearch();
                abortEngineGame();
            }
        }
        if (tabs_->count() == 1) {
            // Keep the window's only board alive with a new standard game.
            candidate->loadGame(zelyrachess::game::Game(*zelyrachess::chess::Position::fromValidatedFen(
                zelyrachess::game::standardStartFen)));
            return;
        }
        if (!candidate->property("zelyraRecoveryBlocked").toBool() &&
            !(candidate->property("zelyraRecoveryId").toInt() == 1 && recoveryBlocked_))
            clearRecoveryFor(candidate);
        tabs_->removeTab(index);
        tabClocks_.erase(candidate.data());
        candidate->deleteLater();
        updateActions();
    }
    void addGameTab() {
        if (mode_ != Mode::Local || pendingEngineMatchStart_ || pendingNewGameSetup_ ||
            recoveryLoading_ || closing_ || engine_.isSearching() || engineMatch_.ready() || tabs_->count() >= 32) return;
        auto* next = new Board(tabs_);
        next->setBoardAppearance(gameBoardAppearance_);
        int id = 2;
        for (; id <= 32; ++id) {
            if (tabRecovery_.contains(id)) continue;
            bool used = false;
            for (int i = 0; i < tabs_->count(); ++i)
                if (static_cast<Board*>(tabs_->widget(i))->property("zelyraRecoveryId").toInt() == id) { used = true; break; }
            if (!used) break;
        }
        if (id > 32) { delete next; return; }
        next->setProperty("zelyraRecoveryId", id);
        createTabRecovery(id);
        const auto index = tabs_->addTab(next, QWidget::tr("Game %1").arg(id));
        tabs_->setCurrentIndex(index);
    }
    static PgnGameBuildResult buildGameFromPgn(std::string_view pgn) {
        PgnGameBuildResult result;
        const auto parsed = zelyrachess::notation::parsePgn(pgn);
        if (!parsed || !parsed.game) {
            result.error = QWidget::tr("The selected PGN is invalid or could not be read.");
            return result;
        }
        zelyrachess::game::Game loaded(parsed.game->initialPosition);
        const auto tagValue = [&parsed](std::string_view name) {
            const auto it = std::ranges::find(parsed.game->tags, name, &zelyrachess::notation::PgnTag::name);
            return it == parsed.game->tags.end() ? std::string{} : it->value;
        };
        const auto white = tagValue("White");
        const auto black = tagValue("Black");
        if (!white.empty() || !black.empty())
            (void)loaded.setPlayerNames(white.empty() ? "?" : white, black.empty() ? "?" : black);
        std::function<bool(const zelyrachess::notation::PgnLine&)> appendLine;
        appendLine = [&loaded, &appendLine](const zelyrachess::notation::PgnLine& line) {
            for (const auto& ply : line.plies) {
                const auto parent = loaded.currentNodeId();
                if (!loaded.play(ply.move)) return false;
                const auto mainMove = loaded.currentNodeId();
                for (const auto& variation : ply.variations) {
                    if (!loaded.selectNode(parent) || !appendLine(variation) || !loaded.selectNode(mainMove)) return false;
                }
            }
            return true;
        };
        if (!appendLine(parsed.game->mainline)) {
            result.error = QWidget::tr("A move in the selected PGN could not be added to the game.");
            return result;
        }
        result.game = std::move(loaded);
        return result;
    }
    bool openGameInNewTab(zelyrachess::game::Game loaded, QString* error = nullptr) {
        if (mode_ != Mode::Local || pendingEngineMatchStart_ || pendingNewGameSetup_ ||
            engine_.isSearching() || engineMatch_.ready()) {
            if (error) *error = QWidget::tr("Stop or finish the current engine game before loading another game.");
            return false;
        }
        const int previousTabs = tabs_->count();
        addGameTab();
        if (tabs_->count() == previousTabs || !board_) {
            if (error) *error = QWidget::tr("A new game tab could not be opened. Close an unused tab and try again.");
            return false;
        }
        board_->loadGame(std::move(loaded));
        return true;
    }
    bool eventFilter(QObject* watched, QEvent* event) override {
        const bool isClockWidget = watched && (watched == boardClockPanel_ || watched == clockDragGrip_ ||
            watched == whiteClockLabel_ || watched == blackClockLabel_);
        if (isClockWidget && event) {
            if (event->type() == QEvent::MouseButtonPress) {
                auto* me = static_cast<QMouseEvent*>(event);
                if (me->button() == Qt::LeftButton) {
                    clockDragCandidate_ = true;
                    clockDragging_ = false;
                    clockDragStartGlobal_ = me->globalPosition().toPoint();
                }
            } else if (event->type() == QEvent::MouseMove && clockDragCandidate_) {
                auto* me = static_cast<QMouseEvent*>(event);
                if (me->buttons() & Qt::LeftButton) {
                    const QPoint gpos = me->globalPosition().toPoint();
                    if (!clockDragging_ && (gpos - clockDragStartGlobal_).manhattanLength() >= QApplication::startDragDistance()) {
                        clockDragging_ = true;
                        QApplication::setOverrideCursor(Qt::ClosedHandCursor);
                    }
                    if (clockDragging_) {
                        const auto target = clockPlacementForGlobalPos(gpos);
                        statusBar()->showMessage(QObject::tr("Drop to move chess clock: %1").arg(clockPlacementTitle(target)), 1500);
                        return true;
                    }
                }
            } else if (event->type() == QEvent::MouseButtonRelease && clockDragCandidate_) {
                auto* me = static_cast<QMouseEvent*>(event);
                const bool wasDragging = clockDragging_;
                clockDragCandidate_ = false;
                clockDragging_ = false;
                if (wasDragging) {
                    QApplication::restoreOverrideCursor();
                    setClockPlacement(clockPlacementForGlobalPos(me->globalPosition().toPoint()), true);
                    return true;
                }
            }
        }
        const auto* engineScroll = findChild<QScrollArea*>(QStringLiteral("engineAnalysisScrollArea"));
        const bool resizedEngineViewport = engineScroll && watched == engineScroll->viewport() && event->type() == QEvent::Resize;
        const bool resizedEngineDock = watched == engineDock_ && event->type() == QEvent::Resize;
        const bool resizedDualSplitter = dualViewActive_ && !dualViewDetached_ &&
            watched == centralSplitter_ && event->type() == QEvent::Resize;
        const bool resizedDualBoards = dualViewActive_ && !dualViewDetached_ &&
            (watched == tabs_ || watched == dualViewBoard_) && event->type() == QEvent::Resize;
        const bool result = QMainWindow::eventFilter(watched, event);
        if (resizedEngineDock || resizedEngineViewport)
            QTimer::singleShot(0, this, [this] { reflowEngineActions(); });
        if (resizedDualSplitter)
            scheduleDualViewGeometrySync(true);
        else if (resizedDualBoards)
            QTimer::singleShot(0, this, [this] { syncDualViewBoardGeometry(false); });
        return result;
    }
    void reflowEngineActions() {
        if (!engineDock_ || !engineActionsLayout_ || !analysisActionsLayout_ || !analysisEngineActionsLayout_) return;
        const auto* engineScroll = findChild<QScrollArea*>(QStringLiteral("engineAnalysisScrollArea"));
        const int availableWidth = engineScroll ? engineScroll->viewport()->width() : engineDock_->width();
        // A single horizontal row forces the controls to their text's combined
        // minimum width. When analysis output appears, the viewport can narrow
        // slightly and that row then pushes its trailing buttons out of view.
        // Stack controls in the narrow layout so the scroll area only scrolls
        // vertically and every action stays reachable.
        const bool compact = availableWidth < 240;
        if (engineActionsLayoutInitialized_ && compact == engineActionsCompact_) return;
        engineActionsLayoutInitialized_ = true;
        engineActionsCompact_ = compact;
        const auto relocate = [](QGridLayout* layout, const QList<QPair<QWidget*, QList<int>>>& positions) {
            for (const auto& entry : positions) layout->removeWidget(entry.first);
            for (const auto& entry : positions) {
                const auto& p = entry.second;
                layout->addWidget(entry.first, p[0], p[1], p[2], p[3]);
            }
        };
        if (compact) {
            relocate(engineActionsLayout_, {{analyzeEngine_,{0,0,1,1}}, {stopEngine_,{1,0,1,1}},
                {chooseEngine_,{2,0,1,1}}, {depth_,{3,0,1,1}},
                {continuousAnalysis_,{4,0,1,1}}, {autoLiveAnalysis_,{5,0,1,1}}});
            relocate(analysisEngineActionsLayout_, {{addAnalysisEngine_,{0,0,1,1}}, {removeAnalysisEngine_,{1,0,1,1}},
                {analysisMultiPv_,{2,0,1,1}}, {analyzeWithEngines_,{3,0,1,1}}});
            relocate(analysisActionsLayout_, {{analyzeFullGame_,{0,0,1,1}},
                {stopAnalyses_,{1,0,1,1}}, {resumeFullGame_,{2,0,1,1}}});
        } else {
            relocate(engineActionsLayout_, {{analyzeEngine_,{0,0,1,1}}, {stopEngine_,{0,1,1,1}},
                {chooseEngine_,{1,0,1,1}}, {depth_,{1,1,1,1}},
                {continuousAnalysis_,{2,0,1,1}}, {autoLiveAnalysis_,{2,1,1,1}}});
            relocate(analysisEngineActionsLayout_, {{addAnalysisEngine_,{0,0,1,1}}, {removeAnalysisEngine_,{0,1,1,1}},
                {analysisMultiPv_,{1,0,1,1}}, {analyzeWithEngines_,{1,1,1,1}}});
            relocate(analysisActionsLayout_, {{analyzeFullGame_,{0,0,1,2}},
                {stopAnalyses_,{1,0,1,1}}, {resumeFullGame_,{1,1,1,1}}});
        }
        for (int col = 0; col < 8; ++col) {
            engineActionsLayout_->setColumnStretch(col, 0);
            analysisEngineActionsLayout_->setColumnStretch(col, 0);
            analysisActionsLayout_->setColumnStretch(col, 0);
        }
        const int activeCols = compact ? 1 : 2;
        for (int col = 0; col < activeCols; ++col) {
            engineActionsLayout_->setColumnStretch(col, 1);
            analysisEngineActionsLayout_->setColumnStretch(col, 1);
            analysisActionsLayout_->setColumnStretch(col, 1);
        }
    }
    void editPosition() {
        const auto appearance = zelyrachess::ui::readBoardAppearance(settings_, zelyrachess::ui::BoardProfile::Editor);
        PositionEditorDialog dialog(QString::fromStdString(board_->game().position().toFen()),
                                    board_->game().position().isChess960(), this, appearance);
        if (dialog.exec() == QDialog::Accepted) loadFen(dialog.fen());
    }
    void loadFen(const QString& text) {
        QString fen = text.trimmed();
        static const QRegularExpression taggedFen(QStringLiteral("^\\[FEN\\s+\"([^\"]+)\"\\]$"),
                                                   QRegularExpression::CaseInsensitiveOption);
        const auto tagged = taggedFen.match(fen);
        if (tagged.hasMatch()) fen = tagged.captured(1).trimmed();
        static const QRegularExpression fenPrefix(QStringLiteral("^(?:FEN|Position)\\s*:\\s*"),
                                                   QRegularExpression::CaseInsensitiveOption);
        fen.remove(fenPrefix);
        if (fen.startsWith(QStringLiteral("FEN "), Qt::CaseInsensitive)) fen.remove(0, 4);
        const auto bytes = fen.trimmed().toUtf8();
        const auto position = zelyrachess::chess::Position::fromValidatedFen(
            std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())),
            board_->game().position().isChess960());
        if (!position) {
            QMessageBox::warning(this, tr("Invalid FEN"), tr("The FEN is malformed or does not describe a valid chess position. The current game was not changed."));
            return;
        }
        if (!board_->confirmDiscard()) return;
        board_->loadPosition(*position);
    }
    void startChess960Game() {
        bool accepted = false;
        int defaultIdx = static_cast<int>(QRandomGenerator::global()->bounded(960));
        if (defaultIdx == 518) defaultIdx = (defaultIdx + 1) % 960;
        const int index = QInputDialog::getInt(this, tr("New Chess960 game"),
            tr("Scharnagl position (0–959, 518 = Standard):"), defaultIdx, 0, 959, 1, &accepted);
        if (!accepted || !board_->confirmDiscard()) return;
        const auto initial = zelyrachess::chess::Position::chess960Start(static_cast<unsigned>(index));
        if (!initial) return;
        if (mode_ != Mode::Local) abortEngineGame();
        pendingEngineMatchStart_ = false;
        engineMatch_.stop();
        (void)engine_.stopSearch();
        board_->loadPosition(*initial);
        updateModeLabel();
    }
    bool confirmAllTabs() {
        for (int i = 0; i < tabs_->count(); ++i) {
            auto* candidate = static_cast<Board*>(tabs_->widget(i));
            if (candidate && !candidate->confirmDiscard()) return false;
        }
        return true;
    }
    void installBoardHandler(Board* target) {
        target->setMoveGuard([this, target] {
            if (target != board_ || gamePaused_ || !clockResult_.isEmpty()) return false;
            movePlayedAt_ = clockNow();
            if (const auto flagged = clock_.flaggedSide(movePlayedAt_)) {
                expireClock(*flagged);
                return false;
            }
            return !clock_.control().enabled() || clock_.snapshot().running;
        });
        target->setGameChangedHandler([this, target](bool movePlayed) {
            syncRecovery(target);
            if (target != board_) return;
            if (movePlayed && gameSoundHandler_) {
                const auto san = target->game().sanAt(target->game().currentNodeId());
                gameSoundHandler_(zelyrachess::ui::gameSoundForMove(san ? std::string_view(*san) : std::string_view{}));
            }
            if (target->sessionGeneration() != graphSessionGeneration_) {
                resetClock(target->game().position().sideToMove());
                updateModeLabel();
                clearPendingPremove();
                analysisManager_.stop();
                activeAnalysisRequest_ = 0;
                activeAnalysisPosition_.reset();
                activeAnalysisPositionFen_.clear();
                if (engine_.isSearching()) (void)engine_.stopSearch();
                engineAnalyzedPosition_.reset();
                resetEvaluationGraphForBoard(target);
                analysisTree_->clear();
            } else {
                syncClockToGame(movePlayed);
                saveCompletedGame(target);
            }
            syncDualViewFromActiveBoard();
            if (activeAnalysisRequest_ && activeAnalysisPositionFen_ != QString::fromStdString(board_->game().position().toFen())) {
                stopMultiEngineAnalysis();
                analysisTree_->clear();
                activeAnalysisPosition_.reset();
                activeAnalysisPositionFen_.clear();
            }
            updateMoves(); updateActions(); updateOpeningLabel();
            probeCurrentPosition();
            if (engine_.isPondering() && engineAnalyzedPosition_ &&
                engineAnalyzedPosition_->toFen() == board_->game().position().toFen()) {
                activeEngineNodeId_ = board_->game().currentNodeId();
                (void)engine_.ponderHit();
            } else if(engine_.isSearching() && engineAnalyzedPosition_ &&
               (engineAnalyzedPosition_->toFen()!=board_->game().position().toFen() || board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing)) {
                (void)engine_.stopSearch();
            }
            if (autoLiveAnalysis_ && autoLiveAnalysis_->isChecked() && liveAnalysisTimer_
                && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing) {
                liveAnalysisTimer_->start();
            }
            if (mode_ == Mode::Engine) {
                const bool engineTurn = board_->game().position().sideToMove() != humanSide_;
                const bool ongoing = !gamePaused_ && clockResult_.isEmpty() &&
                    board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing;
                if (!ongoing) clearPendingPremove();
                board_->setPremoveInputEnabled(engineTurn && ongoing, humanSide_);
                board_->setEnabled(ongoing);
                if (engineTurn && ongoing)
                    QTimer::singleShot(0, this, [this] { startEngineTurn(); });
            } else if (mode_ == Mode::EngineMatch) {
                clearPendingPremove();
                board_->setEnabled(false);
                if (!gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing && clockResult_.isEmpty())
                    scheduleEngineMatchTurn();
                else { engineMatchTurnTimer_.stop(); engineMatch_.stop(); }
            } else {
                clearPendingPremove();
                board_->setEnabled(!gamePaused_ && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing && clockResult_.isEmpty());
            }
        });
        target->setPremoveIntentHandler([this, target](std::optional<zelyrachess::game::PremoveIntent> intent) {
            if (target != board_ || mode_ != Mode::Engine || gamePaused_ ||
                board_->game().position().sideToMove() == humanSide_ ||
                board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) {
                clearPendingPremove();
                return;
            }
            pendingPremove_ = std::move(intent);
            if (pendingPremove_)
                statusBar()->showMessage(tr("Premove queued — press Escape to cancel."));
            else statusBar()->showMessage(tr("Premove cancelled."), 3000);
        });
    }
    void clearPendingPremove() {
        pendingPremove_.reset();
        if (!board_) return;
        board_->setPremoveIntent(std::nullopt);
        board_->setPremoveInputEnabled(false, humanSide_);
    }
    void setupSpecialistTabs() {
        const auto addPage = [this](const char* name, const QString& label) {
            auto* page = new QWidget(analysisWorkspace_);
            page->setObjectName(QString::fromLatin1(name));
            auto* layout = new QVBoxLayout(page);
            layout->setContentsMargins(8, 9, 8, 8);
            layout->setSpacing(8);
            analysisWorkspace_->addTab(page, label);
            return layout;
        };
        auto* openingPage = addPage("openingAnalysisTab", QObject::tr("Opening"));
        auto* openingCard = new QFrame(openingPage->parentWidget());
        openingCard->setObjectName(QStringLiteral("openingSummaryCard"));
        openingCard->setFrameShape(QFrame::StyledPanel);
        auto* openingCardLayout = new QVBoxLayout(openingCard);
        openingCardLayout->setContentsMargins(10, 8, 10, 8);
        openingCardLayout->setSpacing(5);
        openingContext_ = new QLabel(openingCard);
        openingContext_->setObjectName(QStringLiteral("analysisOpeningContext"));
        openingContext_->setTextFormat(Qt::PlainText);
        openingContext_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        openingContext_->setWordWrap(true);
        openingContext_->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 10.5pt;"));
        openingTelemetryLabel_ = new QLabel(openingCard);
        openingTelemetryLabel_->setObjectName(QStringLiteral("openingTelemetryLabel"));
        openingTelemetryLabel_->setWordWrap(true);
        openingCardLayout->addWidget(openingContext_);
        openingCardLayout->addWidget(openingTelemetryLabel_);
        openingPage->addWidget(openingCard);

        auto* openingContTitle = new QLabel(QObject::tr("Named opening continuations (double-click to play)"), openingPage->parentWidget());
        openingContTitle->setStyleSheet(QStringLiteral("font-weight: 600; font-size: 9pt;"));
        openingPage->addWidget(openingContTitle);
        openingContinuationsTable_ = new QTableWidget(0, 3, openingPage->parentWidget());
        openingContinuationsTable_->setObjectName(QStringLiteral("openingContinuationsTable"));
        openingContinuationsTable_->setHorizontalHeaderLabels({QObject::tr("Move"), QObject::tr("ECO"), QObject::tr("Opening / Variation")});
        openingContinuationsTable_->verticalHeader()->hide();
        openingContinuationsTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        openingContinuationsTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        openingContinuationsTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        openingContinuationsTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
        openingContinuationsTable_->setSelectionMode(QAbstractItemView::SingleSelection);
        openingContinuationsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        openingContinuationsTable_->setMinimumHeight(170);
        QObject::connect(openingContinuationsTable_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
            if (!board_ || !openingContinuationsTable_) return;
            auto* item = openingContinuationsTable_->item(row, 0);
            if (!item) return;
            const QString uci = item->data(Qt::UserRole).toString();
            if (uci.isEmpty()) return;
            if (const auto move = zelyrachess::notation::parseUci(board_->currentPosition(), uci.toStdString())) {
                (void)board_->playMove(*move);
            }
        });
        openingPage->addWidget(openingContinuationsTable_, 1);

        auto* openingActionsRow = new QHBoxLayout();
        openingActionsRow->setSpacing(6);
        auto* btnAdvisor = new QToolButton(openingPage->parentWidget());
        btnAdvisor->setObjectName(QStringLiteral("analysisOpenOpeningAdvisor"));
        btnAdvisor->setDefaultAction(openingAdvisorAction_);
        btnAdvisor->setToolButtonStyle(Qt::ToolButtonTextOnly);
        auto* btnBook = new QToolButton(openingPage->parentWidget());
        btnBook->setObjectName(QStringLiteral("analysisOpenOpeningBook"));
        btnBook->setDefaultAction(openingBookAction_);
        btnBook->setToolButtonStyle(Qt::ToolButtonTextOnly);
        openingActionsRow->addWidget(btnAdvisor, 1);
        openingActionsRow->addWidget(btnBook, 1);
        openingPage->addLayout(openingActionsRow);

        auto* endgamePage = addPage("endgameAnalysisTab", QObject::tr("Endgame"));
        auto* endgameCard = new QFrame(endgamePage->parentWidget());
        endgameCard->setObjectName(QStringLiteral("endgameSummaryCard"));
        endgameCard->setFrameShape(QFrame::StyledPanel);
        auto* endgameCardLayout = new QVBoxLayout(endgameCard);
        endgameCardLayout->setContentsMargins(10, 8, 10, 8);
        endgameCardLayout->setSpacing(6);
        endgameTypeLabel_ = new QLabel(endgameCard);
        endgameTypeLabel_->setObjectName(QStringLiteral("endgameTypeLabel"));
        endgameTypeLabel_->setWordWrap(true);
        endgameTypeLabel_->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 10.5pt;"));
        endgamePawnLabel_ = new QLabel(endgameCard);
        endgamePawnLabel_->setObjectName(QStringLiteral("endgamePawnLabel"));
        endgamePawnLabel_->setWordWrap(true);
        endgameKingLabel_ = new QLabel(endgameCard);
        endgameKingLabel_->setObjectName(QStringLiteral("endgameKingLabel"));
        endgameKingLabel_->setWordWrap(true);
        endgameHalfmoveBar_ = new QProgressBar(endgameCard);
        endgameHalfmoveBar_->setObjectName(QStringLiteral("endgameHalfmoveBar"));
        endgameHalfmoveBar_->setRange(0, 100);
        endgameHalfmoveBar_->setValue(0);
        endgameHalfmoveBar_->setFormat(QObject::tr("50-move rule: %v / 100 half-moves"));
        endgameCardLayout->addWidget(endgameTypeLabel_);
        endgameCardLayout->addWidget(endgamePawnLabel_);
        endgameCardLayout->addWidget(endgameKingLabel_);
        endgameCardLayout->addWidget(endgameHalfmoveBar_);
        endgamePage->addWidget(endgameCard);

        auto* tbBox = new QGroupBox(QObject::tr("Syzygy Tablebases"), endgamePage->parentWidget());
        auto* tbLayout = new QVBoxLayout(tbBox);
        tbLayout->setContentsMargins(8, 6, 8, 6);
        tbLayout->addWidget(tablebaseStatus_);
        endgamePage->addWidget(tbBox);

        auto* endgameActionsRow = new QHBoxLayout();
        endgameActionsRow->setSpacing(6);
        auto* btnEndgame = new QToolButton(endgamePage->parentWidget());
        btnEndgame->setObjectName(QStringLiteral("analysisOpenEndgameExplorer"));
        btnEndgame->setDefaultAction(endgameAction_);
        btnEndgame->setToolButtonStyle(Qt::ToolButtonTextOnly);
        auto* btnTb = new QToolButton(endgamePage->parentWidget());
        btnTb->setObjectName(QStringLiteral("analysisManageTablebases"));
        btnTb->setDefaultAction(manageTablebasesAction_);
        btnTb->setToolButtonStyle(Qt::ToolButtonTextOnly);
        endgameActionsRow->addWidget(btnEndgame, 1);
        endgameActionsRow->addWidget(btnTb, 1);
        endgamePage->addLayout(endgameActionsRow);
        endgamePage->addStretch();

        auto* trainingPage = addPage("trainingAnalysisTab", QObject::tr("Training"));
        auto* trainingProfileCard = new QFrame(trainingPage->parentWidget());
        trainingProfileCard->setObjectName(QStringLiteral("trainingProfileCard"));
        trainingProfileCard->setFrameShape(QFrame::StyledPanel);
        auto* trainingProfileLayout = new QVBoxLayout(trainingProfileCard);
        trainingProfileLayout->setContentsMargins(10, 8, 10, 8);
        trainingProfileLayout->setSpacing(5);
        trainingProfileLabel_ = new QLabel(trainingProfileCard);
        trainingProfileLabel_->setObjectName(QStringLiteral("trainingProfileLabel"));
        trainingProfileLabel_->setWordWrap(true);
        trainingProfileLabel_->setStyleSheet(QStringLiteral("font-weight: 600;"));
        trainingGoalBar_ = new QProgressBar(trainingProfileCard);
        trainingGoalBar_->setObjectName(QStringLiteral("trainingGoalBar"));
        trainingGoalBar_->setRange(0, 100);
        trainingGoalBar_->setValue(0);
        trainingProfileLayout->addWidget(trainingProfileLabel_);
        trainingProfileLayout->addWidget(trainingGoalBar_);
        trainingPage->addWidget(trainingProfileCard);

        auto* tacticalCard = new QFrame(trainingPage->parentWidget());
        tacticalCard->setObjectName(QStringLiteral("trainingTacticalCard"));
        tacticalCard->setFrameShape(QFrame::StyledPanel);
        auto* tacticalLayout = new QVBoxLayout(tacticalCard);
        tacticalLayout->setContentsMargins(10, 8, 10, 8);
        tacticalLayout->setSpacing(5);
        auto* tacticalTitle = new QLabel(QObject::tr("Position Candidate-Move Radar (CCT)"), tacticalCard);
        tacticalTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
        trainingTacticalLabel_ = new QLabel(tacticalCard);
        trainingTacticalLabel_->setObjectName(QStringLiteral("trainingTacticalLabel"));
        trainingTacticalLabel_->setWordWrap(true);
        trainingHintLabel_ = new QLabel(tacticalCard);
        trainingHintLabel_->setObjectName(QStringLiteral("trainingHintLabel"));
        trainingHintLabel_->setWordWrap(true);
        trainingContext_ = new QLabel(tacticalCard);
        trainingContext_->setObjectName(QStringLiteral("analysisTrainingContext"));
        trainingContext_->setTextFormat(Qt::PlainText);
        trainingContext_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        trainingContext_->setWordWrap(true);
        tacticalLayout->addWidget(tacticalTitle);
        tacticalLayout->addWidget(trainingTacticalLabel_);
        tacticalLayout->addWidget(trainingHintLabel_);
        tacticalLayout->addWidget(trainingContext_);
        trainingPage->addWidget(tacticalCard);

        auto* trainingActionsRow = new QHBoxLayout();
        trainingActionsRow->setSpacing(6);
        auto* btnTraining = new QToolButton(trainingPage->parentWidget());
        btnTraining->setObjectName(QStringLiteral("analysisOpenTrainingStudio"));
        btnTraining->setDefaultAction(trainingStudioAction_);
        btnTraining->setToolButtonStyle(Qt::ToolButtonTextOnly);
        auto* btnLearn = new QToolButton(trainingPage->parentWidget());
        btnLearn->setObjectName(QStringLiteral("analysisOpenLearningCenter"));
        btnLearn->setText(QObject::tr("Learning Center"));
        btnLearn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QObject::connect(btnLearn, &QToolButton::clicked, this, [this] { showLearningCenter(); });
        trainingActionsRow->addWidget(btnTraining, 1);
        trainingActionsRow->addWidget(btnLearn, 1);
        trainingPage->addLayout(trainingActionsRow);

        auto* practiceHereBtn = new QToolButton(trainingPage->parentWidget());
        practiceHereBtn->setObjectName(QStringLiteral("analysisPracticeCurrentPosition"));
        practiceHereBtn->setText(QObject::tr("Practice current position in Training Studio"));
        practiceHereBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        practiceHereBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        QObject::connect(practiceHereBtn, &QToolButton::clicked, this, [this] {
            if (!board_) return;
            showTrainingStudio(QString::fromStdString(board_->currentPosition().toFen()));
        });
        trainingPage->addWidget(practiceHereBtn);
        trainingPage->addStretch();

        // Dedicated "Log" tab in the right sidebar (default home for UCI Engine Log, with optional Detach)
        auto* logTabLayout = engineLogTabLayout_ = addPage("logAnalysisTab", QObject::tr("Log"));
        analysisWorkspace_->setTabToolTip(analysisWorkspace_->count() - 1, QObject::tr("Engine log (UCI)"));
        auto* logHeaderRow = new QHBoxLayout();
        logHeaderRow->setContentsMargins(0, 0, 0, 0);
        logHeaderRow->setSpacing(6);
        clearEngineLogBtn_ = new QToolButton(logTabLayout->parentWidget());
        clearEngineLogBtn_->setObjectName(QStringLiteral("clearEngineLogButton"));
        clearEngineLogBtn_->setText(QObject::tr("Clear"));
        clearEngineLogBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QObject::connect(clearEngineLogBtn_, &QToolButton::clicked, this, [this] {
            if (engineOutput_) engineOutput_->clear();
        });
        detachEngineLogBtn_ = new QToolButton(logTabLayout->parentWidget());
        detachEngineLogBtn_->setObjectName(QStringLiteral("detachEngineLogButton"));
        detachEngineLogBtn_->setText(QObject::tr("Detach window"));
        detachEngineLogBtn_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        QObject::connect(detachEngineLogBtn_, &QToolButton::clicked, this, [this] {
            setEngineLogDetached(!engineLogDetached_);
        });
        logHeaderRow->addStretch(1);
        logHeaderRow->addWidget(clearEngineLogBtn_);
        logHeaderRow->addWidget(detachEngineLogBtn_);
        logTabLayout->addLayout(logHeaderRow);

        engineLogDetachedHint_ = new QLabel(QObject::tr("Engine log is currently detached in a separate window."), logTabLayout->parentWidget());
        engineLogDetachedHint_->setWordWrap(true);
        engineLogDetachedHint_->setAlignment(Qt::AlignCenter);
        engineLogDetachedHint_->hide();
        logTabLayout->addWidget(engineLogDetachedHint_);

        // Move engineOutput_ from bottom dock into the right sidebar "Log" tab by default
        engineOutputDock_->setWidget(nullptr);
        engineOutput_->setParent(logTabLayout->parentWidget());
        logTabLayout->addWidget(engineOutput_, 1);
        engineOutput_->show();
        engineOutputDock_->hide();
    }
    void showTrainingStudio(const QString& positions = {}) {
        using zelyrachess::ui::TrainingDialog;
        const auto& game = board_->game();
        std::optional<TrainingDialog::PlayedMove> selectedMove;
        if (const auto parent = game.parentNodeId()) {
            const auto before = game.positionAt(*parent);
            const auto move = game.lastMove();
            if (before && move && !before->isChess960())
                selectedMove = TrainingDialog::PlayedMove{*before, *move,
                    static_cast<unsigned>(game.currentIndex() - 1)};
        }
        if (auto* existing = findChild<TrainingDialog*>()) {
            existing->setCurrentMove(selectedMove);
            if (!positions.isEmpty()) existing->importEpd(positions);
            zelyrachess::ui::showAndRaiseDialog(*existing);
            return;
        }
        auto* dialog = new TrainingDialog(availableEngineProfiles(), selectedMove, false, this);
        dialog->setBoardAppearance(zelyrachess::ui::readBoardAppearance(settings_, zelyrachess::ui::BoardProfile::Training));
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        if (!positions.isEmpty()) dialog->importEpd(positions);
        dialog->show();
    }
    void manageGlobalLichessToken() {
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setObjectName(QStringLiteral("globalLichessTokenDialog"));
        dialog.setWindowTitle(QObject::tr("Lichess API key (all modules)"));
        dialog.resize(540, 230);
        auto* layout = new QVBoxLayout(&dialog);
        auto* info = new QLabel(QObject::tr(
            "Speichere deinen persönlichen Lichess-API-Schlüssel dauerhaft für alle Programmbestandteile "
            "(Eröffnungsanalyse / Lichess-Explorer und Online-Spiel / Lichess Board API)."), &dialog);
        info->setWordWrap(true);
        layout->addWidget(info);

        QString current;
        if (settings_) {
            current = settings_->value(QStringLiteral("online/lichessToken_v1")).toString().trimmed();
            if (current.isEmpty()) {
                current = settings_->value(QStringLiteral("opening/lichessToken_v1")).toString().trimmed();
            }
        }
        auto* tokenEdit = new QLineEdit(&dialog);
        tokenEdit->setObjectName(QStringLiteral("globalLichessTokenEdit"));
        tokenEdit->setEchoMode(QLineEdit::Password);
        tokenEdit->setMaxLength(512);
        tokenEdit->setPlaceholderText(QObject::tr("Persönlicher Lichess-API-Schlüssel (lip_…)"));
        tokenEdit->setText(current);
        layout->addWidget(tokenEdit);

        auto* optRow = new QHBoxLayout();
        auto* showCheck = new QCheckBox(QObject::tr("Schlüssel anzeigen"), &dialog);
        QObject::connect(showCheck, &QCheckBox::toggled, tokenEdit, [tokenEdit](bool checked) {
            tokenEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
        });
        auto* createLink = new QPushButton(QObject::tr("Auf lichess.org erstellen…"), &dialog);
        QObject::connect(createLink, &QPushButton::clicked, &dialog, [] {
            QDesktopServices::openUrl(QUrl(QStringLiteral(
                "https://lichess.org/account/oauth/token/create?scopes[]=board:play&description=ZelyraChess")));
        });
        optRow->addWidget(showCheck);
        optRow->addStretch(1);
        optRow->addWidget(createLink);
        layout->addLayout(optRow);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
        auto* saveBtn = buttons->addButton(QObject::tr("Dauerhaft speichern"), QDialogButtonBox::AcceptRole);
        auto* clearBtn = buttons->addButton(QObject::tr("Schlüssel entfernen"), QDialogButtonBox::DestructiveRole);
        saveBtn->setObjectName(QStringLiteral("globalLichessTokenSave"));
        clearBtn->setObjectName(QStringLiteral("globalLichessTokenClear"));
        layout->addWidget(buttons);

        enum class Action { None, Save, Clear };
        Action action = Action::None;
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        QObject::connect(saveBtn, &QPushButton::clicked, &dialog, [&] { action = Action::Save; dialog.accept(); });
        QObject::connect(clearBtn, &QPushButton::clicked, &dialog, [&] { action = Action::Clear; dialog.accept(); });
        const auto validate = [&] {
            saveBtn->setEnabled(zelyrachess::ui::validOnlineOpeningToken(tokenEdit->text().trimmed().toUtf8()));
        };
        QObject::connect(tokenEdit, &QLineEdit::textChanged, &dialog, validate);
        clearBtn->setEnabled(!current.isEmpty());
        validate();
        tokenEdit->setFocus();

        if (dialog.exec() != QDialog::Accepted) return;
        if (action == Action::Save) {
            const QString entered = tokenEdit->text().trimmed();
            if (!zelyrachess::ui::validOnlineOpeningToken(entered.toUtf8())) return;
            if (settings_) {
                settings_->setValue(QStringLiteral("online/lichessToken_v1"), entered);
                settings_->setValue(QStringLiteral("online/lichessRememberToken_v1"), true);
                settings_->setValue(QStringLiteral("opening/lichessToken_v1"), entered);
                settings_->sync();
            }
            if (openingWorkspace_) openingWorkspace_->reloadSavedLichessToken();
            if (onlinePlayDialog_) onlinePlayDialog_->reloadSavedLichessToken();
            statusBar()->showMessage(QObject::tr("Lichess-Schlüssel dauerhaft für alle Programmbestandteile gespeichert."), 4000);
        } else if (action == Action::Clear) {
            if (settings_) {
                settings_->remove(QStringLiteral("online/lichessToken_v1"));
                settings_->setValue(QStringLiteral("online/lichessRememberToken_v1"), false);
                settings_->remove(QStringLiteral("opening/lichessToken_v1"));
                settings_->sync();
            }
            if (openingWorkspace_) openingWorkspace_->reloadSavedLichessToken();
            if (onlinePlayDialog_) onlinePlayDialog_->reloadSavedLichessToken();
            statusBar()->showMessage(QObject::tr("Lichess-Schlüssel entfernt."), 4000);
        }
    }

    void showOpeningWorkspace(bool advisor, const QString& bookPath = {}) {
        if (!board_) return;
        if (!openingWorkspace_) {
            openingWorkspace_ = new zelyrachess::ui::OpeningDialog(settings_,
                [this]() -> const zelyrachess::game::Game& { return board_->game(); },
                [this] { return selectedDatabasePath_; }, this, bookPath);
            openingWorkspace_->setAttribute(Qt::WA_DeleteOnClose);
        } else if (!bookPath.isEmpty()) {
            openingWorkspace_->chooseBook(bookPath);
        }
        openingWorkspace_->updatePosition(board_->currentPosition());
        openingWorkspace_->showAdvisor(advisor);
    }
    void showEndgameExplorer() {
        if (!board_) return;
        if (!endgameExplorer_) {
            endgameExplorer_ = new zelyrachess::ui::EndgameDialog(this);
            endgameExplorer_->setAttribute(Qt::WA_DeleteOnClose);
        }
        zelyrachess::ui::showAndRaiseDialog(*endgameExplorer_);
        probeCurrentPosition();
    }
    void updateTablebaseStatus() {
        if (!tablebaseStatus_) return;
        tablebaseStatus_->setText(tablebasePaths_.isEmpty()
            ? QObject::tr("Syzygy tablebases are not configured")
            : QObject::tr("Syzygy tablebases configured (%1 directories)").arg(tablebasePaths_.size()));
        tablebaseStatus_->setProperty("tablebaseResult", false);
    }
    void manageSyzygyTablebases() {
        if ((packageCatalogWatcher_ && packageCatalogWatcher_->isRunning()) ||
            (packageDownloadWatcher_ && packageDownloadWatcher_->isRunning()) ||
            (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) ||
            (optionalTablebaseWatcher_ && optionalTablebaseWatcher_->isRunning()) ||
            (optionalTablebaseRemovalWatcher_ && optionalTablebaseRemovalWatcher_->isRunning())) {
            QMessageBox::information(this, QObject::tr("Data package task active"),
                QObject::tr("Wait for the current package task to finish before managing Syzygy tablebases."));
            return;
        }
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setWindowTitle(QObject::tr("Syzygy tablebases"));
        dialog.setMinimumWidth(520);
        auto* layout = new QVBoxLayout(&dialog);
        auto* description = new QLabel(QObject::tr("ZelyraChess includes standard-chess Syzygy data for positions with three or four pieces. Add more local .rtbw/.rtbz directories here."), &dialog);
        description->setWordWrap(true);
        layout->addWidget(description);
        const auto packageInfo = optionalSyzygyDescriptor();
        const auto optionalDirectory = optionalSyzygyInstallRoot();
        auto* packageBox = new QGroupBox(QObject::tr("Optional five-piece tablebases"), &dialog);
        auto* packageLayout = new QVBoxLayout(packageBox);
        auto* packageDescription = new QLabel(&dialog);
        packageDescription->setObjectName(QStringLiteral("optionalSyzygyPackageDescription"));
        packageDescription->setWordWrap(true);
        if (packageInfo) {
            const auto mib = static_cast<double>(packageInfo.descriptor->archiveBytes) / (1024.0 * 1024.0);
            packageDescription->setText(QObject::tr("Install all standard-chess WDL and DTZ tables for positions with up to five pieces. Download: %1 MiB. Hosted as a separate, SHA-256-verified GitHub release asset; not part of the application source archive.").arg(QLocale().toString(mib, 'f', 1)));
        } else {
            packageDescription->setText(QObject::tr("The optional tablebase package descriptor is unavailable or invalid."));
        }
        packageLayout->addWidget(packageDescription);
        auto* packageActions = new QHBoxLayout;
        auto* installPackage = new QPushButton(QObject::tr("Install five-piece data…"), packageBox);
        installPackage->setObjectName(QStringLiteral("installOptionalSyzygyPackage"));
        auto* removePackage = new QPushButton(QObject::tr("Remove installed package"), packageBox);
        removePackage->setObjectName(QStringLiteral("removeOptionalSyzygyPackage"));
        installPackage->setEnabled(packageInfo && !zelyrachess::tablebase::package::isInstalled(optionalDirectory));
        removePackage->setEnabled(zelyrachess::tablebase::package::isInstalled(optionalDirectory));
        packageActions->addWidget(installPackage);
        packageActions->addWidget(removePackage);
        packageActions->addStretch();
        packageLayout->addLayout(packageActions);
        layout->addWidget(packageBox);
        auto* paths = new QListWidget(&dialog);
        paths->setObjectName(QStringLiteral("syzygyPathList"));
        paths->addItems(tablebasePaths_);
        layout->addWidget(paths);
        auto* controls = new QHBoxLayout;
        auto* add = new QPushButton(QObject::tr("Add directory…"), &dialog);
        add->setObjectName(QStringLiteral("addSyzygyPath"));
        auto* remove = new QPushButton(QObject::tr("Remove selected"), &dialog);
        remove->setObjectName(QStringLiteral("removeSyzygyPath"));
        controls->addWidget(add);
        controls->addWidget(remove);
        controls->addStretch();
        layout->addLayout(controls);
        QObject::connect(add, &QPushButton::clicked, &dialog, [&dialog, paths] {
            const auto directory = QFileDialog::getExistingDirectory(&dialog, QObject::tr("Select Syzygy directory"));
            if (directory.isEmpty()) return;
            for (int i = 0; i < paths->count(); ++i)
                if (paths->item(i)->text() == directory) return;
            paths->addItem(directory);
        });
        QObject::connect(remove, &QPushButton::clicked, &dialog, [paths] {
            if (paths->currentRow() >= 0) delete paths->takeItem(paths->currentRow());
        });
        QObject::connect(installPackage, &QPushButton::clicked, &dialog,
            [this, paths, installPackage, removePackage] {
                startOptionalSyzygyInstall(paths, installPackage, removePackage);
            });
        QObject::connect(removePackage, &QPushButton::clicked, &dialog,
            [this, paths, installPackage, removePackage] {
                removeOptionalSyzygyPackage(paths, installPackage, removePackage);
            });
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        layout->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted) return;
        QStringList selected;
        for (int i = 0; i < paths->count(); ++i) selected.push_back(paths->item(i)->text());
        applyTablebasePaths(std::move(selected));
    }
    void applyTablebasePaths(QStringList paths) {
        tablebasePaths_ = std::move(paths);
        if (settings_) settings_->setValue(QStringLiteral("tablebase/syzygyPaths"), tablebasePaths_);
        updateTablebaseStatus();
        probeCurrentPosition();
    }
    QString optionalSyzygyInstallRoot() const {
        const auto data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        return data.isEmpty() ? QString{} : QDir(data).filePath(QStringLiteral("tablebases"));
    }
    zelyrachess::tablebase::package::DescriptorResult optionalSyzygyDescriptor() const {
        QFile descriptorFile(QStringLiteral(":/zelyrachess/tablebases/syzygy-5/package-descriptor.json"));
        QFile sourceManifest(QStringLiteral(":/zelyrachess/tablebases/syzygy-5/source-manifest.json"));
        if (!descriptorFile.open(QIODevice::ReadOnly) || !sourceManifest.open(QIODevice::ReadOnly))
            return {{}, QObject::tr("The optional tablebase package manifest could not be loaded.")};
        return zelyrachess::tablebase::package::parseDescriptor(descriptorFile.readAll(), sourceManifest.readAll());
    }
    void startOptionalSyzygyInstall(QListWidget* paths, QPushButton* installButton, QPushButton* removeButton) {
        using namespace zelyrachess::tablebase::package;
        if ((packageCatalogWatcher_ && packageCatalogWatcher_->isRunning()) ||
            (packageDownloadWatcher_ && packageDownloadWatcher_->isRunning()) ||
            (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) ||
            (optionalTablebaseWatcher_ && optionalTablebaseWatcher_->isRunning()) ||
            (optionalTablebaseRemovalWatcher_ && optionalTablebaseRemovalWatcher_->isRunning())) return;
        const auto descriptorResult = optionalSyzygyDescriptor();
        if (!descriptorResult) {
            QMessageBox::warning(this, QObject::tr("Tablebase package unavailable"), descriptorResult.error);
            return;
        }
        const auto descriptor = *descriptorResult.descriptor;
        const auto mib = static_cast<double>(descriptor.archiveBytes) / (1024.0 * 1024.0);
        const auto details = QObject::tr("Download %1 (%2 MiB) from the official ZelyraChess GitHub release. The archive and every extracted file are checked against pinned SHA-256 values before the package is activated.").arg(descriptor.title).arg(QLocale().toString(mib, 'f', 1));
        if (QMessageBox::question(this, QObject::tr("Install optional tablebases?"), details,
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
        const auto dataDirectory = optionalSyzygyInstallRoot();
        const auto cacheBase = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        const auto cacheDirectory = cacheBase.isEmpty() ? QString{} : QDir(cacheBase).filePath(QStringLiteral("tablebase-packages"));
        if (dataDirectory.isEmpty() || cacheDirectory.isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Tablebase package unavailable"), QObject::tr("Could not determine writable application data directories."));
            return;
        }
        auto* progress = new QProgressDialog(QObject::tr("Preparing tablebase download…"), QObject::tr("Pause download"), 0, 100, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setAutoClose(false);
        progress->setAutoReset(false);
        auto* watcher = new QFutureWatcher<Result>(this);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        optionalTablebaseWatcher_ = watcher;
        packageNetworkCancellation_ = cancelled;
        installButton->setEnabled(false);
        QObject::connect(progress, &QProgressDialog::canceled, this, [cancelled, progress] {
            cancelled->store(true, std::memory_order_relaxed);
            progress->setLabelText(QObject::tr("Pausing and saving the partial download…"));
            progress->setCancelButton(nullptr);
        });
        const QPointer<QListWidget> pathsGuard(paths);
        const QPointer<QPushButton> installGuard(installButton);
        const QPointer<QPushButton> removeGuard(removeButton);
        QObject::connect(watcher, &QFutureWatcher<Result>::finished, this,
            [this, watcher, progress, pathsGuard, installGuard, removeGuard] {
                Result result;
                try { result = watcher->result(); }
                catch (const std::exception& error) { result.error = QString::fromUtf8(error.what()); }
                progress->close(); progress->deleteLater(); watcher->deleteLater();
                optionalTablebaseWatcher_ = nullptr; packageNetworkCancellation_.reset();
                if (closeAfterPackageNetwork_) {
                    closeAfterPackageNetwork_ = false;
                    QTimer::singleShot(0, this, [this] { close(); });
                    return;
                }
                if (!result) {
                    if (!result.error.contains(QStringLiteral("canceled"), Qt::CaseInsensitive))
                        QMessageBox::warning(this, QObject::tr("Tablebase installation failed"), result.error);
                    if (installGuard) installGuard->setEnabled(true);
                    return;
                }
                const auto installed = QFileInfo(result.installedPath).absoluteFilePath();
                if (!tablebasePaths_.contains(installed)) tablebasePaths_.push_back(installed);
                if (settings_) settings_->setValue(QStringLiteral("tablebase/syzygyPaths"), tablebasePaths_);
                if (pathsGuard && !pathsGuard->findItems(installed, Qt::MatchExactly).size()) pathsGuard->addItem(installed);
                if (installGuard) installGuard->setEnabled(false);
                if (removeGuard) removeGuard->setEnabled(true);
                updateTablebaseStatus();
                probeCurrentPosition();
                QMessageBox::information(this, QObject::tr("Tablebases installed"), QObject::tr("The verified five-piece Syzygy package is ready to use."));
            });
        progress->show();
        watcher->setFuture(QtConcurrent::run([descriptor, dataDirectory, cacheDirectory, cancelled, progress] {
            return downloadAndInstall(descriptor, cacheDirectory, dataDirectory,
                [cancelled] { return cancelled->load(std::memory_order_relaxed); },
                [progress, cancelled](const Progress& event) {
                    QMetaObject::invokeMethod(progress, [progress, cancelled, event] {
                        if (cancelled->load(std::memory_order_relaxed)) return;
                        const auto phase = event.phase == Phase::Downloading ? QObject::tr("Downloading")
                            : (event.phase == Phase::Verifying ? QObject::tr("Verifying SHA-256") : QObject::tr("Installing"));
                        progress->setLabelText(QObject::tr("%1 · %2 of %3 MiB")
                            .arg(phase)
                            .arg(static_cast<double>(event.completed) / (1024.0 * 1024.0), 0, 'f', 1)
                            .arg(static_cast<double>(event.total) / (1024.0 * 1024.0), 0, 'f', 1));
                        const auto percent = event.total == 0 ? 0 : static_cast<int>(
                            std::min<long double>(100.0L, static_cast<long double>(event.completed) * 100.0L / event.total));
                        progress->setValue(percent);
                    }, Qt::QueuedConnection);
                });
        }));
    }
    void removeOptionalSyzygyPackage(QListWidget* paths, QPushButton* installButton, QPushButton* removeButton) {
        using namespace zelyrachess::tablebase::package;
        if ((packageCatalogWatcher_ && packageCatalogWatcher_->isRunning()) ||
            (packageDownloadWatcher_ && packageDownloadWatcher_->isRunning()) ||
            (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) ||
            (optionalTablebaseWatcher_ && optionalTablebaseWatcher_->isRunning()) ||
            (optionalTablebaseRemovalWatcher_ && optionalTablebaseRemovalWatcher_->isRunning())) return;
        if (QMessageBox::question(this, QObject::tr("Remove five-piece tablebases?"),
                QObject::tr("Remove the optional five-piece tablebase files from this computer? The built-in three- and four-piece tables remain installed."),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
        const auto dataDirectory = optionalSyzygyInstallRoot();
        auto* progress = new QProgressDialog(QObject::tr("Removing optional tablebases…"), QString(), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setCancelButton(nullptr);
        progress->setMinimumDuration(0);
        auto* watcher = new QFutureWatcher<QString>(this);
        optionalTablebaseRemovalWatcher_ = watcher;
        installButton->setEnabled(false); removeButton->setEnabled(false);
        const QPointer<QListWidget> pathsGuard(paths);
        const QPointer<QPushButton> installGuard(installButton);
        const QPointer<QPushButton> removeGuard(removeButton);
        QObject::connect(watcher, &QFutureWatcher<QString>::finished, this,
            [this, watcher, progress, dataDirectory, pathsGuard, installGuard, removeGuard] {
                const auto error = watcher->result();
                watcher->deleteLater(); progress->close(); progress->deleteLater();
                optionalTablebaseRemovalWatcher_ = nullptr;
                if (closeAfterPackageNetwork_) {
                    closeAfterPackageNetwork_ = false;
                    QTimer::singleShot(0, this, [this] { close(); });
                    return;
                }
                if (!error.isEmpty()) QMessageBox::warning(this, QObject::tr("Could not remove tablebases"), error);
                else {
                    const auto packagePrefix = QDir(dataDirectory).filePath(QStringLiteral("syzygy-5-v"));
                    for (int index = tablebasePaths_.size() - 1; index >= 0; --index)
                        if (tablebasePaths_.at(index).startsWith(packagePrefix)) tablebasePaths_.removeAt(index);
                    if (settings_) settings_->setValue(QStringLiteral("tablebase/syzygyPaths"), tablebasePaths_);
                    if (pathsGuard) {
                        for (int index = pathsGuard->count() - 1; index >= 0; --index)
                            if (pathsGuard->item(index)->text().startsWith(packagePrefix)) delete pathsGuard->takeItem(index);
                    }
                    updateTablebaseStatus(); probeCurrentPosition();
                }
                if (installGuard) installGuard->setEnabled(!zelyrachess::tablebase::package::isInstalled(dataDirectory));
                if (removeGuard) removeGuard->setEnabled(zelyrachess::tablebase::package::isInstalled(dataDirectory));
            });
        progress->show();
        watcher->setFuture(QtConcurrent::run([dataDirectory] {
            QString error;
            (void)removeInstalledPackage(dataDirectory, &error);
            return error;
        }));
    }
    void probeCurrentPosition() {
        if (!board_ || !tablebaseWatcher_) return;
        ++tablebaseGeneration_;
        const auto position = board_->game().position();
        tablebaseFen_ = QString::fromStdString(position.toFen());
        tablebaseProbePending_ = false;
        if (endgameExplorer_) endgameExplorer_->showPosition(position, board_->game().status());
        if (tablebasePaths_.isEmpty() && !endgameExplorer_) {
            updateTablebaseStatus();
            return;
        }
        tablebaseStatus_->setText(QObject::tr("Checking local Syzygy tablebases…"));
        tablebaseStatus_->setProperty("tablebaseResult", false);
        if (tablebaseProbeRunning_) {
            tablebaseProbePending_ = true;
            return;
        }
        tablebaseProbeRunning_ = true;
        const auto paths = tablebasePaths_;
        tablebaseWatcher_->setFuture(QtConcurrent::run([paths, position, generation = tablebaseGeneration_] {
            std::vector<std::string> directories;
            directories.reserve(static_cast<std::size_t>(paths.size()));
            for (const auto& path : paths) directories.push_back(path.toStdString());
            return std::pair{generation, zelyrachess::tablebase::probeSyzygy(directories, position)};
        }));
    }
    void finishTablebaseProbe() {
        tablebaseProbeRunning_ = false;
        if (tablebaseProbePending_) {
            probeCurrentPosition();
            return;
        }
        if (!board_ || !tablebaseWatcher_ || tablebaseFen_ != QString::fromStdString(board_->game().position().toFen())) return;
        const auto [generation, result] = tablebaseWatcher_->result();
        if (generation != tablebaseGeneration_) return;
        if (endgameExplorer_) endgameExplorer_->showPosition(board_->currentPosition(), board_->game().status(), &result);
        if (tablebasePaths_.isEmpty()) { updateTablebaseStatus(); return; }
        if (!result.whiteWdl) {
            QString message;
            switch (result.status) {
            case zelyrachess::tablebase::ProbeStatus::NotConfigured:
                message = QObject::tr("No usable Syzygy tablebase files were found in the selected directories."); break;
            case zelyrachess::tablebase::ProbeStatus::TooManyPieces:
                message = QObject::tr("This tablebase set does not cover the current position."); break;
            case zelyrachess::tablebase::ProbeStatus::CastlingRights:
                message = QObject::tr("Syzygy cannot be used while castling rights remain."); break;
            case zelyrachess::tablebase::ProbeStatus::UnsupportedVariant:
                message = QObject::tr("Syzygy probing is currently available for standard chess only."); break;
            case zelyrachess::tablebase::ProbeStatus::InvalidPosition:
                message = QObject::tr("The current position is not valid for Syzygy probing."); break;
            case zelyrachess::tablebase::ProbeStatus::Checkmate: message = QObject::tr("Checkmate"); break;
            case zelyrachess::tablebase::ProbeStatus::Stalemate: message = QObject::tr("Stalemate"); break;
            case zelyrachess::tablebase::ProbeStatus::AutomaticDraw75MoveRule:
                message = QObject::tr("Draw by the automatic 75-move rule."); break;
            case zelyrachess::tablebase::ProbeStatus::ProbeFailed:
                message = QObject::tr("The Syzygy position could not be probed."); break;
            case zelyrachess::tablebase::ProbeStatus::Success:
            case zelyrachess::tablebase::ProbeStatus::WdlOnly:
                message = QObject::tr("No Syzygy result for this position"); break;
            }
            if (result.largestSupported >= 3)
                message += QObject::tr(" · available through %1 pieces").arg(result.largestSupported);
            tablebaseStatus_->setText(message);
            tablebaseStatus_->setProperty("tablebaseResult", false);
            return;
        }
        QString outcome;
        switch (*result.whiteWdl) {
        case zelyrachess::tablebase::Wdl::Win: outcome = QObject::tr("Win"); break;
        case zelyrachess::tablebase::Wdl::CursedWin: outcome = QObject::tr("Cursed win"); break;
        case zelyrachess::tablebase::Wdl::Draw: outcome = QObject::tr("Draw"); break;
        case zelyrachess::tablebase::Wdl::BlessedLoss: outcome = QObject::tr("Blessed loss"); break;
        case zelyrachess::tablebase::Wdl::Loss: outcome = QObject::tr("Loss"); break;
        }
        QString text = QObject::tr("Syzygy · White: %1").arg(outcome);
        if (result.distanceToZero) text += QObject::tr(" · DTZ %1").arg(*result.distanceToZero);
        if (result.largestSupported >= 3)
            text += QObject::tr(" · up to %1 pieces").arg(result.largestSupported);
        if (result.bestMove) {
            const auto san = zelyrachess::notation::formatSan(board_->game().position(), *result.bestMove);
            if (san) text += QObject::tr(" · Best move: %1").arg(QString::fromStdString(*san));
        }
        tablebaseStatus_->setText(text);
        tablebaseStatus_->setToolTip(result.message.empty() ? text : QString::fromStdString(result.message));
        tablebaseStatus_->setProperty("tablebaseResult", true);
    }
    struct TabRecovery {
        zelyrachess::ui::SessionStore store;
        std::shared_ptr<zelyrachess::ui::RecoveryLease> lease;
        explicit TabRecovery(QString path) : store(std::move(path)), lease(std::make_shared<zelyrachess::ui::RecoveryLease>(store.filePath())) {}
    };
    QString recoveryPathFor(int id) const {
        if (id == 1 || sessionStore_.filePath().isEmpty()) return sessionStore_.filePath();
        return sessionStore_.filePath() + QStringLiteral(".tab%1").arg(id);
    }
    void createTabRecovery(int id) {
        if (id <= 1 || sessionStore_.filePath().isEmpty() || tabRecovery_.contains(id)) return;
        tabRecovery_.emplace(id, std::make_unique<TabRecovery>(recoveryPathFor(id)));
    }
    void restoreSavedTabs() {
        if (sessionStore_.filePath().isEmpty() || recoveryBlocked_) return;
        for (int id = 2; id <= 32; ++id) {
            const auto path = recoveryPathFor(id);
            if (!QFileInfo::exists(path)) continue;
            createTabRecovery(id);
            auto* tab = new Board(tabs_);
            tab->setProperty("zelyraRecoveryId", id);
            tab->setProperty("zelyraRecoveryLoading", true);
            tab->setEnabled(false);
            const auto index = tabs_->addTab(tab, tr("Game %1").arg(id));
            tabs_->setCurrentIndex(index);
            installBoardHandler(tab);
            const auto store = tabRecovery_.at(id)->store;
            const auto lease = tabRecovery_.at(id)->lease;
            recoveryQueue_.submit([store, lease] {
                if (!lease->acquire()) return zelyrachess::ui::RecoveryQueue::Result{};
                return zelyrachess::ui::RecoveryQueue::Result{true, store.load()};
            }, [this, tab, id](zelyrachess::ui::RecoveryQueue::Result result) {
                using LoadStatus = zelyrachess::ui::SessionStore::LoadStatus;
                const auto loaded = result.load.value_or(zelyrachess::ui::SessionStore::LoadResult{LoadStatus::ReadError, std::nullopt});
                if (result.ok && loaded.status == LoadStatus::Loaded && loaded.game) {
                    const auto answer = QMessageBox::question(this, tr("Restore game tab?"),
                        tr("An unsaved game from another tab was found. Restore it?"),
                        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                    if (answer == QMessageBox::Yes) tab->loadGame(*loaded.game);
                    else { clearRecoveryFor(tab); createTabRecovery(id); }
                } else if (!result.ok || loaded.status == LoadStatus::Corrupted || loaded.status == LoadStatus::ReadError) {
                    tab->setProperty("zelyraRecoveryBlocked", true);
                    setRecoveryWarningVisible(true);
                    statusBar()->showMessage(tr("Recovery for game tab %1 could not be read; its file was preserved.").arg(id), 8000);
                }
                tab->setProperty("zelyraRecoveryLoading", false);
                tab->setEnabled(true);
                if (tab == board_) updateActions();
                if (!recoveryQueue_.hasPending() && !recoveryBlocked_) recoveryStatus_->clearStatus();
            });
        }
    }
    zelyrachess::ui::SessionStore* recoveryStoreFor(Board* target) {
        const int id = target->property("zelyraRecoveryId").toInt();
        if (id <= 1) return &sessionStore_;
        const auto it = tabRecovery_.find(id);
        return it == tabRecovery_.end() ? nullptr : &it->second->store;
    }
    std::shared_ptr<zelyrachess::ui::RecoveryLease> recoveryLeaseFor(Board* target) {
        const int id = target->property("zelyraRecoveryId").toInt();
        if (id <= 1) return recoveryLease_;
        const auto it = tabRecovery_.find(id);
        return it == tabRecovery_.end() ? std::shared_ptr<zelyrachess::ui::RecoveryLease>{} : it->second->lease;
    }
    void clearRecoveryFor(Board* target) {
        auto* store = recoveryStoreFor(target);
        if (!store || !store->enabled() || !recoveryLeaseFor(target)) return;
        const auto storeCopy = *store;
        const auto lease = recoveryLeaseFor(target);
        recoveryQueue_.submit([storeCopy, lease] {
            if (!lease->acquire()) return zelyrachess::ui::RecoveryQueue::Result{};
            return zelyrachess::ui::RecoveryQueue::Result{storeCopy.clear(), std::nullopt};
        }, [this](zelyrachess::ui::RecoveryQueue::Result result) {
            if (!result.ok) reportRecoveryWriteFailure();
        });
        const int id = target->property("zelyraRecoveryId").toInt();
        if (id > 1) tabRecovery_.erase(id);
    }
    std::chrono::milliseconds clockNow() const {
        if (clockSource_) return clockSource_();
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch());
    }
    QStringList timeControlChoices() const {
        return {QWidget::tr("No clock"), QWidget::tr("Blitz — 3 min + 2 sec Fischer"), QWidget::tr("Blitz — 5 min + 3 sec Fischer"),
                QWidget::tr("Blitz — 10 min"), QWidget::tr("Tournament — 90 min + 30 min every 40 moves"),
                QWidget::tr("Bronstein — 5 min + 2 sec delay"), QWidget::tr("Rapid — 15 min + 10 sec Fischer")};
    }
    QVector<zelyrachess::engine::EngineProfile> availableEngineProfiles() const {
        using zelyrachess::engine::EngineProfile;
        auto profiles = zelyrachess::engine::detectInstalledEngines();
        if (settings_) {
            for (const auto& saved : zelyrachess::engine::loadSavedProfiles(*settings_)) {
                const auto canonicalPath = [](const QString& path) {
                    const QFileInfo info(path);
                    return info.canonicalFilePath().isEmpty() ? info.absoluteFilePath() : info.canonicalFilePath();
                };
                const auto duplicate = std::find_if(profiles.begin(), profiles.end(), [&](const auto& profile) {
                    return canonicalPath(profile.program) == canonicalPath(saved.program) &&
                           profile.arguments == saved.arguments;
                });
                if (duplicate == profiles.end()) profiles.push_back(saved);
                else *duplicate = saved;
            }
        }
        if (!engineProgram_.isEmpty()) {
            const QFileInfo info(engineProgram_);
            const auto canonical = info.canonicalFilePath().isEmpty() ? info.absoluteFilePath() : info.canonicalFilePath();
            const auto active = std::find_if(profiles.begin(), profiles.end(), [&](const auto& profile) {
                const QFileInfo candidate(profile.program);
                const auto path = candidate.canonicalFilePath().isEmpty() ? candidate.absoluteFilePath() : candidate.canonicalFilePath();
                return path == canonical && profile.arguments == engineArguments_;
            });
            if (active == profiles.end())
                profiles.push_back({info.completeBaseName(), canonical, engineArguments_, false});
        }
        return profiles;
    }
    void showEngineManager() {
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setObjectName(QStringLiteral("engineManagerDialog"));
        dialog.setWindowTitle(QObject::tr("Manage engines"));
        dialog.setMinimumSize(780, 520);
        dialog.resize(860, 620);
        auto* layout = new QVBoxLayout(&dialog);
        auto* title = new QLabel(QObject::tr("Your chess engines"), &dialog);
        title->setObjectName(QStringLiteral("newGameTitle"));
        auto* intro = new QLabel(tr("Add a local UCI engine or choose a project from the engine catalog."), &dialog);
        intro->setWordWrap(true);
        layout->addWidget(title);
        layout->addWidget(intro);
        auto* catalog = new QComboBox(&dialog);
        catalog->setObjectName(QStringLiteral("engineCatalogChoice"));
        for (const auto& entry : zelyrachess::engine::engineCatalog) catalog->addItem(QString::fromLatin1(entry.name));
        auto* about = new QLabel(&dialog);
        about->setTextFormat(Qt::RichText);
        about->setOpenExternalLinks(true);
        about->setWordWrap(true);
        layout->addWidget(catalog);
        layout->addWidget(about);
        auto* list = new QListWidget(&dialog);
        list->setObjectName(QStringLiteral("installedEngineList"));
        layout->addWidget(list, 1);
        auto* status = new QLabel(&dialog);
        status->setObjectName(QStringLiteral("engineInstallStatus"));
        status->setWordWrap(true);
        layout->addWidget(status);
        auto* controls = new QGridLayout;
        controls->setHorizontalSpacing(8);
        controls->setVerticalSpacing(8);
        auto* addEngine = new QPushButton(QObject::tr("Add engine from file…"), &dialog);
        addEngine->setObjectName(QStringLiteral("addEngineFromFileButton"));
        auto* install = new QPushButton(tr("Install or update…"), &dialog);
        auto* uninstall = new QPushButton(tr("Remove system package…"), &dialog);
        install->setObjectName(QStringLiteral("installCatalogEngineButton"));
        uninstall->setObjectName(QStringLiteral("removeCatalogEnginePackage"));
        auto* probe = new QPushButton(tr("Test selected engine"), &dialog);
        auto* use = new QPushButton(tr("Add selected to analysis"), &dialog);
        auto* forget = new QPushButton(tr("Remove saved profile"), &dialog);
        probe->setObjectName(QStringLiteral("testEngineProfile"));
        use->setObjectName(QStringLiteral("useSelectedEngineProfile"));
        forget->setObjectName(QStringLiteral("removeSavedEngineProfile"));
        for (auto* btn : {addEngine, probe, use, forget, install, uninstall}) {
            btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            btn->setMinimumHeight(34);
        }
        controls->addWidget(addEngine, 0, 0);
        controls->addWidget(probe, 0, 1);
        controls->addWidget(use, 0, 2);
        controls->addWidget(forget, 1, 0);
        controls->addWidget(install, 1, 1);
        controls->addWidget(uninstall, 1, 2);
        layout->addLayout(controls);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
        layout->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);

        const QPointer<QListWidget> listGuard(list);
        const auto refresh = [this, listGuard] {
            if (!listGuard) return;
            auto* list = listGuard.data();
            const auto prior = list->currentItem() ? list->currentItem()->data(Qt::UserRole).toString() : QString{};
            list->clear();
            const auto checked = settings_ ? settings_->value(QStringLiteral("engine/smokeTests_v1")).toMap() : QVariantMap{};
            for (const auto& profile : availableEngineProfiles()) {
                auto* item = new QListWidgetItem(QStringLiteral("%1\n%2").arg(profile.name, profile.program), list);
                item->setData(Qt::UserRole, profile.program);
                item->setData(Qt::UserRole + 1, profile.arguments);
                item->setData(Qt::UserRole + 2, profile.name);
                if (profile.program == prior) list->setCurrentItem(item);
                auto details = profile.program + (profile.arguments.isEmpty()
                    ? QString{} : QStringLiteral("\n") + profile.arguments.join(QLatin1Char(' ')));
                const auto health = checked.value(profile.program).toMap();
                if (health.value(QStringLiteral("arguments")).toStringList() == profile.arguments) {
                    const auto date = health.value(QStringLiteral("date")).toDateTime();
                    if (date.isValid()) details += QStringLiteral("\n") + tr("UCI test: %1, %2")
                        .arg(health.value(QStringLiteral("identity")).toString(), QLocale().toString(date.toLocalTime(), QLocale::ShortFormat));
                }
                item->setToolTip(details);
            }
            if (list->count() == 0) list->addItem(QObject::tr("No engines found yet. Add a UCI-compatible engine to get started."));
            if (!list->currentItem()) list->setCurrentRow(0);
        };
        refresh();
        const auto canManagePackage = [](const auto& entry) {
            return *entry.aptPackage && QFileInfo(QStringLiteral("/usr/bin/pkexec")).isExecutable() &&
                QFileInfo(QStringLiteral("/usr/bin/apt-get")).isExecutable();
        };
        const auto updateCatalog = [this, catalog, about, install, uninstall, canManagePackage] {
            const auto& entry = zelyrachess::engine::engineCatalog.at(static_cast<std::size_t>(catalog->currentIndex()));
            about->setText(tr("%1<br>License: %2 · <a href=\"%3\">Official project</a>")
                .arg(tr(entry.description).toHtmlEscaped(), QString::fromLatin1(entry.license), QString::fromLatin1(entry.projectUrl)));
            install->setEnabled(!engineInstallerProcess_ && (settings_ || canManagePackage(entry)));
            uninstall->setEnabled(!engineInstallerProcess_ && canManagePackage(entry));
        };
        QObject::connect(catalog, &QComboBox::currentIndexChanged, &dialog, updateCatalog);
        updateCatalog();

        const auto selectedProfile = [list]() -> std::optional<zelyrachess::engine::EngineProfile> {
            const auto* item = list->currentItem();
            if (!item || item->data(Qt::UserRole).toString().isEmpty()) return std::nullopt;
            return zelyrachess::engine::EngineProfile{item->data(Qt::UserRole + 2).toString(),
                item->data(Qt::UserRole).toString(), item->data(Qt::UserRole + 1).toStringList(), false};
        };
        const auto updateSelection = [this, probe, use, forget, selectedProfile] {
            const auto profile = selectedProfile();
            const bool executable = profile && QFileInfo(profile->program).isExecutable();
            probe->setEnabled(executable);
            use->setEnabled(executable && analysisManager_.engineCount() < 8);
            const auto saved = settings_ ? zelyrachess::engine::loadSavedProfiles(*settings_)
                                         : QVector<zelyrachess::engine::EngineProfile>{};
            forget->setEnabled(profile && std::ranges::any_of(saved, [&](const auto& entry) {
                return entry.name == profile->name && entry.program == profile->program && entry.arguments == profile->arguments;
            }));
        };
        QObject::connect(list, &QListWidget::currentItemChanged, &dialog, updateSelection);
        updateSelection();
        QObject::connect(use, &QPushButton::clicked, &dialog, [this, &dialog, selectedProfile] {
            if (const auto profile = selectedProfile()) {
                addAnalysisEngine({profile->program, profile->arguments, profile->name});
                dialog.accept();
            }
        });
        QObject::connect(forget, &QPushButton::clicked, &dialog, [this, selectedProfile, refresh] {
            const auto profile = selectedProfile();
            if (!settings_ || !profile) return;
            auto saved = zelyrachess::engine::loadSavedProfiles(*settings_);
            saved.removeIf([&](const auto& entry) {
                return entry.name == profile->name && entry.program == profile->program && entry.arguments == profile->arguments;
            });
            zelyrachess::engine::saveProfiles(*settings_, saved);
            refresh();
        });
        auto* check = new zelyrachess::engine::UciProcess(&dialog);
        auto* deadline = new QTimer(&dialog);
        deadline->setSingleShot(true);
        const auto testPosition = *zelyrachess::chess::Position::fromValidatedFen(zelyrachess::game::standardStartFen);
        const auto finishProbe = [check, deadline, status, list, updateSelection](const QString& result) {
            deadline->stop();
            status->setText(result);
            check->shutdown();
            list->setEnabled(true);
            updateSelection();
        };
        QObject::connect(deadline, &QTimer::timeout, &dialog, [finishProbe] {
            finishProbe(tr("Engine test timed out."));
        });
        QObject::connect(check, &zelyrachess::engine::UciProcess::stateChanged, &dialog,
            [check, deadline, testPosition, finishProbe](auto state) {
            using State = zelyrachess::engine::UciProcess::State;
            if (!deadline->isActive()) return;
            if (state == State::Failed) {
                finishProbe(tr("Engine test failed: %1").arg(check->errorString()));
            } else if (state == State::Ready) {
                const auto options = check->options();
                if (options.contains(QStringLiteral("Threads")))
                    (void)check->setOption(QStringLiteral("Threads"), QStringLiteral("1"));
                if (!check->sendPosition(QString::fromStdString(testPosition.toFen())) || !check->goDepth(2))
                    finishProbe(tr("The engine could not search the test position."));
            }
        });
        QObject::connect(check, &zelyrachess::engine::UciProcess::bestMoveReceived, &dialog,
            [this, check, deadline, testPosition, selectedProfile, finishProbe](const QString& move, const QString&) {
            if (!deadline->isActive()) return;
            if (!zelyrachess::notation::parseUci(testPosition, move.toStdString())) {
                finishProbe(tr("The engine returned an illegal move in the test."));
                return;
            }
            if (settings_) {
                auto tests = settings_->value(QStringLiteral("engine/smokeTests_v1")).toMap();
                if (const auto profile = selectedProfile()) {
                    tests.insert(profile->program, QVariantMap{
                        {QStringLiteral("date"), QDateTime::currentDateTimeUtc()},
                        {QStringLiteral("arguments"), profile->arguments},
                        {QStringLiteral("identity"), check->engineName()}});
                }
                settings_->setValue(QStringLiteral("engine/smokeTests_v1"), tests);
            }
            finishProbe(tr("%1 returned legal move %2.").arg(check->engineName(), move));
        });
        QObject::connect(probe, &QPushButton::clicked, &dialog, [probe, check, deadline, status, list, selectedProfile] {
            if (check->state() != zelyrachess::engine::UciProcess::State::Stopped) return;
            const auto profile = selectedProfile();
            if (!profile) return;
            probe->setEnabled(false);
            list->setEnabled(false);
            status->setText(tr("Checking UCI handshake and a legal move…"));
            deadline->start(10000);
            if (!check->start(profile->program, profile->arguments)) {
                deadline->stop();
                status->setText(tr("Could not start the selected engine."));
                probe->setEnabled(true);
                list->setEnabled(true);
            }
        });
        QObject::connect(addEngine, &QPushButton::clicked, &dialog, [this, &dialog, refresh] {
            const auto program = QFileDialog::getOpenFileName(&dialog, QObject::tr("Choose UCI engine"));
            if (program.isEmpty()) return;
            bool argsAccepted = false;
            const auto argsText = QInputDialog::getText(&dialog, QObject::tr("Engine arguments"),
                QObject::tr("Optional command-line arguments:"), QLineEdit::Normal, QString(), &argsAccepted);
            if (!argsAccepted) return;
            bool nameAccepted = false;
            const auto name = QInputDialog::getText(&dialog, QObject::tr("Save engine profile"),
                QObject::tr("Profile name:"), QLineEdit::Normal, QFileInfo(program).completeBaseName(), &nameAccepted);
            if (!nameAccepted) return;
            if (settings_) {
                auto profiles = zelyrachess::engine::loadSavedProfiles(*settings_);
                profiles.erase(std::remove_if(profiles.begin(), profiles.end(), [&](const auto& profile) {
                    return profile.name.compare(name.trimmed(), Qt::CaseInsensitive) == 0;
                }), profiles.end());
                if (profiles.size() < 64)
                    profiles.push_back({name.trimmed().isEmpty() ? QFileInfo(program).completeBaseName() : name.trimmed(),
                                        QFileInfo(program).canonicalFilePath().isEmpty() ? QFileInfo(program).absoluteFilePath()
                                                                                         : QFileInfo(program).canonicalFilePath(),
                                        QProcess::splitCommand(argsText), false});
                zelyrachess::engine::saveProfiles(*settings_, profiles);
            }
            refresh();
        });
        const auto managePackage = [this, &dialog, catalog, status, refresh, updateCatalog](bool remove) {
            if (engineInstallerProcess_) return;
            const auto& entry = zelyrachess::engine::engineCatalog.at(static_cast<std::size_t>(catalog->currentIndex()));
            const auto package = QString::fromLatin1(entry.aptPackage);
            if (package.isEmpty()) return;
            const auto operation = remove ? QStringLiteral("remove") : QStringLiteral("install");
            auto* preview = new QProcess(&dialog);
            engineInstallerProcess_ = preview;
            updateCatalog();
            status->setText(tr("Checking the package manager plan…"));
            const auto complete = [this, &dialog, preview, status, package, operation, remove, refresh, updateCatalog]
                (int exitCode, QProcess::ExitStatus exitStatus) {
                if (engineInstallerProcess_ != preview) return;
                engineInstallerProcess_ = nullptr;
                const auto plan = QString::fromLocal8Bit(preview->readAllStandardOutput()).trimmed();
                const auto errors = QString::fromLocal8Bit(preview->readAllStandardError()).trimmed();
                preview->deleteLater();
                updateCatalog();
                if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                    status->setText(tr("Package manager preview failed: %1").arg(errors.left(4000)));
                    return;
                }
                QMessageBox confirm(QMessageBox::Question, remove ? tr("Remove system package?") : tr("Install engine package?"),
                    {}, QMessageBox::Yes | QMessageBox::Cancel, &dialog);
                confirm.setTextFormat(Qt::PlainText);
                confirm.setText(tr("Package %1 · Source: your configured authenticated APT repositories.").arg(package));
                confirm.setDetailedText(plan);
                confirm.setDefaultButton(QMessageBox::Cancel);
                if (confirm.exec() != QMessageBox::Yes) {
                    status->setText(tr("Package manager change cancelled."));
                    return;
                }
                auto* installer = new QProcess(this);
                engineInstallerProcess_ = installer;
                updateCatalog();
                status->setText(tr("Waiting for the system package manager…"));
                const QPointer<QLabel> statusGuard(status);
                const auto finish = [this, installer, statusGuard, refresh, updateCatalog](QString error) {
                    if (engineInstallerProcess_ != installer) return;
                    engineInstallerProcess_ = nullptr;
                    installer->deleteLater();
                    if (!statusGuard) return;
                    refresh();
                    updateCatalog();
                    statusGuard->setText(error.isEmpty() ? tr("Package manager change completed.") : error);
                };
                connect(installer, &QProcess::finished, this, [installer, finish](int code, QProcess::ExitStatus result) {
                    finish(code == 0 && result == QProcess::NormalExit ? QString{} :
                        tr("Package manager change failed: %1").arg(QString::fromLocal8Bit(installer->readAllStandardError()).left(4000)));
                });
                connect(installer, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError) {
                    finish(tr("Could not start the system package manager."));
                });
                QStringList args{QStringLiteral("/usr/bin/apt-get"), QStringLiteral("--no-allow-unauthenticated"),
                    QStringLiteral("--yes")};
                if (!remove) args.append(QStringLiteral("--no-remove"));
                args.append({operation, package});
                installer->start(QStringLiteral("/usr/bin/pkexec"), args);
            };
            connect(preview, &QProcess::finished, &dialog, complete);
            connect(preview, &QProcess::errorOccurred, &dialog, [complete](QProcess::ProcessError) {
                complete(-1, QProcess::CrashExit);
            });
            connect(preview, &QObject::destroyed, this, [this, preview] {
                if (engineInstallerProcess_ == preview) engineInstallerProcess_ = nullptr;
            });
            preview->start(QStringLiteral("/usr/bin/apt-get"), {QStringLiteral("--simulate"), operation, package});
        };
        QObject::connect(install, &QPushButton::clicked, &dialog,
            [this, &dialog, catalog, status, refresh, managePackage, canManagePackage] {
                const auto& entry = zelyrachess::engine::engineCatalog.at(static_cast<std::size_t>(catalog->currentIndex()));
                if (canManagePackage(entry)) { managePackage(false); return; }
                if (!settings_) return;
                zelyrachess::ui::EngineInstallDialog installer(entry, &dialog);
                if (installer.exec() != QDialog::Accepted) return;
                auto profile = installer.profile();
                auto saved = zelyrachess::engine::loadSavedProfiles(*settings_);
                saved.removeIf([&](const auto& existing) { return existing.name == profile.name; });
                if (saved.size() >= 64) {
                    status->setText(tr("Remove a saved profile before adding another engine."));
                    return;
                }
                saved.push_back(std::move(profile));
                zelyrachess::engine::saveProfiles(*settings_, saved);
                refresh();
                status->setText(tr("Engine profile saved. Use the UCI test to check this installation."));
            });
        QObject::connect(uninstall, &QPushButton::clicked, &dialog, [managePackage] { managePackage(true); });
        dialog.exec();
    }
    void applyTimeControlPreset(int index) {
        using namespace std::chrono_literals;
        selectedTimeControlPreset_ = std::clamp(index, 0, 6);
        switch (selectedTimeControlPreset_) {
        case 1: selectedTimeControl_ = {zelyrachess::game::ClockRule::Fischer, 3min, 2s}; break;
        case 2: selectedTimeControl_ = {zelyrachess::game::ClockRule::Fischer, 5min, 3s}; break;
        case 3: selectedTimeControl_ = {zelyrachess::game::ClockRule::Fischer, 10min}; break;
        case 4: selectedTimeControl_ = {zelyrachess::game::ClockRule::Classical, 90min, 0ms, 0ms, 40, 30min}; break;
        case 5: selectedTimeControl_ = {zelyrachess::game::ClockRule::Bronstein, 5min, 0ms, 2s}; break;
        case 6: selectedTimeControl_ = {zelyrachess::game::ClockRule::Fischer, 15min, 10s}; break;
        default: selectedTimeControl_ = {}; break;
        }
    }
    void chooseTimeControl() {
        const auto choices = timeControlChoices();
        bool accepted = false;
        const auto choice = QInputDialog::getItem(this, QWidget::tr("Time control"), QWidget::tr("Choose a time control for the next game:"),
            choices, selectedTimeControlPreset_, false, &accepted);
        if (!accepted) return;
        const auto index = choices.indexOf(choice);
        applyTimeControlPreset(index);
        if (settings_) settings_->setValue("game/time_control_preset_v1", index);
        if (selectedTimeControl_.enabled())
            statusBar()->showMessage(QWidget::tr("Time control selected for the next game."), 5000);
        else statusBar()->showMessage(QWidget::tr("Clock disabled for the next game."), 5000);
    }
    void resetClock(char firstSide) {
        gamePaused_ = false;
        clock_ = zelyrachess::game::GameClock(selectedTimeControl_);
        const auto now = clockNow();
        clock_.reset(firstSide, now);
        if (board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) clock_.stop(now);
        clockNodeId_ = board_->game().currentNodeId();
        clockHistory_.clear();
        clockHistory_.emplace(clockNodeId_, clock_.snapshot());
        clockResult_.clear();
        clockPgnOutcome_.reset();
        clockPgnOutcomeNodeId_.reset();
        updateClockTimer();
        updateClockDisplay();
    }
    void updateClockTimer() {
        if (!clock_.snapshot().running) clockTimer_.stop();
        else if (!clockTimer_.isActive()) clockTimer_.start();
    }
    void toggleGamePause() {
        if (!clockResult_.isEmpty() || pendingEngineMatchStart_ || pendingNewGameSetup_ ||
            board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) return;
        const auto now = clockNow();
        if (const auto flagged = clock_.flaggedSide(now)) {
            expireClock(*flagged);
            return;
        }
        gamePaused_ = !gamePaused_;
        if (gamePaused_) {
            clearPendingPremove();
            board_->setPremoveInputEnabled(false, humanSide_);
            clock_.stop(now);
            engineMatchTurnTimer_.stop();
            if (mode_ == Mode::Engine) {
                activeAnalysisGeneration_ = 0;
                if (engine_.isSearching()) (void)engine_.stopSearch();
            } else if (mode_ == Mode::EngineMatch) engineMatch_.stop();
            statusBar()->showMessage(QWidget::tr("Game paused."));
        } else {
            statusBar()->showMessage(board_->statusText());
            if (mode_ == Mode::EngineMatch) startEngineMatchTurn();
            else if (mode_ == Mode::Engine && board_->game().position().sideToMove() != humanSide_) {
                board_->setPremoveInputEnabled(true, humanSide_);
                startEngineTurn();
            } else clock_.resume(now);
        }
        board_->setEnabled(!gamePaused_ && mode_ != Mode::EngineMatch);
        syncDualViewFromActiveBoard();
        updateModeLabel();
        updateClockTimer();
        updateClockDisplay();
        updateActions();
    }
    struct TabClockState {
        zelyrachess::game::TimeControl control;
        zelyrachess::game::ClockSnapshot snapshot;
        std::unordered_map<std::size_t, zelyrachess::game::ClockSnapshot> history;
        std::size_t nodeId = 0;
        QString result;
        bool resumeOnActivation = false;
        std::optional<zelyrachess::game::Outcome> pgnOutcome;
        std::optional<std::size_t> pgnOutcomeNodeId;
        bool paused = false;
    };
    void rememberClockForTab(Board* tab, bool resumeOnActivation) {
        if (!tab) return;
        tabClocks_[tab] = {clock_.control(), clock_.snapshot(), std::move(clockHistory_), clockNodeId_, clockResult_,
                           resumeOnActivation, clockPgnOutcome_, clockPgnOutcomeNodeId_, gamePaused_};
    }
    void pauseClockForTabSwitch(Board* tab) {
        if (const auto flagged = clock_.flaggedSide(clockNow())) expireClock(*flagged);
        const bool shouldResume = clock_.snapshot().running && clockResult_.isEmpty();
        if (clock_.snapshot().running) clock_.stop(clockNow());
        clockTimer_.stop();
        rememberClockForTab(tab, shouldResume);
    }
    void activateClockForTab(Board* tab) {
        const auto it = tabClocks_.find(tab);
        if (it == tabClocks_.end()) {
            resetClock(board_->game().position().sideToMove());
            board_->setEnabled(board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing);
            return;
        }
        clock_ = zelyrachess::game::GameClock(it->second.control);
        clock_.restore(it->second.snapshot, clockNow());
        gamePaused_ = it->second.paused;
        if (!gamePaused_ && it->second.resumeOnActivation && it->second.result.isEmpty()) clock_.resume(clockNow());
        clockHistory_ = std::move(it->second.history);
        clockNodeId_ = it->second.nodeId;
        clockResult_ = it->second.result;
        clockPgnOutcome_ = it->second.pgnOutcome;
        clockPgnOutcomeNodeId_ = it->second.pgnOutcomeNodeId;
        tabClocks_.erase(it);
        board_->setEnabled(!gamePaused_ && clockResult_.isEmpty() &&
            board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing);
        updateClockTimer();
        updateClockDisplay();
    }
    void syncClockToGame(bool movePlayed) {
        if (!clock_.control().enabled()) return;
        const auto nodeId = board_->game().currentNodeId();
        const auto now = clockNow();
        const bool ongoing = board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing;
        if (movePlayed) {
            const char mover = board_->game().position().sideToMove() == 'w' ? 'b' : 'w';
            (void)clock_.completeMove(mover, movePlayedAt_);
            if (clockHistory_.contains(nodeId)) {
                // Replaying a move changes the times inherited by its descendants.
                auto descendants = board_->game().childrenOf(nodeId);
                while (!descendants.empty()) {
                    const auto child = descendants.back();
                    descendants.pop_back();
                    clockHistory_.erase(child);
                    const auto children = board_->game().childrenOf(child);
                    descendants.insert(descendants.end(), children.begin(), children.end());
                }
            }
            clockHistory_[nodeId] = clock_.snapshot();
        } else if (nodeId != clockNodeId_) {
            auto snapshot = clockHistory_.find(nodeId);
            for (auto parent = board_->game().parentOf(nodeId); snapshot == clockHistory_.end() && parent;
                 parent = board_->game().parentOf(*parent)) {
                snapshot = clockHistory_.find(*parent);
            }
            const char side = board_->game().position().sideToMove();
            if (snapshot == clockHistory_.end()) clock_.reset(side, now);
            else {
                auto state = snapshot->second;
                if (snapshot->first != nodeId) {
                    state.activeSide = side;
                    state.delayLeft = clock_.control().delay;
                }
                state.running = ongoing && !gamePaused_;
                clock_.restore(state, now);
            }
        } else if (ongoing && !gamePaused_ && !clock_.snapshot().running && mode_ != Mode::EngineMatch) {
            // Undoing a draw claim can reopen the same node.
            clock_.resume(now);
        }
        clockNodeId_ = nodeId;
        if (gamePaused_ || !ongoing) clock_.stop(now);
        updateClockTimer();
        updateClockDisplay();
    }
    static QString formatClock(std::chrono::milliseconds remaining) {
        const auto milliseconds = std::max<std::int64_t>(0, remaining.count());
        const auto seconds = milliseconds == 0 ? 0 : (milliseconds + 999) / 1000;
        const auto hours = seconds / 3600;
        const auto minutes = (seconds / 60) % 60;
        const auto secs = seconds % 60;
        return hours > 0 ? QStringLiteral("%1:%2:%3").arg(hours).arg(minutes, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0'))
                         : QStringLiteral("%1:%2").arg(seconds / 60, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0'));
    }
    void expireClock(char flaggedSide) {
        if (!clockResult_.isEmpty()) return;
        clearPendingPremove();
        clock_.stop(clockNow());
        clockTimer_.stop();
        const auto outcome = board_->game().status().outcome;
        clockResult_ = outcome == zelyrachess::game::Outcome::InsufficientMaterial || outcome == zelyrachess::game::Outcome::DeadPosition
            ? QWidget::tr("Draw on time: the opponent cannot mate")
            : QWidget::tr("%1 loses on time").arg(flaggedSide == 'w' ? QWidget::tr("White") : QWidget::tr("Black"));
        clockPgnOutcome_ = outcome == zelyrachess::game::Outcome::InsufficientMaterial || outcome == zelyrachess::game::Outcome::DeadPosition
            ? zelyrachess::game::Outcome::DrawAgreed
            : flaggedSide == 'w' ? zelyrachess::game::Outcome::WhiteResigned : zelyrachess::game::Outcome::BlackResigned;
        clockPgnOutcomeNodeId_ = board_->game().currentNodeId();
        const auto finalResult = clockResult_;
        QMessageBox dialog(QMessageBox::Information, QObject::tr("Time expired"), finalResult,
                           QMessageBox::NoButton, this);
        auto* endGame = dialog.addButton(QObject::tr("End game"), QMessageBox::AcceptRole);
        auto* continueWithoutClock = dialog.addButton(QObject::tr("Continue without clock"), QMessageBox::ActionRole);
        dialog.setDefaultButton(endGame);
        dialog.exec();
        if (dialog.clickedButton() == continueWithoutClock) {
            clock_ = zelyrachess::game::GameClock({});
            clock_.reset(board_->game().position().sideToMove(), clockNow());
            clockHistory_.clear();
            clockResult_.clear();
            clockPgnOutcome_.reset();
            clockPgnOutcomeNodeId_.reset();
            updateClockDisplay();
            board_->setEnabled(mode_ != Mode::EngineMatch &&
                board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing);
            syncDualViewFromActiveBoard();
            statusBar()->showMessage(QObject::tr("Continuing without a clock."), 6000);
            updateActions();
            if (mode_ == Mode::Engine && board_->game().position().sideToMove() != humanSide_ && !engine_.isSearching())
                QTimer::singleShot(0, this, [this] { startEngineTurn(); });
            if (mode_ == Mode::EngineMatch && !engineMatch_.active())
                QTimer::singleShot(0, this, [this] { scheduleEngineMatchTurn(); });
            return;
        }

        board_->setEnabled(false);
        syncDualViewFromActiveBoard();
        if (engine_.isSearching()) (void)engine_.stopSearch();
        if (mode_ == Mode::EngineMatch) engineMatch_.stop();
        statusBar()->showMessage(finalResult);
        saveCompletedGame(board_);
        updateActions();
        updateClockDisplay();
    }
    void offerDraw() {
        if (mode_ != Mode::Local || board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) return;
        if (QMessageBox::question(this,tr("Offer draw"),tr("Both players agree to end this game as a draw?"),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes) return;
        (void)board_->finishGame(zelyrachess::game::Outcome::DrawAgreed);
        board_->setEnabled(false); updateActions();
    }
    void resign() {
        if (board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing) return;
        const char side = mode_ == Mode::Engine ? humanSide_ : board_->game().position().sideToMove();
        const auto color = side == 'w' ? tr("White") : tr("Black");
        if (QMessageBox::question(this,tr("Resign"),tr("%1 resigns. End the game?").arg(color),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes) return;
        clearPendingPremove();
        (void)board_->finishGame(side == 'w' ? zelyrachess::game::Outcome::WhiteResigned : zelyrachess::game::Outcome::BlackResigned);
        board_->setEnabled(false);
        if (engine_.isSearching()) (void)engine_.stopSearch();
        mode_ = Mode::Local; updateModeLabel(); updateActions();
    }
    std::optional<QString> advertisedOption(const QString& wantedName, zelyrachess::engine::UciOption::Type type) const {
        for (auto it=engine_.options().cbegin();it!=engine_.options().cend();++it)
            if (it.key().compare(wantedName,Qt::CaseInsensitive)==0 && it->type==type) return it.key();
        return std::nullopt;
    }
    void updatePonderAvailability() {
        if (!ponderAction_) return;
        const auto option=advertisedOption(QStringLiteral("Ponder"),zelyrachess::engine::UciOption::Type::Check);
        const bool available=engine_.state()==zelyrachess::engine::UciProcess::State::Ready && option.has_value();
        ponderAction_->setEnabled(available && !engine_.isSearching());
        if (available && !engine_.isSearching()) {
            const auto key=engineOptionSettingKey(*option);
            const bool checked=settings_ ? settings_->value(key,engine_.options().value(*option).defaultValue==QStringLiteral("true")).toBool() : ponderAction_->isChecked();
            const QSignalBlocker blocker(ponderAction_); ponderAction_->setChecked(checked);
        }
        if (!available && ponderAction_->isChecked()) {
            const QSignalBlocker blocker(ponderAction_); ponderAction_->setChecked(false);
        }
    }
    void setPonderingEnabled(bool enabled) {
        const auto option=advertisedOption(QStringLiteral("Ponder"),zelyrachess::engine::UciOption::Type::Check);
        if (!option || engine_.state()!=zelyrachess::engine::UciProcess::State::Ready || engine_.isSearching()) {
            if (ponderAction_->isChecked()) { const QSignalBlocker blocker(ponderAction_); ponderAction_->setChecked(false); }
            return;
        }
        (void)engine_.setOption(*option,enabled?QStringLiteral("true"):QStringLiteral("false"));
        if (settings_) settings_->setValue(engineOptionSettingKey(*option),enabled?QStringLiteral("true"):QStringLiteral("false"));
    }
    void startPondering(zelyrachess::chess::Move predictedReply) {
        if (!ponderAction_->isChecked() || engine_.isSearching() ||
            engine_.state()!=zelyrachess::engine::UciProcess::State::Ready) return;
        auto future=board_->game().position().played(predictedReply);
        if (!future) return;
        auto position=board_->game().initialPosition();
        QStringList moves;
        const auto history=board_->game().allMoves();
        for (std::size_t i=0;i<board_->game().currentIndex();++i) {
            const auto encoded=zelyrachess::notation::formatUci(position,history[i]);
            const auto next=position.played(history[i]);
            if (!encoded || !next) { engineOutput_->appendPlainText(tr("Could not construct a ponder position.")); return; }
            moves.push_back(QString::fromStdString(*encoded)); position=*next;
        }
        const auto predicted=zelyrachess::notation::formatUci(board_->game().position(),predictedReply);
        if (!predicted) return;
        moves.push_back(QString::fromStdString(*predicted));
        if (!sendEnginePosition(QString::fromStdString(board_->game().initialPosition().toFen()), moves,
                               board_->game().position().isChess960())) return;
        engineAnalyzedPosition_=*future;
        activeEngineNodeId_ = board_->game().currentNodeId();
        bool started=false;
        if (clock_.control().enabled()) {
            const auto now=clockNow();
            auto white=clock_.remaining('w',now).count(), black=clock_.remaining('b',now).count();
            const auto increment=clock_.control().rule==zelyrachess::game::ClockRule::Fischer?clock_.control().increment.count():0;
            int movesToGo=0;
            if (clock_.control().rule==zelyrachess::game::ClockRule::Bronstein) {
                if (future->sideToMove()=='w') white+=clock_.control().delay.count(); else black+=clock_.control().delay.count();
            }
            if (clock_.control().rule==zelyrachess::game::ClockRule::Classical && clock_.control().movesPerPeriod>0) {
                const auto snapshot=clock_.snapshot();
                const auto count=future->sideToMove()=='w'?snapshot.whiteMovesInPeriod:snapshot.blackMovesInPeriod;
                movesToGo=static_cast<int>(clock_.control().movesPerPeriod-count);
            }
            started=engine_.goPonderClock(static_cast<int>(white),static_cast<int>(black),static_cast<int>(increment),static_cast<int>(increment),movesToGo);
        } else started=engine_.goPonderDepth(depth_->value());
        if (started) activeAnalysisGeneration_=engine_.searchGeneration();
        else engineAnalyzedPosition_=board_->game().position();
        updatePonderAvailability();
    }
    struct EngineStrengthCapabilities {
        bool hasLimitStrength = false;
        QString limitStrengthKey;
        bool hasElo = false;
        QString eloKey;
        int eloMin = 0;
        int eloMax = 0;
        bool hasSkill = false;
        QString skillKey;
        int skillMin = 0;
        int skillMax = 0;
        [[nodiscard]] bool supported() const { return hasLimitStrength || hasElo || hasSkill; }
    };
    [[nodiscard]] EngineStrengthCapabilities engineStrengthCapabilities() const {
        EngineStrengthCapabilities caps;
        for (auto it = engine_.options().cbegin(); it != engine_.options().cend(); ++it) {
            const auto folded = it.key().toCaseFolded();
            if (folded == QStringLiteral("uci_limitstrength") && it->type == zelyrachess::engine::UciOption::Type::Check) {
                caps.hasLimitStrength = true;
                caps.limitStrengthKey = it.key();
            } else if (folded == QStringLiteral("uci_elo") && it->type == zelyrachess::engine::UciOption::Type::Spin) {
                bool minOk = false, maxOk = false;
                const auto lo = it->minimum.toInt(&minOk);
                const auto hi = it->maximum.toInt(&maxOk);
                if (minOk && maxOk && lo <= hi) {
                    caps.hasElo = true;
                    caps.eloKey = it.key();
                    caps.eloMin = lo;
                    caps.eloMax = hi;
                }
            } else if (folded == QStringLiteral("skill level") && it->type == zelyrachess::engine::UciOption::Type::Spin) {
                bool minOk = false, maxOk = false;
                const auto lo = it->minimum.toInt(&minOk);
                const auto hi = it->maximum.toInt(&maxOk);
                if (minOk && maxOk && lo <= hi) {
                    caps.hasSkill = true;
                    caps.skillKey = it.key();
                    caps.skillMin = lo;
                    caps.skillMax = hi;
                }
            }
        }
        return caps;
    }
    QVector<QMap<QString,QString>> strengthValues() const {
        const auto caps = engineStrengthCapabilities();
        if (!caps.supported()) return {};
        QVector<QMap<QString,QString>> result(5);
        for (int level = 0; level <= 4; ++level) {
            if (caps.hasLimitStrength) {
                result[level].insert(caps.limitStrengthKey, level < 4 ? QStringLiteral("true") : QStringLiteral("false"));
            }
            if (caps.hasElo) {
                const int elo = caps.eloMin + (caps.eloMax - caps.eloMin) * level / 4;
                result[level].insert(caps.eloKey, QString::number(elo));
            }
            if (caps.hasSkill) {
                const int skill = caps.skillMin + (caps.skillMax - caps.skillMin) * level / 4;
                result[level].insert(caps.skillKey, QString::number(skill));
            }
        }
        return result;
    }
    QStringList strengthNames() const {
        return {tr("Beginner"),tr("Casual"),tr("Club"),tr("Strong"),tr("Full strength")};
    }
    [[nodiscard]] QString strengthSettingsHash() const {
        return QString::fromLatin1(QCryptographicHash::hash(engineProgram_.toUtf8(), QCryptographicHash::Sha256).toHex());
    }
    void chooseStrengthProfile() {
        const auto caps = engineStrengthCapabilities();
        const QString engineLabel = QFileInfo(engineProgram_).fileName().isEmpty()
            ? QObject::tr("Active engine")
            : QFileInfo(engineProgram_).fileName();

        QDialog dlg(this);
        dlg.setObjectName(QStringLiteral("playingStrengthDialog"));
        dlg.setWindowTitle(QObject::tr("Playing strength — %1").arg(engineLabel));
        dlg.setMinimumWidth(480);
        auto* root = new QVBoxLayout(&dlg);
        root->setSpacing(10);

        auto* scopeNote = new QLabel(
            QObject::tr("<b>Per-engine setting:</b> Strength options apply <b>only to %1</b>, not globally to all engines. "
                        "Not every UCI engine supports native strength limiting — engines without UCI_LimitStrength/UCI_Elo/Skill Level "
                        "automatically fall back to a search-depth limit in New Game.").arg(engineLabel.toHtmlEscaped()),
            &dlg);
        scopeNote->setWordWrap(true);
        scopeNote->setStyleSheet(QStringLiteral("padding: 8px 10px; border-radius: 6px; background: rgba(36, 122, 99, 0.12);"));
        root->addWidget(scopeNote);

        if (!caps.supported()) {
            auto* unsupported = new QLabel(
                QObject::tr("<b>%1</b> did not advertise <code>UCI_LimitStrength</code>, <code>UCI_Elo</code>, or <code>Skill Level</code>.<br>"
                            "Its playing strength cannot be changed natively here; use the strength slider in <b>New Game</b> to apply a search-depth limit instead.")
                    .arg(engineLabel.toHtmlEscaped()),
                &dlg);
            unsupported->setWordWrap(true);
            root->addWidget(unsupported);
            auto* closeBox = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
            QObject::connect(closeBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
            root->addWidget(closeBox);
            dlg.exec();
            return;
        }

        QStringList capList;
        if (caps.hasLimitStrength) capList << QStringLiteral("UCI_LimitStrength");
        if (caps.hasElo) capList << QStringLiteral("UCI_Elo (%1–%2)").arg(caps.eloMin).arg(caps.eloMax);
        if (caps.hasSkill) capList << QStringLiteral("Skill Level (%1–%2)").arg(caps.skillMin).arg(caps.skillMax);
        auto* capLabel = new QLabel(
            QObject::tr("Supported native UCI options for %1: %2").arg(engineLabel, capList.join(QStringLiteral(", "))),
            &dlg);
        capLabel->setWordWrap(true);
        root->addWidget(capLabel);

        const QString hash = strengthSettingsHash();
        const int savedLevel = settings_
            ? std::clamp(settings_->value(QStringLiteral("engine/strength_profile_v1/") + hash, 4).toInt(), 0, 4)
            : 4;
        const bool savedCustom = settings_
            ? settings_->value(QStringLiteral("engine/strength_custom_enabled_v1/") + hash, false).toBool()
            : false;
        const int savedElo = settings_ && caps.hasElo
            ? std::clamp(settings_->value(QStringLiteral("engine/strength_custom_elo_v1/") + hash,
                                          caps.eloMin + (caps.eloMax - caps.eloMin) * savedLevel / 4).toInt(),
                         caps.eloMin, caps.eloMax)
            : caps.eloMin;
        const int savedSkill = settings_ && caps.hasSkill
            ? std::clamp(settings_->value(QStringLiteral("engine/strength_custom_skill_v1/") + hash,
                                          caps.skillMin + (caps.skillMax - caps.skillMin) * savedLevel / 4).toInt(),
                         caps.skillMin, caps.skillMax)
            : caps.skillMin;

        auto* form = new QFormLayout();
        auto* presetCombo = new QComboBox(&dlg);
        presetCombo->setObjectName(QStringLiteral("strengthPresetCombo"));
        const auto names = strengthNames();
        for (int lvl = 0; lvl <= 4; ++lvl) {
            QString detail;
            if (lvl == 4) {
                detail = QObject::tr("unlimited");
            } else {
                QStringList parts;
                if (caps.hasElo) parts << QStringLiteral("~%1 Elo").arg(caps.eloMin + (caps.eloMax - caps.eloMin) * lvl / 4);
                if (caps.hasSkill) parts << QObject::tr("Skill %1").arg(caps.skillMin + (caps.skillMax - caps.skillMin) * lvl / 4);
                detail = parts.join(QStringLiteral(", "));
            }
            presetCombo->addItem(QStringLiteral("%1 (%2)").arg(names.at(lvl), detail), lvl);
        }
        presetCombo->setCurrentIndex(savedLevel);
        form->addRow(QObject::tr("Preset"), presetCombo);

        QCheckBox* customCheck = nullptr;
        QSlider* eloSlider = nullptr;
        QSpinBox* eloSpin = nullptr;
        QSpinBox* skillSpin = nullptr;
        if (caps.hasElo || caps.hasSkill) {
            customCheck = new QCheckBox(QObject::tr("Use custom target Elo / Skill Level"), &dlg);
            customCheck->setObjectName(QStringLiteral("strengthCustomCheck"));
            customCheck->setChecked(savedCustom);
            form->addRow(QString{}, customCheck);
        }
        if (caps.hasElo) {
            auto* eloRow = new QWidget(&dlg);
            auto* eloLayout = new QHBoxLayout(eloRow);
            eloLayout->setContentsMargins(0, 0, 0, 0);
            eloSlider = new QSlider(Qt::Horizontal, eloRow);
            eloSlider->setRange(caps.eloMin, caps.eloMax);
            eloSlider->setValue(savedElo);
            eloSpin = new QSpinBox(eloRow);
            eloSpin->setObjectName(QStringLiteral("strengthEloSpin"));
            eloSpin->setRange(caps.eloMin, caps.eloMax);
            eloSpin->setSuffix(QStringLiteral(" Elo"));
            eloSpin->setValue(savedElo);
            QObject::connect(eloSlider, &QSlider::valueChanged, eloSpin, &QSpinBox::setValue);
            QObject::connect(eloSpin, &QSpinBox::valueChanged, eloSlider, &QSlider::setValue);
            eloLayout->addWidget(eloSlider, 1);
            eloLayout->addWidget(eloSpin);
            form->addRow(QObject::tr("Target Elo"), eloRow);
        }
        if (caps.hasSkill) {
            skillSpin = new QSpinBox(&dlg);
            skillSpin->setObjectName(QStringLiteral("strengthSkillSpin"));
            skillSpin->setRange(caps.skillMin, caps.skillMax);
            skillSpin->setValue(savedSkill);
            form->addRow(QObject::tr("Skill Level"), skillSpin);
        }
        root->addLayout(form);

        auto syncEnabled = [&] {
            const bool custom = customCheck && customCheck->isChecked();
            presetCombo->setEnabled(!custom);
            if (eloSlider) eloSlider->setEnabled(custom);
            if (eloSpin) eloSpin->setEnabled(custom);
            if (skillSpin) skillSpin->setEnabled(custom);
        };
        if (customCheck) {
            QObject::connect(customCheck, &QCheckBox::toggled, &dlg, syncEnabled);
        }
        syncEnabled();

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        root->addWidget(buttons);

        if (dlg.exec() != QDialog::Accepted) return;

        const bool useCustom = customCheck && customCheck->isChecked();
        bool ok = true;
        if (useCustom) {
            ok = applyCustomStrength(
                eloSpin ? std::optional<int>(eloSpin->value()) : std::nullopt,
                skillSpin ? std::optional<int>(skillSpin->value()) : std::nullopt);
        } else {
            ok = applyStrengthProfile(presetCombo->currentIndex());
        }
        if (!ok) {
            QMessageBox::warning(this, tr("Playing strength"), tr("The engine rejected one or more strength settings."));
            return;
        }
        if (settings_) {
            settings_->setValue(QStringLiteral("engine/strength_profile_v1/") + hash, presetCombo->currentIndex());
            settings_->setValue(QStringLiteral("engine/strength_custom_enabled_v1/") + hash, useCustom);
            if (eloSpin) settings_->setValue(QStringLiteral("engine/strength_custom_elo_v1/") + hash, eloSpin->value());
            if (skillSpin) settings_->setValue(QStringLiteral("engine/strength_custom_skill_v1/") + hash, skillSpin->value());
        }
    }
    bool applyCustomStrength(std::optional<int> targetElo, std::optional<int> skillLevel) {
        const auto caps = engineStrengthCapabilities();
        if (!caps.supported()) return false;
        bool success = true;
        if (caps.hasLimitStrength) {
            if (!engine_.setOption(caps.limitStrengthKey, QStringLiteral("true"))) success = false;
        }
        if (caps.hasElo && targetElo) {
            const int clamped = std::clamp(*targetElo, caps.eloMin, caps.eloMax);
            if (!engine_.setOption(caps.eloKey, QString::number(clamped))) success = false;
        }
        if (caps.hasSkill && skillLevel) {
            const int clamped = std::clamp(*skillLevel, caps.skillMin, caps.skillMax);
            if (!engine_.setOption(caps.skillKey, QString::number(clamped))) success = false;
        }
        return success;
    }
    bool applyStrengthProfile(int level) {
        const auto values = strengthValues();
        if (level < 0 || level >= values.size()) return false;
        bool success = true;
        for (auto it = values[level].cbegin(); it != values[level].cend(); ++it) {
            if (!engine_.setOption(it.key(), it.value())) success = false;
        }
        return success;
    }
    void applySavedStrengthProfile() {
        if (!settings_ || engineProgram_.isEmpty()) return;
        const QString hash = strengthSettingsHash();
        if (settings_->value(QStringLiteral("engine/strength_custom_enabled_v1/") + hash, false).toBool()) {
            const auto caps = engineStrengthCapabilities();
            if (caps.supported()) {
                (void)applyCustomStrength(
                    caps.hasElo ? std::optional<int>(settings_->value(QStringLiteral("engine/strength_custom_elo_v1/") + hash, caps.eloMin).toInt()) : std::nullopt,
                    caps.hasSkill ? std::optional<int>(settings_->value(QStringLiteral("engine/strength_custom_skill_v1/") + hash, caps.skillMin).toInt()) : std::nullopt);
                return;
            }
        }
        const auto key = QStringLiteral("engine/strength_profile_v1/") + hash;
        if (settings_->contains(key)) (void)applyStrengthProfile(std::clamp(settings_->value(key).toInt(), 0, 4));
    }
    enum class ClockPlacement {
        StatusBar = 0,
        BoardRight = 1,
        BoardLeft = 2,
        BoardTop = 3,
        BoardBottom = 4
    };
    static ClockPlacement parseClockPlacement(const QString& key) {
        if (key == QStringLiteral("board_right")) return ClockPlacement::BoardRight;
        if (key == QStringLiteral("board_left")) return ClockPlacement::BoardLeft;
        if (key == QStringLiteral("board_top")) return ClockPlacement::BoardTop;
        if (key == QStringLiteral("board_bottom")) return ClockPlacement::BoardBottom;
        return ClockPlacement::StatusBar;
    }
    static QString clockPlacementKey(ClockPlacement placement) {
        switch (placement) {
            case ClockPlacement::BoardRight: return QStringLiteral("board_right");
            case ClockPlacement::BoardLeft: return QStringLiteral("board_left");
            case ClockPlacement::BoardTop: return QStringLiteral("board_top");
            case ClockPlacement::BoardBottom: return QStringLiteral("board_bottom");
            case ClockPlacement::StatusBar:
            default: return QStringLiteral("status_bar");
        }
    }
    static QString clockPlacementTitle(ClockPlacement placement) {
        switch (placement) {
            case ClockPlacement::BoardRight: return QObject::tr("Right of board (stacked)");
            case ClockPlacement::BoardLeft: return QObject::tr("Left of board (stacked)");
            case ClockPlacement::BoardTop: return QObject::tr("Above board (side by side)");
            case ClockPlacement::BoardBottom: return QObject::tr("Below board (side by side)");
            case ClockPlacement::StatusBar:
            default: return QObject::tr("Status bar (default)");
        }
    }
    ClockPlacement clockPlacementForGlobalPos(const QPoint& globalPos) const {
        if (statusBar() && statusBar()->isVisible()) {
            const QPoint sp = statusBar()->mapFromGlobal(globalPos);
            if (statusBar()->rect().contains(sp)) return ClockPlacement::StatusBar;
        }
        if (!boardClockArea_ || boardClockArea_->width() <= 0 || boardClockArea_->height() <= 0) {
            return clockPlacement_;
        }
        const QPoint p = boardClockArea_->mapFromGlobal(globalPos);
        const double w = std::max(1, boardClockArea_->width());
        const double h = std::max(1, boardClockArea_->height());
        const double leftFrac = p.x() / w;
        const double rightFrac = (w - p.x()) / w;
        const double topFrac = p.y() / h;
        const double bottomFrac = (h - p.y()) / h;
        const double best = std::min({leftFrac, rightFrac, topFrac, bottomFrac});
        if (best == leftFrac) return ClockPlacement::BoardLeft;
        if (best == rightFrac) return ClockPlacement::BoardRight;
        if (best == topFrac) return ClockPlacement::BoardTop;
        return ClockPlacement::BoardBottom;
    }
    void setClockPlacement(ClockPlacement placement, bool notifyUser = false) {
        clockPlacement_ = placement;
        if (settings_) settings_->setValue(QStringLiteral("ui/clockPlacement_v1"), clockPlacementKey(clockPlacement_));
        applyClockPlacement();
        if (notifyUser) {
            if (clock_.control().enabled()) {
                statusBar()->showMessage(clockPlacementTitle(clockPlacement_), 2000);
            } else {
                statusBar()->showMessage(
                    QObject::tr("Chess clock position set to: %1 (shown during timed games)").arg(clockPlacementTitle(clockPlacement_)),
                    3500);
            }
        }
    }
    void applyClockPlacement() {
        if (!whiteClockLabel_ || !blackClockLabel_ || !statusClockContainer_ || !statusClockLayout_ ||
            !boardClockPanel_ || !boardClockLayout_ || !boardClockGrid_) return;
        const bool clockEnabled = clock_.control().enabled();

        statusClockLayout_->removeWidget(whiteClockLabel_);
        statusClockLayout_->removeWidget(blackClockLabel_);
        boardClockLayout_->removeWidget(whiteClockLabel_);
        boardClockLayout_->removeWidget(blackClockLabel_);
        boardClockGrid_->removeWidget(boardClockPanel_);

        if (clockPlacement_ == ClockPlacement::StatusBar) {
            const QString statusStyle = QStringLiteral(
                "QLabel { padding: 5px 9px; border: 1px solid palette(mid); border-radius: 9px; "
                "font-size: 11pt; font-weight: 700; } "
                "QLabel[clockActive=\"true\"] { border: 2px solid palette(highlight); background: palette(alternate-base); }");
            for (auto* lbl : {whiteClockLabel_, blackClockLabel_}) {
                lbl->setMinimumWidth(118);
                lbl->setStyleSheet(statusStyle);
                lbl->setParent(statusClockContainer_);
            }
            statusClockLayout_->addWidget(whiteClockLabel_);
            statusClockLayout_->addWidget(blackClockLabel_);
            boardClockPanel_->hide();
            statusClockContainer_->setVisible(clockEnabled);
        } else {
            statusClockContainer_->hide();
            const QString boardStyle = QStringLiteral(
                "QLabel { padding: 10px 14px; border: 1px solid palette(mid); border-radius: 10px; "
                "font-size: 13pt; font-weight: 800; } "
                "QLabel[clockActive=\"true\"] { border: 2px solid palette(highlight); background: palette(alternate-base); }");
            for (auto* lbl : {whiteClockLabel_, blackClockLabel_}) {
                lbl->setMinimumWidth(148);
                lbl->setStyleSheet(boardStyle);
                lbl->setParent(boardClockPanel_);
            }
            const bool stacked = (clockPlacement_ == ClockPlacement::BoardRight || clockPlacement_ == ClockPlacement::BoardLeft);
            boardClockLayout_->setDirection(stacked ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
            if (clockDragGrip_) clockDragGrip_->setText(stacked ? QStringLiteral("⋮⋮") : QStringLiteral("⋮"));
            boardClockLayout_->addWidget(whiteClockLabel_);
            boardClockLayout_->addWidget(blackClockLabel_);
            switch (clockPlacement_) {
                case ClockPlacement::BoardRight:
                    boardClockGrid_->addWidget(boardClockPanel_, 1, 2, 1, 1, Qt::AlignVCenter);
                    break;
                case ClockPlacement::BoardLeft:
                    boardClockGrid_->addWidget(boardClockPanel_, 1, 0, 1, 1, Qt::AlignVCenter);
                    break;
                case ClockPlacement::BoardTop:
                    boardClockGrid_->addWidget(boardClockPanel_, 0, 0, 1, 3, Qt::AlignHCenter);
                    break;
                case ClockPlacement::BoardBottom:
                    boardClockGrid_->addWidget(boardClockPanel_, 2, 0, 1, 3, Qt::AlignHCenter);
                    break;
                case ClockPlacement::StatusBar:
                    break;
            }
            boardClockPanel_->setVisible(clockEnabled);
        }

        whiteClockLabel_->setVisible(clockEnabled);
        blackClockLabel_->setVisible(clockEnabled);
        auto syncCheck = [](QAction* act, bool checked) {
            if (!act) return;
            const QSignalBlocker blocker(act);
            act->setChecked(checked);
        };
        syncCheck(clockPlacementStatusAction_, clockPlacement_ == ClockPlacement::StatusBar);
        syncCheck(clockPlacementRightAction_, clockPlacement_ == ClockPlacement::BoardRight);
        syncCheck(clockPlacementLeftAction_, clockPlacement_ == ClockPlacement::BoardLeft);
        syncCheck(clockPlacementTopAction_, clockPlacement_ == ClockPlacement::BoardTop);
        syncCheck(clockPlacementBottomAction_, clockPlacement_ == ClockPlacement::BoardBottom);
        if (dualViewActive_ && !dualViewDetached_) scheduleDualViewGeometrySync(true);
    }
    void updateClockDisplay() {
        if (!whiteClockLabel_ || !blackClockLabel_) return;
        const bool visible = clock_.control().enabled();
        if (statusClockContainer_) statusClockContainer_->setVisible(visible && clockPlacement_ == ClockPlacement::StatusBar);
        if (boardClockPanel_) boardClockPanel_->setVisible(visible && clockPlacement_ != ClockPlacement::StatusBar);
        whiteClockLabel_->setVisible(visible);
        blackClockLabel_->setVisible(visible);
        if (!visible) return;
        const auto now = clockNow();
        const auto snapshot = clock_.snapshot();
        whiteClockLabel_->setText(QWidget::tr("White: %1").arg(formatClock(clock_.remaining('w', now))));
        blackClockLabel_->setText(QWidget::tr("Black: %1").arg(formatClock(clock_.remaining('b', now))));
        whiteClockLabel_->setToolTip(tr("White remaining: %1 · spent: %2")
            .arg(formatClock(clock_.remaining('w', now)), formatClock(clock_.elapsedTotal('w', now))));
        blackClockLabel_->setToolTip(tr("Black remaining: %1 · spent: %2")
            .arg(formatClock(clock_.remaining('b', now)), formatClock(clock_.elapsedTotal('b', now))));
        const auto setActive = [snapshot](QLabel* label, char side) {
            const bool active = snapshot.running && snapshot.activeSide == side;
            if (label->property("clockActive").toBool() == active) return;
            label->setProperty("clockActive", active);
            label->style()->unpolish(label);
            label->style()->polish(label);
            label->update();
        };
        setActive(whiteClockLabel_, 'w');
        setActive(blackClockLabel_, 'b');
        if (clock_.snapshot().running) {
            if (const auto flagged = clock_.flaggedSide(now)) expireClock(*flagged);
        }
    }
    void updateModeLabel() {
        if (!modeLabel_) return;
        const bool showingMatchPace = mode_ == Mode::EngineMatch;
        if (engineMatchPaceLabel_) engineMatchPaceLabel_->setVisible(showingMatchPace);
        if (engineMatchPace_) engineMatchPace_->setVisible(showingMatchPace);
        if (mode_ == Mode::Engine)
            modeLabel_->setText(QObject::tr("vs. %1 — %2").arg(QFileInfo(engineProgram_).fileName(), humanSide_ == 'w' ? QObject::tr("You are White") : QObject::tr("You are Black")));
        else if (mode_ == Mode::EngineMatch)
            modeLabel_->setText(QObject::tr("%1 vs. %2").arg(QFileInfo(engineMatchWhiteProgram_).fileName(), QFileInfo(engineMatchBlackProgram_).fileName()));
        else modeLabel_->setText(QObject::tr("Local game"));
        if (gamePaused_) modeLabel_->setText(QWidget::tr("%1 — paused").arg(modeLabel_->text()));
    }
    static std::vector<zelyrachess::chess::Move> mainLineMoves(const zelyrachess::game::Game& game) {
        std::vector<zelyrachess::chess::Move> moves;
        auto children = game.childrenOf(0);
        if (children.empty()) return moves;
        auto node = children.front();
        while (const auto move = game.moveAt(node)) {
            moves.push_back(*move);
            const auto next = game.childrenOf(node);
            if (next.empty()) break;
            node = next.front();
        }
        return moves;
    }
    static std::optional<zelyrachess::opening::OpeningMatch> classifyOpening(
        const zelyrachess::chess::Position& initial,
        std::span<const zelyrachess::chess::Move> moves) {
        const auto standard = zelyrachess::chess::Position::fromFen(
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        if (!standard || initial.toFen() != standard->toFen()) return std::nullopt;
        const auto catalog = builtinOpeningCatalog();
        return catalog ? catalog->classify(initial, moves) : std::nullopt;
    }
    static std::vector<zelyrachess::notation::PgnTag> openingTagsForMainLine(
        const zelyrachess::game::Game& game) {
        const auto moves = mainLineMoves(game);
        const auto match = classifyOpening(game.initialPosition(), moves);
        if (!match) return {};
        const auto separator = match->name.find(':');
        std::string openingName = match->name.substr(0, separator);
        const auto trim = [](std::string value) {
            const auto first = value.find_first_not_of(" \t");
            const auto last = value.find_last_not_of(" \t");
            return first == std::string::npos ? std::string{} : value.substr(first, last - first + 1);
        };
        openingName = trim(std::move(openingName));
        std::vector<zelyrachess::notation::PgnTag> tags{
            {"ECO", match->eco}, {"Opening", openingName}};
        if (separator != std::string::npos) {
            auto variation = trim(match->name.substr(separator + 1));
            if (!variation.empty()) tags.push_back({"Variation", std::move(variation)});
        }
        return tags;
    }
    void updateOpeningLabel() {
        if (!openingLabel_ || !board_) return;
        if (openingWorkspace_) openingWorkspace_->updatePosition(board_->currentPosition());
        const auto san = board_->game().sanAt(board_->game().currentNodeId());
        trainingContext_->setText(san
            ? QObject::tr("Selected half-move %1 · %2").arg(board_->game().currentIndex()).arg(QString::fromStdString(*san))
            : QObject::tr("Select a move from the game to review it in Training Studio."));
        std::vector<zelyrachess::chess::Move> moves;
        auto node = board_->game().currentNodeId();
        while (node != 0) {
            const auto move = board_->game().moveAt(node);
            const auto parent = board_->game().parentOf(node);
            if (!move || !parent) { moves.clear(); break; }
            moves.push_back(*move);
            node = *parent;
        }
        std::reverse(moves.begin(), moves.end());
        const auto match = classifyOpening(board_->game().initialPosition(), moves);
        if (!match) {
            openingLabel_->setText(QObject::tr("Opening: not classified"));
            openingLabel_->setToolTip(QObject::tr("The current move sequence has no matching opening in the built-in catalog."));
        } else {
            openingLabel_->setText(QStringLiteral("%1 · %2").arg(QString::fromStdString(match->eco), QString::fromStdString(match->name)));
            openingLabel_->setToolTip(QObject::tr("Opening and variation: %1 · ECO %2").arg(QString::fromStdString(match->name), QString::fromStdString(match->eco)));
        }
        openingContext_->setText(openingLabel_->text());
        openingContext_->setToolTip(openingLabel_->toolTip());
        updatePositionInsightCard();
        updateRichWorkspaceTabs();
        updateMoveQualityBadgeForCurrentNode();
        if (board_) board_->clearEngineArrows();
    }
    void updateMoveQualityBadgeForCurrentNode() {
        if (!board_) return;
        const auto nodeId = board_->game().currentNodeId();
        const auto lastMove = board_->game().lastMove();
        const auto it = nodeMoveQualities_.find(nodeId);
        if (!lastMove || it == nodeMoveQualities_.end()) {
            board_->setMoveQualityBadge(std::nullopt);
            return;
        }
        using Q = zelyrachess::analysis::MoveQuality;
        switch (it->second) {
        case Q::Best:
            board_->setMoveQualityBadge(Board::MoveQualityBadge{lastMove->to, QStringLiteral("!"), QColor(22, 163, 74)});
            break;
        case Q::Inaccuracy:
            board_->setMoveQualityBadge(Board::MoveQualityBadge{lastMove->to, QStringLiteral("?!"), QColor(217, 119, 6)});
            break;
        case Q::Mistake:
            board_->setMoveQualityBadge(Board::MoveQualityBadge{lastMove->to, QStringLiteral("?"), QColor(234, 88, 12)});
            break;
        case Q::Blunder:
            board_->setMoveQualityBadge(Board::MoveQualityBadge{lastMove->to, QStringLiteral("??"), QColor(220, 38, 38)});
            break;
        default:
            board_->setMoveQualityBadge(std::nullopt);
            break;
        }
    }
    void exportCurrentGamePgn() {
        if (isVariantEmbeddedActive()) { embeddedVariantView_->triggerSavePgn(); return; }
        if (isXiangqiEmbeddedActive()) { embeddedXiangqiView_->triggerSavePgn(); return; }
        if (!board_) return;
        const auto pgnOpt = zelyrachess::notation::formatGamePgn(board_->game());
        if (!pgnOpt || pgnOpt->empty()) {
            QMessageBox::warning(this, QObject::tr("Export PGN"), QObject::tr("Could not format the current game as PGN."));
            return;
        }
        const QString defaultName = QDir::homePath() + QStringLiteral("/zelyrachess-game.pgn");
        const QString path = QFileDialog::getSaveFileName(
            this, QObject::tr("Export current game as PGN"), defaultName,
            QObject::tr("PGN files (*.pgn);;All files (*)"));
        if (path.isEmpty()) return;
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            QMessageBox::warning(this, QObject::tr("Export PGN"), QObject::tr("Could not write PGN file: %1").arg(f.errorString()));
            return;
        }
        const QByteArray bytes = QString::fromStdString(*pgnOpt).toUtf8();
        f.write(bytes);
        f.close();
        statusBar()->showMessage(QObject::tr("PGN exported: %1").arg(path), 4000);
    }
    void exportCurrentGamePdfReport() {
        if (isVariantEmbeddedActive()) { embeddedVariantView_->triggerExportPdf(); return; }
        if (isXiangqiEmbeddedActive()) { embeddedXiangqiView_->triggerExportPdf(); return; }
        if (!board_) return;
        const QString dest = QFileDialog::getSaveFileName(
            this, QObject::tr("Export game report as PDF"),
            QStringLiteral("zelyrachess-game-report.pdf"),
            QObject::tr("PDF Documents (*.pdf)"));
        if (dest.isEmpty()) return;
        const QString title = QObject::tr("ZelyraChess — Game Analysis Report");
        const QString opening = openingLabel_ ? openingLabel_->text() : QString();
        const QString result = board_->statusText();
        QWidget* graph = (liveEvaluationGraph_ && liveEvaluationGraph_->sampleCount() > 0)
            ? static_cast<QWidget*>(liveEvaluationGraph_)
            : static_cast<QWidget*>(evaluationGraph_);
        if (zelyrachess::ui::exportGamePdfReport(dest, title, opening, result, board_->game(), board_, graph,
                                                 lastGameAccuracy_.hasData() ? &lastGameAccuracy_ : nullptr,
                                                 nodeMoveNotes_.empty() ? nullptr : &nodeMoveNotes_)) {
            statusBar()->showMessage(QObject::tr("PDF game report saved to %1.").arg(dest), 5000);
        } else {
            QMessageBox::warning(this, QObject::tr("PDF export failed"), QObject::tr("Could not write PDF game report."));
        }
    }
    void exportCurrentGameHtmlReport() {
        if (!board_) return;
        const QString dest = QFileDialog::getSaveFileName(
            this, QObject::tr("Export game report as HTML"),
            QStringLiteral("zelyrachess-game-report.html"),
            QObject::tr("HTML Documents (*.html *.htm)"));
        if (dest.isEmpty()) return;
        const QString title = QObject::tr("ZelyraChess — Game Analysis Report");
        const QString opening = openingLabel_ ? openingLabel_->text() : QString();
        const QString result = board_->statusText();
        const QString whiteName = QString::fromStdString(board_->game().whitePlayerName());
        const QString blackName = QString::fromStdString(board_->game().blackPlayerName());
        const QString engineProv = QFileInfo(engineProgram_).fileName();
        if (zelyrachess::ui::exportGameHtmlReport(dest, title, whiteName, blackName, opening, result,
                                                  board_->game(),
                                                  lastGameAccuracy_.hasData() ? &lastGameAccuracy_ : nullptr,
                                                  nodeMoveNotes_.empty() ? nullptr : &nodeMoveNotes_,
                                                  engineProv)) {
            statusBar()->showMessage(QObject::tr("HTML game report saved to %1.").arg(dest), 5000);
        } else {
            QMessageBox::warning(this, QObject::tr("HTML export failed"), QObject::tr("Could not write HTML game report."));
        }
    }
    void exportCurrentGameJsonReport() {
        if (!board_) return;
        const QString dest = QFileDialog::getSaveFileName(
            this, QObject::tr("Export game report as JSON"),
            QStringLiteral("zelyrachess-game-report.json"),
            QObject::tr("JSON Files (*.json)"));
        if (dest.isEmpty()) return;
        const QString title = QObject::tr("ZelyraChess — Game Analysis Report");
        const QString opening = openingLabel_ ? openingLabel_->text() : QString();
        const QString result = board_->statusText();
        const QString whiteName = QString::fromStdString(board_->game().whitePlayerName());
        const QString blackName = QString::fromStdString(board_->game().blackPlayerName());
        const QString engineProv = QFileInfo(engineProgram_).fileName();
        if (zelyrachess::ui::exportGameJsonReport(dest, title, whiteName, blackName, opening, result,
                                                  board_->game(),
                                                  lastGameAccuracy_.hasData() ? &lastGameAccuracy_ : nullptr,
                                                  nodeMoveNotes_.empty() ? nullptr : &nodeMoveNotes_,
                                                  engineProv)) {
            statusBar()->showMessage(QObject::tr("JSON game report saved to %1.").arg(dest), 5000);
        } else {
            QMessageBox::warning(this, QObject::tr("JSON export failed"), QObject::tr("Could not write JSON game report."));
        }
    }
    void shareCurrentGameOnZelyra() {
        if (!board_) return;
        const QString pgn = QString::fromStdString(zelyrachess::notation::formatGamePgn(board_->game()).value_or(std::string{}));
        zelyrachess::ui::SharePgnDialog dialog(pgn, this);
        dialog.exec();
    }
    void openRepertoireDrill() {
        const QString pgn = board_ ? QString::fromStdString(zelyrachess::notation::formatGamePgn(board_->game()).value_or(std::string{})) : QString();
        zelyrachess::ui::RepertoireDrillDialog dialog(gameBoardAppearance_, pgn, this);
        dialog.exec();
    }
    bool isXiangqiEmbeddedActive() const {
        return mainCenterStack_ && embeddedXiangqiView_ && mainCenterStack_->currentWidget() == embeddedXiangqiView_;
    }
    void openXiangqi(bool configureMode = false, bool vsAi = true, bool humanPlaysRed = true) {
        if (mainCenterStack_ && mainCenterStack_->currentWidget() == centralSplitter_) {
            preVariantWindowState_ = saveState();
        }
        if (!embeddedXiangqiView_) {
            embeddedXiangqiView_ = new zelyrachess::ui::XiangqiDialog(
                mainCenterStack_,
                [this](zelyrachess::ui::GameSound s) {
                    if (gameSoundHandler_) gameSoundHandler_(s);
                },
                [this] { showStandardMainBoard(); });
            embeddedXiangqiView_->setWindowFlags(Qt::Widget);
            if (mainCenterStack_) mainCenterStack_->addWidget(embeddedXiangqiView_);
        }
        if (configureMode) {
            embeddedXiangqiView_->selectMode(vsAi, humanPlaysRed);
        }
        if (mainCenterStack_) {
            mainCenterStack_->setCurrentWidget(embeddedXiangqiView_);
        }
    }
public:
    bool isVariantEmbeddedActive() const {
        return mainCenterStack_ && embeddedVariantView_ && mainCenterStack_->currentWidget() == embeddedVariantView_;
    }
    void showStandardMainBoard() {
        if (mainCenterStack_ && centralSplitter_) {
            mainCenterStack_->setCurrentWidget(centralSplitter_);
            mainCenterStack_->updateGeometry();
            if (layout()) layout()->activate();
            if (!preVariantWindowState_.isEmpty()) {
                restoreState(preVariantWindowState_);
                preVariantWindowState_.clear();
            }
            updateGeometry();
        }
    }
    void openChessVariants(std::optional<zelyrachess::variants::VariantKind> initialKind = std::nullopt,
                           bool vsAi = true,
                           bool humanPlaysWhite = true) {
        if (mainCenterStack_ && mainCenterStack_->currentWidget() == centralSplitter_) {
            preVariantWindowState_ = saveState();
        }
        if (!embeddedVariantView_) {
            embeddedVariantView_ = new zelyrachess::ui::ChessVariantsDialog(
                gameBoardAppearance_, mainCenterStack_,
                [this](zelyrachess::ui::GameSound s) {
                    if (gameSoundHandler_) gameSoundHandler_(s);
                },
                [this] { showStandardMainBoard(); });
            embeddedVariantView_->setWindowFlags(Qt::Widget);
            if (mainCenterStack_) mainCenterStack_->addWidget(embeddedVariantView_);
        } else {
            embeddedVariantView_->setAppearance(gameBoardAppearance_);
        }
        if (initialKind) {
            embeddedVariantView_->selectVariantAndMode(*initialKind, vsAi, humanPlaysWhite);
        }
        if (mainCenterStack_) {
            mainCenterStack_->setCurrentWidget(embeddedVariantView_);
        }
    }
private:
    void updateRichWorkspaceTabs() {
        if (!board_) return;
        const auto pos = board_->currentPosition();

        // 1. Opening tab: live development telemetry + named ECO continuations
        if (openingTelemetryLabel_) {
            const auto ot = zelyrachess::ui::computeOpeningTelemetry(pos);
            openingTelemetryLabel_->setText(
                QObject::tr("Developed minors: White %1/4 · Black %2/4  |  Center pawns: %3 vs %4\nCastling rights: White %5 · Black %6")
                    .arg(ot.whiteDevelopedMinors).arg(ot.blackDevelopedMinors)
                    .arg(ot.whiteCenterPawns).arg(ot.blackCenterPawns)
                    .arg(ot.whiteCanCastle ? QObject::tr("yes") : QObject::tr("no"))
                    .arg(ot.blackCanCastle ? QObject::tr("yes") : QObject::tr("no")));
        }
        if (openingContinuationsTable_) {
            openingContinuationsTable_->setRowCount(0);
            if (!pos.isChess960()) {
                if (const auto catalog = builtinOpeningCatalog()) {
                    struct ContinuationRow { QString san; QString uci; QString eco; QString name; };
                    std::vector<ContinuationRow> rows;
                    for (const auto& move : pos.legalMoves()) {
                        const auto next = pos.played(move);
                        if (!next) continue;
                        if (const auto hit = catalog->find(*next)) {
                            const auto san = zelyrachess::notation::formatSan(pos, move);
                            const auto uci = zelyrachess::notation::formatUci(pos, move);
                            if (san && uci) {
                                rows.push_back({QString::fromStdString(*san), QString::fromStdString(*uci),
                                                QString::fromStdString(hit->eco), QString::fromStdString(hit->name)});
                            }
                        }
                    }
                    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
                        return a.eco < b.eco || (a.eco == b.eco && a.san < b.san);
                    });
                    openingContinuationsTable_->setRowCount(static_cast<int>(rows.size()));
                    for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
                        const auto& item = rows[static_cast<std::size_t>(r)];
                        auto* moveItem = new QTableWidgetItem(item.san);
                        moveItem->setData(Qt::UserRole, item.uci);
                        openingContinuationsTable_->setItem(r, 0, moveItem);
                        openingContinuationsTable_->setItem(r, 1, new QTableWidgetItem(item.eco));
                        openingContinuationsTable_->setItem(r, 2, new QTableWidgetItem(item.name));
                    }
                }
            }
        }

        // 2. Endgame tab: live classification, pawn structure, king centralization & 50-move clock
        const auto et = zelyrachess::ui::computeEndgameTelemetry(pos);
        if (endgameTypeLabel_) endgameTypeLabel_->setText(et.classification);
        if (endgamePawnLabel_) {
            endgamePawnLabel_->setText(
                QObject::tr("Passed pawns: White %1 · Black %2\nIsolated: %3 vs %4  |  Doubled: %5 vs %6")
                    .arg(et.whitePassedPawns).arg(et.blackPassedPawns)
                    .arg(et.whiteIsolatedPawns).arg(et.blackIsolatedPawns)
                    .arg(et.whiteDoubledPawns).arg(et.blackDoubledPawns));
        }
        if (endgameKingLabel_) {
            endgameKingLabel_->setText(
                QObject::tr("King distance to center: White %1 · Black %2 (lower = more active)")
                    .arg(et.whiteKingCenterDist).arg(et.blackKingCenterDist));
        }
        if (endgameHalfmoveBar_) {
            endgameHalfmoveBar_->setValue(static_cast<int>(std::min<unsigned>(100U, et.halfmoveClock)));
        }

        // 3. Training tab: active learner profile + live candidate-move radar (CCT)
        if (trainingProfileLabel_ && trainingGoalBar_) {
            const auto& prof = learnerProfileStore_.activeProfile();
            const int completed = static_cast<int>(learningProgressStore_.completedLessonCount());
            trainingProfileLabel_->setText(
                QObject::tr("Learner: %1 · Level %2/5 · %3 completed lesson(s)")
                    .arg(prof.displayName.isEmpty() ? QObject::tr("Default") : prof.displayName)
                    .arg(prof.targetDifficulty)
                    .arg(completed));
            const int target = std::max(1, prof.goals.dailyTarget);
            const int pct = std::clamp((completed * 100) / target, 0, 100);
            trainingGoalBar_->setValue(pct);
            trainingGoalBar_->setFormat(QObject::tr("Daily goal progress: %1%").arg(pct));
        }
        const auto tt = zelyrachess::ui::computeTrainingTelemetry(pos);
        if (trainingTacticalLabel_) {
            trainingTacticalLabel_->setText(
                QObject::tr("Legal moves: %1  |  Checks: %2  |  Captures: %3  |  Promotions: %4")
                    .arg(tt.legalMoves).arg(tt.checkingMoves).arg(tt.captureMoves).arg(tt.promotionMoves));
        }
        if (trainingHintLabel_) {
            trainingHintLabel_->setText(tt.tacticalHint);
        }
    }
    static QStringList gameDifficultyNames() {
        return {QObject::tr("Beginner"), QObject::tr("Casual"), QObject::tr("Club"),
                QObject::tr("Strong"), QObject::tr("Full strength")};
    }
    static void populateEngineMatchPace(QComboBox* combo, int selectedDelayMs) {
        if (!combo) return;
        combo->addItem(QObject::tr("0 s"), 0);
        combo->addItem(QObject::tr("0.25 s"), 250);
        combo->addItem(QObject::tr("0.5 s"), 500);
        combo->addItem(QObject::tr("1 s"), 1000);
        combo->addItem(QObject::tr("2 s"), 2000);
        combo->addItem(QObject::tr("5 s"), 5000);
        const int index = combo->findData(selectedDelayMs);
        combo->setCurrentIndex(index >= 0 ? index : combo->findData(1000));
    }
    static int gameDepthForDifficulty(int level) {
        static constexpr std::array<int, 5> depths{2, 4, 7, 11, 16};
        return depths[static_cast<std::size_t>(std::clamp(level, 0, 4))];
    }
    void startLocalGame() { showNewGameDialog(SetupMode::Local); }
    void showNewGameDialog(SetupMode initialMode = SetupMode::Local) {
        auto profiles = availableEngineProfiles();
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setObjectName(QStringLiteral("newGameDialog"));
        dialog.setWindowTitle(QObject::tr("New game"));
        dialog.setMinimumSize(680, 500);
        dialog.resize(800, 700);
        QFont setupFieldFont = dialog.font();
        setupFieldFont.setPointSizeF(11.0);
        const int setupFieldHeight = std::max(36, QFontMetrics(setupFieldFont).height() + 16);
        const auto prepareSetupSelection = [&](QComboBox* selection) {
            selection->setFont(setupFieldFont);
            selection->setFixedHeight(setupFieldHeight);
            selection->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            selection->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            selection->setMinimumContentsLength(15);
            selection->setMaxVisibleItems(10);
            selection->setInsertPolicy(QComboBox::NoInsert);
            selection->view()->setFont(setupFieldFont);
            selection->view()->setMinimumWidth(280);
        };
        auto* root = new QVBoxLayout(&dialog);
        root->setContentsMargins(18, 16, 18, 14);
        root->setSpacing(9);

        auto* eyebrow = new QLabel(QObject::tr("ZELYRACHESS  /  GAME STUDIO"), &dialog);
        eyebrow->setObjectName(QStringLiteral("gameSetupEyebrow"));
        auto* title = new QLabel(QObject::tr("Set up your next game"), &dialog);
        title->setObjectName(QStringLiteral("newGameTitle"));
        auto* subtitle = new QLabel(QObject::tr("Choose how you want to play. Your settings are ready as soon as the board opens."), &dialog);
        subtitle->setObjectName(QStringLiteral("newGameSubtitle"));
        subtitle->setWordWrap(true);
        root->addWidget(eyebrow);
        root->addWidget(title);
        root->addWidget(subtitle);

        auto* scroll = new QScrollArea(&dialog);
        scroll->setObjectName(QStringLiteral("gameSetupScrollArea"));
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        auto* setupPage = new QWidget(scroll);
        auto* setupLayout = new QVBoxLayout(setupPage);
        setupLayout->setContentsMargins(2, 8, 8, 8);
        setupLayout->setSpacing(9);
        scroll->setWidget(setupPage);
        root->addWidget(scroll, 1);

        auto* modeRow = new QHBoxLayout;
        modeRow->setSpacing(10);
        auto* modeGroup = new QButtonGroup(&dialog);
        modeGroup->setExclusive(true);
        const auto addModeCard = [&](SetupMode mode, const QString& heading, const QString& description,
                                     QStyle::StandardPixmap icon) {
            auto* card = new QFrame(&dialog);
            card->setObjectName(QStringLiteral("newGameModeCard"));
            card->setProperty("selected", mode == initialMode);
            auto* cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(10, 10, 10, 10);
            cardLayout->setSpacing(5);
            auto* choice = new QToolButton(card);
            choice->setObjectName(QStringLiteral("gameModeChoice"));
            choice->setCheckable(true);
            choice->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            choice->setIcon(style()->standardIcon(icon));
            choice->setIconSize(QSize(23, 23));
            choice->setText(heading);
            choice->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            modeGroup->addButton(choice, static_cast<int>(mode));
            choice->setChecked(mode == initialMode);
            auto* descriptionLabel = new QLabel(description, card);
            descriptionLabel->setWordWrap(true);
            descriptionLabel->setObjectName(QStringLiteral("gameModeDescription"));
            cardLayout->addWidget(choice);
            cardLayout->addWidget(descriptionLabel);
            modeRow->addWidget(card, 1);
            QObject::connect(choice, &QToolButton::toggled, &dialog, [card](bool checked) {
                card->setProperty("selected", checked);
                card->style()->unpolish(card);
                card->style()->polish(card);
                card->update();
            });
            return choice;
        };
        addModeCard(SetupMode::Local, QObject::tr("Local game"),
                    QObject::tr("Two players at this computer."), QStyle::SP_DialogYesButton);
        addModeCard(SetupMode::HumanVsEngine, QObject::tr("Play an engine"),
                    QObject::tr("Choose your color and the engine's strength."), QStyle::SP_ComputerIcon);
        addModeCard(SetupMode::EngineMatch, QObject::tr("Engine match"),
                    QObject::tr("Let two installed engines play a complete game."), QStyle::SP_BrowserReload);
        setupLayout->addLayout(modeRow);

        auto* general = new QGroupBox(QObject::tr("Game settings"), &dialog);
        general->setObjectName(QStringLiteral("gameSetupSettings"));
        auto* generalForm = new QFormLayout(general);
        auto* variant = new QComboBox(general);
        variant->setObjectName(QStringLiteral("newGameVariant"));
        prepareSetupSelection(variant);
        variant->addItem(QObject::tr("Standard chess"), 0);
        variant->addItem(QObject::tr("Chess960"), 1);
        variant->addItem(QObject::tr("King of the Hill"), 10);
        variant->addItem(QObject::tr("Three-Check"), 11);
        variant->addItem(QObject::tr("Racing Kings"), 12);
        variant->addItem(QObject::tr("Horde Chess"), 13);
        variant->addItem(QObject::tr("Antichess (Räuberschach)"), 14);
        variant->addItem(QObject::tr("Atomic Chess"), 15);
        variant->addItem(QObject::tr("No Castling Chess"), 16);
        variant->addItem(QObject::tr("Double Fischer Random"), 17);
        variant->addItem(QObject::tr("Xiangqi (Chinese Chess)"), 20);
        auto* chess960Index = new QSpinBox(general);
        chess960Index->setObjectName(QStringLiteral("newGameChess960Index"));
        chess960Index->setFont(setupFieldFont);
        chess960Index->setFixedHeight(setupFieldHeight);
        chess960Index->setRange(0, 959);
        int initial960 = static_cast<int>(QRandomGenerator::global()->bounded(960));
        if (initial960 == 518) initial960 = 519;
        chess960Index->setValue(initial960);
        auto* random960Btn = new QPushButton(QObject::tr("Random"), general);
        random960Btn->setFixedHeight(setupFieldHeight);
        QObject::connect(random960Btn, &QPushButton::clicked, &dialog, [chess960Index] {
            int idx = static_cast<int>(QRandomGenerator::global()->bounded(960));
            if (idx == 518) idx = (idx + 1) % 960;
            chess960Index->setValue(idx);
        });
        auto* variantHelpBtn = new QPushButton(QObject::tr("Explain variants…"), general);
        variantHelpBtn->setObjectName(QStringLiteral("newGameVariantHelpButton"));
        variantHelpBtn->setFixedHeight(setupFieldHeight);
        auto* variantRow = new QWidget(general);
        auto* variantLayout = new QHBoxLayout(variantRow);
        variantLayout->setContentsMargins(0, 0, 0, 0);
        variantLayout->addWidget(variant, 1);
        variantLayout->addWidget(new QLabel(QObject::tr("Position"), variantRow));
        variantLayout->addWidget(chess960Index);
        variantLayout->addWidget(random960Btn);
        variantLayout->addWidget(variantHelpBtn);
        generalForm->addRow(QObject::tr("Variant"), variantRow);

        auto* variantDescLabel = new QLabel(general);
        variantDescLabel->setObjectName(QStringLiteral("newGameVariantDescription"));
        variantDescLabel->setWordWrap(true);
        variantDescLabel->setStyleSheet(QStringLiteral(
            "padding: 8px 10px; border-radius: 7px; background: rgba(15, 118, 110, 0.10); "
            "border: 1px solid rgba(15, 118, 110, 0.25); font-size: 12px;"));
        generalForm->addRow(QString(), variantDescLabel);

        const auto describeVariant = [](int code) -> QString {
            switch (code) {
                case 0: return QObject::tr("<b>Standard chess:</b> Classic FIDE rules on an 8×8 board. Goal: checkmate the opponent's king.");
                case 1: return QObject::tr("<b>Chess960 (Fischer Random):</b> The back-rank pieces are placed randomly in one of 960 mirrored starting positions (bishops on opposite colors, king between the rooks). Castling moves king and rook to their normal c/g and d/f target squares.");
                case 10: return QObject::tr("<b>King of the Hill:</b> Standard chess rules, plus an extra win condition: the first player to legally move their king to one of the four central squares (d4, e4, d5, e5) wins immediately.");
                case 11: return QObject::tr("<b>Three-Check:</b> Standard chess rules, plus you win immediately as soon as you give check to the opponent's king three times in total.");
                case 12: return QObject::tr("<b>Racing Kings:</b> Both sides start on the 1st and 2nd ranks with no pawns. Giving check is strictly forbidden! The first king to reach the 8th rank wins (if Black can reach the 8th rank on the very next move after White, it is a draw).");
                case 13: return QObject::tr("<b>Horde Chess:</b> Asymmetric battle: White commands an army of 36 pawns without a king; Black has a normal chess army. Black wins by capturing all White pawns; White wins by checkmating Black's king.");
                case 14: return QObject::tr("<b>Antichess (Losing Chess):</b> Capturing is mandatory whenever possible! The king has no royal status (no check, may be captured, no castling). You win by losing all your pieces or having no legal moves left.");
                case 15: return QObject::tr("<b>Atomic Chess:</b> Every capture triggers an explosion on the target square and all 8 adjacent squares, removing all non-pawn pieces (the capturing piece explodes too; pawns only explode if directly captured). Blowing up the enemy king wins immediately; kings cannot capture each other.");
                case 16: return QObject::tr("<b>No Castling Chess:</b> Classic chess rules, except castling (O-O and O-O-O) is completely disabled for both sides — forcing creative king safety and opening play.");
                case 17: return QObject::tr("<b>Double Fischer Random:</b> Like Chess960, except White and Black each receive their own independent random back-rank setup, creating asymmetric battles right from move 1.");
                case 20: return QObject::tr("<b>Xiangqi (Chinese Chess):</b> Played on a 9×10 grid of intersections divided by a River. Generals &amp; Advisors stay inside the 3×3 Palace (Flying General forbidden), Elephants cannot cross the River, Cannons capture by jumping over exactly one piece, and Soldiers gain sideways moves after crossing the River.");
                default: return QString();
            }
        };
        const auto updateVariantDescription = [variant, variantDescLabel, describeVariant] {
            variantDescLabel->setText(describeVariant(variant->currentData().toInt()));
        };
        updateVariantDescription();
        QObject::connect(variantHelpBtn, &QPushButton::clicked, &dialog, [&dialog, describeVariant] {
            QDialog helpDlg(&dialog);
            helpDlg.setWindowTitle(QObject::tr("Chess Variants & Rules Guide"));
            helpDlg.resize(680, 560);
            auto* lay = new QVBoxLayout(&helpDlg);
            auto* browser = new QTextBrowser(&helpDlg);
            browser->setReadOnly(true);
            QString html = QStringLiteral("<html><body style='font-family:sans-serif;line-height:1.45;'><h2>%1</h2>")
                .arg(QObject::tr("All playable variants in ZelyraChess").toHtmlEscaped());
            for (int code : {0, 1, 10, 11, 12, 13, 14, 15, 16, 17, 20}) {
                html += QStringLiteral("<p style='margin:0 0 10px 0;padding:8px 10px;background:rgba(15,118,110,0.08);border-radius:6px;'>%1</p>")
                    .arg(describeVariant(code));
            }
            html += QStringLiteral("</body></html>");
            browser->setHtml(html);
            lay->addWidget(browser, 1);
            auto* closeBox = new QDialogButtonBox(QDialogButtonBox::Close, &helpDlg);
            QObject::connect(closeBox, &QDialogButtonBox::rejected, &helpDlg, &QDialog::accept);
            lay->addWidget(closeBox);
            helpDlg.exec();
        });
        std::optional<zelyrachess::ui::GamePreset> chosenPreset;
        const auto isChess960Selected = [variant] { return variant->currentData().toInt() == 1; };
        const auto isSpecialVariantSelected = [variant] { return variant->currentData().toInt() >= 10; };
        const auto initialPreset = [&] {
            if (isChess960Selected()) {
                if (const auto position = zelyrachess::chess::Position::chess960Start(chess960Index->value()))
                    return zelyrachess::ui::GamePreset{QString::fromStdString(position->toFen()), {}};
            }
            return zelyrachess::ui::GamePreset{QString::fromLatin1(zelyrachess::game::standardStartFen.data()), {}};
        };
        auto* presetButton = new QPushButton(QObject::tr("Set up game preset…"), general);
        presetButton->setObjectName("newGamePreset");
        generalForm->addRow(QObject::tr("Starting position"), presetButton);
        QObject::connect(presetButton, &QPushButton::clicked, &dialog, [&] {
            const auto base = initialPreset();
            zelyrachess::ui::GamePresetDialog editor(base, chosenPreset.value_or(base),
                isChess960Selected(), settings_, &dialog);
            if (editor.exec() != QDialog::Accepted) return;
            chosenPreset = editor.preset();
            presetButton->setText(QObject::tr("Edit game preset…"));
        });
        const auto clearPreset = [&] {
            chosenPreset.reset();
            presetButton->setText(QObject::tr("Set up game preset…"));
        };
        QObject::connect(variant, &QComboBox::currentIndexChanged, &dialog, [&, chess960Index, updateVariantDescription] {
            clearPreset();
            updateVariantDescription();
            if (isChess960Selected() && chess960Index->value() == 518) {
                int idx = static_cast<int>(QRandomGenerator::global()->bounded(960));
                if (idx == 518) idx = (idx + 1) % 960;
                chess960Index->setValue(idx);
            }
        });
        QObject::connect(chess960Index, &QSpinBox::valueChanged, &dialog, clearPreset);
        auto* timeControl = new QComboBox(general);
        timeControl->setObjectName(QStringLiteral("newGameTimeControl"));
        prepareSetupSelection(timeControl);
        timeControl->addItems(timeControlChoices());
        const int savedTimeControl = settings_
            ? std::clamp(settings_->value(QStringLiteral("game/time_control_preset_v1"), selectedTimeControlPreset_).toInt(), 0, timeControl->count() - 1)
            : std::clamp(selectedTimeControlPreset_, 0, timeControl->count() - 1);
        timeControl->setCurrentIndex(savedTimeControl);
        generalForm->addRow(QObject::tr("Time setting"), timeControl);
        auto* whitePlayer = new QLineEdit(general);
        whitePlayer->setObjectName(QStringLiteral("newGameWhitePlayer"));
        whitePlayer->setFont(setupFieldFont);
        whitePlayer->setFixedHeight(setupFieldHeight);
        whitePlayer->setMaxLength(64);
        whitePlayer->setPlaceholderText(QObject::tr("White player name"));
        auto* blackPlayer = new QLineEdit(general);
        blackPlayer->setObjectName(QStringLiteral("newGameBlackPlayer"));
        blackPlayer->setFont(setupFieldFont);
        blackPlayer->setFixedHeight(setupFieldHeight);
        blackPlayer->setMaxLength(64);
        blackPlayer->setPlaceholderText(QObject::tr("Black player name"));
        if (settings_) {
            whitePlayer->setText(settings_->value(QStringLiteral("game/player_name_white_v1")).toString());
            blackPlayer->setText(settings_->value(QStringLiteral("game/player_name_black_v1")).toString());
        }
        generalForm->addRow(QObject::tr("White player"), whitePlayer);
        generalForm->addRow(QObject::tr("Black player"), blackPlayer);
        auto* dualViewChoice = new QCheckBox(QObject::tr("Dual view — show both player perspectives"), general);
        dualViewChoice->setObjectName(QStringLiteral("newGameDualView"));
        dualViewChoice->setToolTip(QObject::tr("Show the same local game on two boards, one from each player's perspective."));
        dualViewChoice->setChecked(settings_ && settings_->value(QStringLiteral("game/dual_view_v1"), false).toBool());
        generalForm->addRow(QString{}, dualViewChoice);
        setupLayout->addWidget(general);

        auto addProfiles = [&](QComboBox* combo) {
            combo->clear();
            for (qsizetype i = 0; i < profiles.size(); ++i) {
                const auto& profile = profiles.at(i);
                combo->addItem(QStringLiteral("%1  ·  %2").arg(profile.name, QFileInfo(profile.program).fileName()),
                               static_cast<int>(i));
            }
            if (profiles.isEmpty()) combo->addItem(QObject::tr("No UCI engines found"), -1);
            if (!engineProgram_.isEmpty()) {
                const QFileInfo activeInfo(engineProgram_);
                const auto activeProgram = activeInfo.canonicalFilePath().isEmpty()
                    ? activeInfo.absoluteFilePath() : activeInfo.canonicalFilePath();
                for (int i = 0; i < combo->count(); ++i) {
                    const int profileIndex = combo->itemData(i).toInt();
                    if (profileIndex < 0) continue;
                    const QFileInfo profileInfo(profiles.at(profileIndex).program);
                    const auto profileProgram = profileInfo.canonicalFilePath().isEmpty()
                        ? profileInfo.absoluteFilePath() : profileInfo.canonicalFilePath();
                    if (profileProgram == activeProgram && profiles.at(profileIndex).arguments == engineArguments_) {
                        combo->setCurrentIndex(i);
                        break;
                    }
                }
            }
        };

        auto* engineGroup = new QGroupBox(QObject::tr("You against an engine"), &dialog);
        engineGroup->setObjectName(QStringLiteral("humanEngineSetup"));
        auto* engineForm = new QFormLayout(engineGroup);
        auto* engineChoice = new QComboBox(engineGroup);
        engineChoice->setObjectName(QStringLiteral("humanEngineChoice"));
        prepareSetupSelection(engineChoice);
        addProfiles(engineChoice);
        engineForm->addRow(QObject::tr("Engine"), engineChoice);
        auto* sideChoice = new QComboBox(engineGroup);
        sideChoice->setObjectName(QStringLiteral("humanSideChoice"));
        prepareSetupSelection(sideChoice);
        sideChoice->addItem(QObject::tr("Play White"), 0);
        sideChoice->addItem(QObject::tr("Play Black"), 1);
        sideChoice->addItem(QObject::tr("Random color"), 2);
        engineForm->addRow(QObject::tr("Your color"), sideChoice);
        auto* difficultySlider = new QSlider(Qt::Horizontal, engineGroup);
        difficultySlider->setObjectName(QStringLiteral("newGameDifficulty"));
        difficultySlider->setRange(0, 4);
        const int savedDifficulty = settings_
            ? std::clamp(settings_->value(QStringLiteral("engine/game_difficulty_v1"), 2).toInt(), 0, 4) : 2;
        difficultySlider->setValue(savedDifficulty);
        difficultySlider->setTickPosition(QSlider::TicksBelow);
        difficultySlider->setTickInterval(1);
        auto* difficultyRow = new QWidget(engineGroup);
        auto* difficultyLayout = new QHBoxLayout(difficultyRow);
        difficultyLayout->setContentsMargins(0, 0, 0, 0);
        difficultyLayout->addWidget(difficultySlider, 1);
        auto* difficultyName = new QLabel(gameDifficultyNames().at(savedDifficulty), difficultyRow);
        difficultyName->setObjectName(QStringLiteral("difficultyValue"));
        difficultyName->setMinimumWidth(105);
        difficultyLayout->addWidget(difficultyName);
        engineForm->addRow(QObject::tr("Playing strength"), difficultyRow);
        auto* difficultyHint = new QLabel(QObject::tr("Note: Native UCI strength options (UCI_LimitStrength / UCI_Elo / Skill Level) only apply to engines that support them (e.g. Stockfish). Other engines automatically use a matching search-depth limit instead."), engineGroup);
        difficultyHint->setObjectName(QStringLiteral("gameModeDescription"));
        difficultyHint->setWordWrap(true);
        engineForm->addRow(QString{}, difficultyHint);
        setupLayout->addWidget(engineGroup);

        auto* matchGroup = new QGroupBox(QObject::tr("Engine against engine"), &dialog);
        matchGroup->setObjectName(QStringLiteral("engineMatchSetup"));
        auto* matchLayout = new QVBoxLayout(matchGroup);
        matchLayout->setContentsMargins(12, 16, 12, 12);
        matchLayout->setSpacing(12);
        auto* enginesRow = new QHBoxLayout;
        enginesRow->setSpacing(12);
        auto* whiteEngine = new QComboBox(matchGroup);
        whiteEngine->setObjectName(QStringLiteral("whiteMatchEngine"));
        prepareSetupSelection(whiteEngine);
        auto* blackEngine = new QComboBox(matchGroup);
        blackEngine->setObjectName(QStringLiteral("blackMatchEngine"));
        prepareSetupSelection(blackEngine);
        addProfiles(whiteEngine);
        addProfiles(blackEngine);
        if (blackEngine->count() > 1) blackEngine->setCurrentIndex(1);
        const auto addEngineCard = [&](const QString& side, const QString& detail, QComboBox* engine, const char* objectName) {
            auto* card = new QFrame(matchGroup);
            card->setObjectName(QString::fromLatin1(objectName));
            card->setFrameShape(QFrame::NoFrame);
            card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            auto* cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(12, 10, 12, 12);
            cardLayout->setSpacing(5);
            auto* sideLabel = new QLabel(side, card);
            sideLabel->setObjectName(QStringLiteral("engineMatchSide"));
            auto* detailLabel = new QLabel(detail, card);
            detailLabel->setObjectName(QStringLiteral("engineMatchDetail"));
            detailLabel->setWordWrap(true);
            cardLayout->addWidget(sideLabel);
            cardLayout->addWidget(detailLabel);
            cardLayout->addWidget(engine);
            enginesRow->addWidget(card, 1);
        };
        addEngineCard(QObject::tr("White"), QObject::tr("Engine playing White"), whiteEngine, "whiteEngineCard");
        addEngineCard(QObject::tr("Black"), QObject::tr("Engine playing Black"), blackEngine, "blackEngineCard");
        matchLayout->addLayout(enginesRow);
        auto* matchPace = new QComboBox(matchGroup);
        matchPace->setObjectName(QStringLiteral("engineMatchPlaybackDelay"));
        prepareSetupSelection(matchPace);
        populateEngineMatchPace(matchPace, engineMatchDelayMs_);
        auto* paceRow = new QFormLayout;
        paceRow->addRow(QObject::tr("Pause between moves"), matchPace);
        matchLayout->addLayout(paceRow);
        auto* matchHint = new QLabel(QObject::tr("With no clock, the strength slider limits search depth. Time controls manage both engines' clocks."), matchGroup);
        matchHint->setObjectName(QStringLiteral("gameModeDescription"));
        matchHint->setWordWrap(true);
        matchLayout->addWidget(matchHint);
        setupLayout->addWidget(matchGroup);

        auto* engineManagerRow = new QHBoxLayout;
        auto* manageEngines = new QPushButton(QObject::tr("Manage or install engines…"), &dialog);
        manageEngines->setObjectName(QStringLiteral("openEngineManagerButton"));
        engineManagerRow->addWidget(manageEngines);
        engineManagerRow->addStretch(1);
        setupLayout->addLayout(engineManagerRow);
        setupLayout->addStretch(1);
        auto* setupStatus = new QLabel(&dialog);
        setupStatus->setObjectName(QStringLiteral("gameSetupStatus"));
        setupStatus->setWordWrap(true);
        root->addWidget(setupStatus);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons->button(QDialogButtonBox::Ok)->setText(QObject::tr("Start game"));
        buttons->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("startGameButton"));
        root->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            const auto selectedMode = static_cast<SetupMode>(modeGroup->checkedId());
            if (selectedMode == SetupMode::HumanVsEngine && profiles.isEmpty()) {
                setupStatus->setText(QObject::tr("Add or install a UCI engine before starting an engine game."));
                return;
            }
            if (selectedMode == SetupMode::EngineMatch && profiles.isEmpty()) {
                setupStatus->setText(QObject::tr("Install or add at least one UCI engine before starting an engine match."));
                return;
            }
            if (selectedMode == SetupMode::EngineMatch && variant->currentData().toBool()) {
                setupStatus->setText(QObject::tr("Engine-versus-engine games currently use standard chess. Choose Standard chess to continue."));
                return;
            }
            dialog.accept();
        });

        const auto updateSections = [&] {
            const auto selectedMode = static_cast<SetupMode>(modeGroup->checkedId());
            engineGroup->setVisible(selectedMode == SetupMode::HumanVsEngine);
            matchGroup->setVisible(selectedMode == SetupMode::EngineMatch);
            dualViewChoice->setVisible(selectedMode == SetupMode::Local);
            const bool isMatch = selectedMode == SetupMode::EngineMatch;
            variant->setEnabled(!isMatch);
            const bool allow960 = !isMatch && isChess960Selected();
            chess960Index->setEnabled(allow960);
            random960Btn->setEnabled(allow960);
            presetButton->setEnabled(!isMatch && !isSpecialVariantSelected());
            manageEngines->setVisible(selectedMode != SetupMode::Local || profiles.isEmpty());
        };
        QObject::connect(modeGroup, &QButtonGroup::idToggled, &dialog, [&] { updateSections(); });
        QObject::connect(variant, &QComboBox::currentIndexChanged, &dialog, [&] { updateSections(); });
        QObject::connect(difficultySlider, &QSlider::valueChanged, &dialog, [difficultyName](int level) {
            difficultyName->setText(gameDifficultyNames().at(std::clamp(level, 0, 4)));
        });
        QObject::connect(manageEngines, &QPushButton::clicked, &dialog, [this, &dialog, &profiles, addProfiles,
                engineChoice, whiteEngine, blackEngine, updateSections] {
            dialog.hide();
            showEngineManager();
            profiles = availableEngineProfiles();
            addProfiles(engineChoice);
            addProfiles(whiteEngine);
            addProfiles(blackEngine);
            if (blackEngine->count() > 1) blackEngine->setCurrentIndex(1);
            updateSections();
            dialog.show();
        });
        updateSections();

        if (modeGroup->button(static_cast<int>(initialMode))) modeGroup->button(static_cast<int>(initialMode))->setChecked(true);
        dialog.setWindowState(dialog.windowState() | Qt::WindowFullScreen);
        if (dialog.exec() != QDialog::Accepted) return;
        if (!board_->confirmDiscard()) return;
        clearPendingPremove();

        const auto selectedMode = static_cast<SetupMode>(modeGroup->checkedId());
        if (variant->currentData().toInt() == 20) {
            const bool vsAi = (selectedMode == SetupMode::HumanVsEngine);
            const int sideIdx = sideChoice->currentData().toInt();
            const bool humanRed = sideIdx == 2 ? (QRandomGenerator::global()->bounded(2) == 0) : (sideIdx != 1);
            openXiangqi(true, vsAi, humanRed);
            return;
        }
        if (isSpecialVariantSelected()) {
            using VK = zelyrachess::variants::VariantKind;
            VK kind = VK::KingOfTheHill;
            switch (variant->currentData().toInt()) {
                case 10: kind = VK::KingOfTheHill; break;
                case 11: kind = VK::ThreeCheck; break;
                case 12: kind = VK::RacingKings; break;
                case 13: kind = VK::Horde; break;
                case 14: kind = VK::Antichess; break;
                case 15: kind = VK::Atomic; break;
                case 16: kind = VK::NoCastling; break;
                case 17: kind = VK::DoubleFischerRandom; break;
                default: break;
            }
            const bool vsAi = (selectedMode == SetupMode::HumanVsEngine);
            const int sideIdx = sideChoice->currentData().toInt();
            const bool humanWhite = sideIdx == 2 ? (QRandomGenerator::global()->bounded(2) == 0) : (sideIdx != 1);
            openChessVariants(kind, vsAi, humanWhite);
            return;
        }
        showStandardMainBoard();
        if (selectedMode != SetupMode::Local) setDualViewEnabled(false);
        const auto preset = chosenPreset.value_or(initialPreset());
        auto initialGame = zelyrachess::game::buildPresetGame(preset.fen.toStdString(),
            isChess960Selected(), preset.moves.toStdString());
        if (!initialGame) return;
        const int timeIndex = timeControl->currentIndex();
        applyTimeControlPreset(timeIndex);
        if (settings_) settings_->setValue(QStringLiteral("game/time_control_preset_v1"), timeIndex);
        QString whitePlayerName = whitePlayer->text().trimmed();
        QString blackPlayerName = blackPlayer->text().trimmed();
        const int difficulty = difficultySlider->value();
        gameDifficultyLevel_ = difficulty;
        gameSearchDepth_ = gameDepthForDifficulty(difficulty);
        if (settings_) settings_->setValue(QStringLiteral("engine/game_difficulty_v1"), difficulty);

        if (selectedMode == SetupMode::Local) {
            pendingNewGameSetup_.reset();
            pendingEngineMatchStart_ = false;
            engineMatch_.stop();
            (void)engine_.stopSearch();
            mode_ = Mode::Local;
            board_->setEnabled(true);
            board_->loadGame(std::move(*initialGame));
            if (!board_->setPlayerNames((whitePlayerName.isEmpty() ? tr("White") : whitePlayerName).toStdString(),
                                        (blackPlayerName.isEmpty() ? tr("Black") : blackPlayerName).toStdString())) return;
            if (settings_) {
                settings_->setValue(QStringLiteral("game/player_name_white_v1"), whitePlayerName);
                settings_->setValue(QStringLiteral("game/player_name_black_v1"), blackPlayerName);
                settings_->setValue(QStringLiteral("game/dual_view_v1"), dualViewChoice->isChecked());
            }
            updateModeLabel();
            setDualViewEnabled(dualViewChoice->isChecked());
            return;
        }
        if (selectedMode == SetupMode::EngineMatch) {
            engineMatchDelayMs_ = matchPace->currentData().toInt();
            if (settings_) settings_->setValue(QStringLiteral("game/engine_match_move_delay_ms_v1"), engineMatchDelayMs_);
            if (engineMatchPace_) {
                const int paceIndex = engineMatchPace_->findData(engineMatchDelayMs_);
                if (paceIndex >= 0) engineMatchPace_->setCurrentIndex(paceIndex);
            }
            const int whiteIndex = whiteEngine->currentData().toInt();
            const int blackIndex = blackEngine->currentData().toInt();
            if (whiteIndex < 0 || blackIndex < 0 || whiteIndex >= profiles.size() || blackIndex >= profiles.size()) return;
            if (whitePlayerName.isEmpty()) whitePlayerName = profiles.at(whiteIndex).name;
            if (blackPlayerName.isEmpty()) blackPlayerName = profiles.at(blackIndex).name;
            pendingEngineMatchWhiteName_ = whitePlayerName.toStdString();
            pendingEngineMatchBlackName_ = blackPlayerName.toStdString();
            if (settings_) {
                settings_->setValue(QStringLiteral("game/player_name_white_v1"), whitePlayerName);
                settings_->setValue(QStringLiteral("game/player_name_black_v1"), blackPlayerName);
            }
            (void)startEngineMatchProgram(profiles.at(whiteIndex).program, profiles.at(blackIndex).program,
                                          profiles.at(whiteIndex).arguments, profiles.at(blackIndex).arguments,
                                          false, std::move(*initialGame));
            return;
        }

        const int profileIndex = engineChoice->currentData().toInt();
        if (profileIndex < 0 || profileIndex >= profiles.size()) return;
        int sideIndex = sideChoice->currentData().toInt();
        const char humanSide = sideIndex == 2 ? (QRandomGenerator::global()->bounded(2) == 0 ? 'w' : 'b')
                                               : sideIndex == 1 ? 'b' : 'w';
        const QString enginePlayerName = profiles.at(profileIndex).name;
        if (whitePlayerName.isEmpty()) whitePlayerName = humanSide == 'w' ? tr("You") : enginePlayerName;
        if (blackPlayerName.isEmpty()) blackPlayerName = humanSide == 'b' ? tr("You") : enginePlayerName;
        if (settings_) {
            settings_->setValue(QStringLiteral("game/player_name_white_v1"), whitePlayerName);
            settings_->setValue(QStringLiteral("game/player_name_black_v1"), blackPlayerName);
        }
        pendingNewGameSetup_ = PendingGameSetup{profiles.at(profileIndex), std::move(*initialGame), humanSide, difficulty,
                                                whitePlayerName.toStdString(), blackPlayerName.toStdString()};
        pendingEngineMatchStart_ = false;
        engineMatch_.stop();
        mode_ = Mode::Local;
        board_->setEnabled(false);
        engineDock_->show();
        const auto& selectedProfile = profiles.at(profileIndex);
        const QFileInfo currentEngineInfo(engineProgram_);
        const auto currentEngineProgram = currentEngineInfo.canonicalFilePath().isEmpty()
            ? currentEngineInfo.absoluteFilePath() : currentEngineInfo.canonicalFilePath();
        const QFileInfo selectedEngineInfo(selectedProfile.program);
        const auto selectedEngineProgram = selectedEngineInfo.canonicalFilePath().isEmpty()
            ? selectedEngineInfo.absoluteFilePath() : selectedEngineInfo.canonicalFilePath();
        if (engine_.state() == zelyrachess::engine::UciProcess::State::Ready &&
            currentEngineProgram == selectedEngineProgram && engineArguments_ == selectedProfile.arguments) {
            completePendingEngineGame();
        } else {
            launchEngine(selectedProfile.program, selectedProfile.arguments, selectedProfile.arguments.join(QLatin1Char(' ')));
        }
    }
    void completePendingEngineGame() {
        if (!pendingNewGameSetup_ || engine_.state() != zelyrachess::engine::UciProcess::State::Ready) return;
        auto setup = std::move(*pendingNewGameSetup_);
        pendingNewGameSetup_.reset();
        if (setup.game.initialPosition().isChess960() && !engine_.options().contains(QStringLiteral("UCI_Chess960"))) {
            mode_ = Mode::Local;
            board_->setEnabled(true);
            QMessageBox::information(this, QObject::tr("Chess960 is not supported"),
                QObject::tr("The selected engine does not advertise UCI_Chess960. Choose a standard-chess engine or another engine."));
            updateModeLabel();
            return;
        }
        humanSide_ = setup.humanSide;
        quickEngineMoves_ = false;
        gameStrengthUsesUciOption_ = !strengthValues().isEmpty();
        if (gameStrengthUsesUciOption_ && !applyStrengthProfile(setup.difficulty)) {
            gameStrengthUsesUciOption_ = false;
            statusBar()->showMessage(QObject::tr("This engine rejected its strength setting; the selected search limit will be used."), 7000);
        }
        mode_ = Mode::Engine;
        board_->setEnabled(true);
        board_->loadGame(std::move(setup.game));
        (void)board_->setPlayerNames(std::move(setup.whitePlayer), std::move(setup.blackPlayer));
        updateModeLabel();
        updateActions();
        startEngineTurn();
    }
    bool sendEnginePosition(const QString& fen, const QStringList& moves, bool chess960) {
        const QString optionName = QStringLiteral("UCI_Chess960");
        if (engine_.options().contains(optionName)) {
            const auto option = engine_.options().value(optionName);
            if (option.type != zelyrachess::engine::UciOption::Type::Check ||
                !engine_.setOption(optionName, chess960 ? QStringLiteral("true") : QStringLiteral("false"))) return false;
        } else if (chess960) {
            engineOutput_->appendPlainText(tr("This engine does not advertise UCI_Chess960."));
            return false;
        }
        return engine_.sendPosition(fen, moves);
    }
    void abortEngineGame() {
        clearPendingPremove();
        mode_ = Mode::Local;
        board_->setPremoveInputEnabled(false, humanSide_);
        const bool ongoing = !gamePaused_ && clockResult_.isEmpty() &&
            board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing;
        if (ongoing) clock_.resume(clockNow());
        updateClockTimer();
        updateClockDisplay();
        board_->setEnabled(ongoing && clockResult_.isEmpty());
        updateModeLabel();
        updateActions();
    }
    void moveEngineNow() {
        if (mode_ == Mode::Engine && quickEngineMoves_) {
            quickEngineMoves_ = false;
            statusBar()->showMessage(tr("Normal engine thinking time will resume on the next turn."), 5000);
        } else if (mode_ == Mode::Engine && engine_.isSearching() && !engine_.isPondering() &&
                   board_->game().position().sideToMove() != humanSide_ &&
                   board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing && clockResult_.isEmpty()) {
            if (engine_.stopSearch()) {
                quickEngineMoves_ = true;
                statusBar()->showMessage(tr("Quick moves enabled for this engine's side for the rest of the game."), 5000);
            } else {
                statusBar()->showMessage(tr("The engine could not stop its search."), 5000);
            }
        }
        updateActions();
    }
    void startEngineGame() {
        showNewGameDialog(SetupMode::HumanVsEngine);
    }
    void startEngineTurn() {
        if (mode_ != Mode::Engine || gamePaused_ || closing_ || engine_.state() != zelyrachess::engine::UciProcess::State::Ready ||
            engine_.isSearching() || board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing ||
            board_->game().position().sideToMove() == humanSide_ || !clockResult_.isEmpty()) return;
        const auto now = clockNow();
        if (const auto flagged = clock_.flaggedSide(now)) {
            expireClock(*flagged);
            return;
        }
        clock_.resume(now);
        updateClockTimer();
        auto position = board_->game().initialPosition();
        QStringList moves;
        const auto history = board_->game().allMoves();
        for (std::size_t i = 0; i < board_->game().currentIndex(); ++i) {
            const auto encoded = zelyrachess::notation::formatUci(position, history[i]);
            if (!encoded) { engineOutput_->appendPlainText(tr("Could not encode current game position.")); return; }
            moves.push_back(QString::fromStdString(*encoded));
            const auto next = position.played(history[i]);
            if (!next) { engineOutput_->appendPlainText(tr("Current game history is invalid.")); return; }
            position = *next;
        }
        engineAnalyzedPosition_ = position;
        activeEngineNodeId_ = board_->game().currentNodeId();
        bool searchStarted = sendEnginePosition(QString::fromStdString(board_->game().initialPosition().toFen()), moves,
                                                board_->game().position().isChess960());
        if (searchStarted && clock_.control().enabled()) {
            auto white = clock_.remaining('w', now).count();
            auto black = clock_.remaining('b', now).count();
            auto winc = clock_.control().rule == zelyrachess::game::ClockRule::Fischer ? clock_.control().increment.count() : 0;
            auto binc = winc;
            int movesToGo = 0;
            if (clock_.control().rule == zelyrachess::game::ClockRule::Bronstein) {
                if (position.sideToMove() == 'w') white += clock_.remainingDelay(now).count();
                else black += clock_.remainingDelay(now).count();
            }
            if (clock_.control().rule == zelyrachess::game::ClockRule::Classical && clock_.control().movesPerPeriod > 0) {
                const auto snapshot = clock_.snapshot();
                const auto engineMoves = position.sideToMove() == 'w' ? snapshot.whiteMovesInPeriod : snapshot.blackMovesInPeriod;
                movesToGo = static_cast<int>(clock_.control().movesPerPeriod - engineMoves);
            }
            // Report the real remaining clocks to UCI. Difficulty limits must not
            // masquerade as a nearly expired clock: engines use these values to
            // budget time across moves. For engines without a strength option,
            // cap search depth while preserving the actual clock and increment.
            const int depthLimit = quickEngineMoves_ ? 1 : (gameStrengthUsesUciOption_ ? 0 : gameSearchDepth_);
            searchStarted = engine_.goClock(static_cast<int>(white), static_cast<int>(black),
                static_cast<int>(winc), static_cast<int>(binc), movesToGo, depthLimit);
        } else if (searchStarted) searchStarted = engine_.goDepth(
            quickEngineMoves_ ? 1 : (gameStrengthUsesUciOption_ ? depth_->value() : gameSearchDepth_));
        if (!searchStarted) {
            clearPendingPremove();
            engineAnalyzedPosition_.reset();
            engineOutput_->appendPlainText(tr("Could not start the engine move."));
            mode_ = Mode::Local;
            board_->setEnabled(true);
            updateModeLabel();
            return;
        }
        activeAnalysisGeneration_ = engine_.searchGeneration();
        board_->setPremoveInputEnabled(true, humanSide_);
        board_->setEnabled(true);
        engineScore_->setText(tr("Engine is thinking…")); engineMetrics_->clear();
        stopEngine_->setEnabled(true); stopEngineAction_->setEnabled(true);
        updateActions();
        engineDock_->show();
    }
    void chooseEngineMatch() {
        showNewGameDialog(SetupMode::EngineMatch);
    }
    void startPendingEngineMatchProcesses() {
        if (!pendingEngineMatchStart_ || !engineMatch_.start(pendingEngineMatchWhiteProgram_, pendingEngineMatchWhiteArguments_,
                                                              pendingEngineMatchBlackProgram_, pendingEngineMatchBlackArguments_)) {
            pendingEngineMatchStart_ = false;
            board_->setEnabled(true);
            updateActions();
            QMessageBox::warning(this, tr("Engine match"), tr("The two engines could not be started."));
            return;
        }
        engineMatchWhiteProgram_ = pendingEngineMatchWhiteProgram_;
        engineMatchBlackProgram_ = pendingEngineMatchBlackProgram_;
        engineMatchWhiteArguments_ = pendingEngineMatchWhiteArguments_;
        engineMatchBlackArguments_ = pendingEngineMatchBlackArguments_;
        if (engineMatch_.ready()) QTimer::singleShot(0, this, [this] { beginEngineMatch(); });
    }
    void beginEngineMatch() {
        if (!pendingEngineMatchStart_ || !engineMatch_.ready()) return;
        pendingEngineMatchStart_ = false;
        mode_ = Mode::EngineMatch;
        engineMatchTurnTimer_.stop();
        board_->setEnabled(false);
        if (auto preset = std::exchange(pendingEngineMatchGame_, std::nullopt)) board_->loadGame(std::move(*preset));
        else board_->loadGame(zelyrachess::game::Game(*zelyrachess::chess::Position::fromValidatedFen(
            zelyrachess::game::standardStartFen)));
        (void)board_->setPlayerNames(pendingEngineMatchWhiteName_, pendingEngineMatchBlackName_);
        engineMatchTurnTimer_.stop();
        updateModeLabel(); updateActions();
        QTimer::singleShot(0, this, [this] { startEngineMatchTurn(); });
    }
    void scheduleEngineMatchTurn() {
        if (mode_ != Mode::EngineMatch || gamePaused_ || closing_ || !engineMatch_.canSearch() ||
            board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing || !clockResult_.isEmpty()) return;
        engineMatchTurnTimer_.stop();
        if (engineMatchDelayMs_ <= 0) {
            QTimer::singleShot(0, this, [this] { startEngineMatchTurn(); });
            return;
        }
        if (clock_.control().enabled() && clock_.snapshot().running) {
            clock_.stop(clockNow());
            clockTimer_.stop();
            updateClockDisplay();
        }
        engineMatchTurnTimer_.start(engineMatchDelayMs_);
    }
    void startEngineMatchTurn() {
        if (mode_ != Mode::EngineMatch || gamePaused_ || closing_ || !engineMatch_.canSearch() ||
            board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing || !clockResult_.isEmpty()) return;
        if (clock_.control().enabled() && !clock_.snapshot().running) {
            clock_.resume(clockNow());
            clockTimer_.start();
        }
        const auto& position = board_->game().position();
        zelyrachess::engine::EngineMatch::SearchLimits limits;
        limits.depth = gameSearchDepth_;
        limits.useClock = clock_.control().enabled();
        if (limits.useClock) {
            const auto now = clockNow();
            limits.whiteTimeMs = static_cast<int>(clock_.remaining('w', now).count());
            limits.blackTimeMs = static_cast<int>(clock_.remaining('b', now).count());
            const auto increment = clock_.control().rule == zelyrachess::game::ClockRule::Fischer
                ? static_cast<int>(clock_.control().increment.count()) : 0;
            limits.whiteIncrementMs = increment; limits.blackIncrementMs = increment;
            if (clock_.control().rule == zelyrachess::game::ClockRule::Bronstein) {
                if (position.sideToMove() == 'w') limits.whiteTimeMs += static_cast<int>(clock_.remainingDelay(now).count());
                else limits.blackTimeMs += static_cast<int>(clock_.remainingDelay(now).count());
            }
            if (clock_.control().rule == zelyrachess::game::ClockRule::Classical && clock_.control().movesPerPeriod > 0) {
                const auto snapshot = clock_.snapshot();
                const auto completed = position.sideToMove() == 'w' ? snapshot.whiteMovesInPeriod : snapshot.blackMovesInPeriod;
                limits.movesToGo = static_cast<int>(clock_.control().movesPerPeriod - completed);
            }
            static constexpr std::array<int, 5> thinkingCapsMs{300, 800, 2000, 5000, 0};
            const int cap = thinkingCapsMs[static_cast<std::size_t>(std::clamp(gameDifficultyLevel_, 0, 4))];
            if (cap > 0) {
                if (position.sideToMove() == 'w') limits.whiteTimeMs = std::min(limits.whiteTimeMs, cap);
                else limits.blackTimeMs = std::min(limits.blackTimeMs, cap);
            }
        }
        if (!engineMatch_.search(position.sideToMove(), board_->game().initialPosition(), board_->game().allMoves(), limits)) {
            engineMatch_.stop();
            mode_ = Mode::Local;
            board_->setEnabled(true);
            statusBar()->showMessage(tr("Engine match could not start the next search."), 8000);
            updateModeLabel(); updateActions();
        }
    }
    void updateEngineStatus(zelyrachess::engine::UciProcess::State state) {
        const auto names=QStringList{tr("Stopped"),tr("Starting"),tr("UCI handshake"),tr("Checking engine"),tr("Ready"),tr("Stopping"),tr("Failed")};
        engineStatus_->setText(engineProgram_.isEmpty() ? QObject::tr("No engine selected") : QFileInfo(engineProgram_).fileName()+QStringLiteral(": ")+names.value(static_cast<int>(state),tr("Unknown")));
    }
    bool canNavigateGame() const {
        return board_ && !recoveryLoading_ && !closing_ && clockResult_.isEmpty() && mode_ != Mode::EngineMatch &&
            (mode_ != Mode::Engine || !engine_.isSearching());
    }
    void updateActions() {
        const bool enabled = !recoveryLoading_ && !closing_;
        const bool ongoing = clockResult_.isEmpty() && board_->game().status().outcome == zelyrachess::game::Outcome::Ongoing;
        if (dualViewAction_) dualViewAction_->setEnabled(enabled && mode_ == Mode::Local);
        if (flip_) flip_->setEnabled(enabled && !dualViewActive_);
        newTab_->setEnabled(enabled && mode_ == Mode::Local && !pendingEngineMatchStart_ &&
            !pendingNewGameSetup_ && tabs_->count() < 32);
        if (closeTab_) closeTab_->setEnabled(enabled && !pendingEngineMatchStart_ && !pendingNewGameSetup_ &&
            (mode_ == Mode::Local || !ongoing) &&
            !board_->property("zelyraRecoveryLoading").toBool());
        tabs_->tabBar()->setEnabled(enabled);
        tabs_->setMovable(mode_ == Mode::Local);
        newGame_->setEnabled(enabled);
        newChess960Game_->setEnabled(enabled && mode_ == Mode::Local);
        claimDraw_->setEnabled(enabled && ongoing && !gamePaused_);
        offerDraw_->setEnabled(enabled && ongoing && !gamePaused_ && mode_ == Mode::Local);
        resign_->setEnabled(enabled && ongoing && !gamePaused_ && mode_ != Mode::EngineMatch);
        if (moveEngineNowAction_) {
            const bool canPlayQuickly = enabled && ongoing && !gamePaused_ && mode_ == Mode::Engine &&
                engine_.state() == zelyrachess::engine::UciProcess::State::Ready;
            const bool engineTurn = engine_.isSearching() && !engine_.isPondering() &&
                board_->game().position().sideToMove() != humanSide_;
            moveEngineNowAction_->setChecked(canPlayQuickly && quickEngineMoves_);
            moveEngineNowAction_->setEnabled(canPlayQuickly && (quickEngineMoves_ || engineTurn));
        }
        if (engineMatchAction_) engineMatchAction_->setEnabled(enabled && mode_ != Mode::EngineMatch && !pendingEngineMatchStart_);
        if (stopEngineMatchAction_) {
            const bool canStopMatch = pendingEngineMatchStart_ ||
                mode_ == Mode::EngineMatch;
            stopEngineMatchAction_->setEnabled(enabled && canStopMatch);
        }
        timeControlAction_->setEnabled(enabled);
        pauseGameAction_->setText(gamePaused_ ? QWidget::tr("Resume game") : QWidget::tr("Pause game"));
        pauseGameAction_->setEnabled(enabled && ongoing && !pendingEngineMatchStart_ && !pendingNewGameSetup_);
        retryRecovery_->setEnabled(enabled && recoveryLockFailed_ && !board_->game().hasUnsavedChanges());
        const bool canNavigate = canNavigateGame();
        undo_->setEnabled(enabled && canNavigate && board_->canUndo());
        redo_->setEnabled(enabled && canNavigate && board_->canRedo());
        syncAnalysisMenuActions();
    }
    void syncAnalysisMenuActions() {
        if (gameAnalysisNoEngineHint_) {
            gameAnalysisNoEngineHint_->setVisible(analysisManager_.engineCount() == 0);
        }
        if (analyzeWithEnginesAction_ && analyzeWithEngines_) analyzeWithEnginesAction_->setEnabled(analyzeWithEngines_->isEnabled());
        if (analyzeFullGameAction_ && analyzeFullGame_) analyzeFullGameAction_->setEnabled(analyzeFullGame_->isEnabled());
        if (pauseAnalysisAction_ && stopAnalyses_) pauseAnalysisAction_->setEnabled(stopAnalyses_->isEnabled());
        if (resumeFullGameAnalysisAction_ && resumeFullGame_) resumeFullGameAnalysisAction_->setEnabled(resumeFullGame_->isEnabled());
    }
    void setGameInputEnabled(bool enabled) { board_->setEnabled(enabled); updateActions(); }
    void showRecoveryActivity() {
        recoveryStatus_->showActivity();
    }
    void setRecoveryWarningVisible(bool visible) {
        if (visible) recoveryStatus_->showWarning();
        else recoveryStatus_->clearStatus();
    }
    void reportRecoveryWriteFailure() {
        setRecoveryWarningVisible(true);
        if (!recoveryErrorReported_) {
            recoveryErrorReported_ = true;
            QMessageBox::warning(this, QObject::tr("Recovery failed"),
                QObject::tr("The recovery file could not be updated. It may contain an older game."));
        }
    }
    void queueRecoveryWrite(std::optional<zelyrachess::game::SessionSnapshot> snapshot, bool closeAfter,
                            Board* target = nullptr, bool autosave = false) {
        if (!target) target = board_;
        auto* targetStore = recoveryStoreFor(target);
        const auto lease = recoveryLeaseFor(target);
        const bool canWrite = targetStore && targetStore->enabled() && lease &&
            !target->property("zelyraRecoveryBlocked").toBool();
        if (!canWrite && !closeAfter) return;
        const auto store = canWrite ? *targetStore : zelyrachess::ui::SessionStore(QString{});
        showRecoveryActivity();
        recoveryQueue_.submit([store, lease, snapshot = std::move(snapshot)] {
            if (!store.enabled()) return zelyrachess::ui::RecoveryQueue::Result{true, std::nullopt};
            if (!lease->acquire()) return zelyrachess::ui::RecoveryQueue::Result{};
            const bool ok = snapshot ? store.save(*snapshot) : store.clear();
            return zelyrachess::ui::RecoveryQueue::Result{ok, std::nullopt};
        }, [this, closeAfter](zelyrachess::ui::RecoveryQueue::Result result) {
            if (!result.ok) reportRecoveryWriteFailure();
            else if (!recoveryQueue_.hasPending()) { recoveryErrorReported_ = false; recoveryStatus_->clearStatus(); }
            if (closeAfter) { closeApproved_ = true; QTimer::singleShot(0, this, [this] { close(); }); }
        }, autosave ? store.filePath() : QString{});
    }
    void syncRecovery(Board* target) {
        auto* store = recoveryStoreFor(target);
        if (!store || !store->enabled() || target->property("zelyraRecoveryBlocked").toBool() ||
            target->property("zelyraRecoveryLoading").toBool() || !recoveryChecked_ ||
            recoveryBlocked_ || recoveryLoading_ || closing_) return;
        if (target->hasUnsavedChanges())
            queueRecoveryWrite(zelyrachess::game::makeSessionSnapshot(target->game()), false, target, true);
        else queueRecoveryWrite(std::nullopt, false, target, true);
    }
    QString packageTrustStorePath() const {
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        return directory.isEmpty() ? QString{} : directory + QStringLiteral("/trusted-package-keys.json");
    }
    void showTrustedPackageKeys() {
        QDialog dlg(this);
        dlg.setWindowTitle(QObject::tr("Trusted Package Publisher Keys"));
        dlg.setObjectName(QStringLiteral("trustedPackageKeysDialog"));
        dlg.resize(740, 420);
        auto* lay = new QVBoxLayout(&dlg);
        auto* info = new QLabel(
            QObject::tr("All Ed25519 publisher keys currently trusted by ZelyraChess to verify signed data packages:"),
            &dlg);
        info->setWordWrap(true);
        lay->addWidget(info);

        auto* table = new QTableWidget(&dlg);
        table->setObjectName(QStringLiteral("trustedPackageKeysTable"));
        table->setColumnCount(3);
        table->setHorizontalHeaderLabels({QObject::tr("Origin"), QObject::tr("Key ID"), QObject::tr("SHA-256 Fingerprint")});
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        lay->addWidget(table, 1);

        auto reload = [&] {
            table->setRowCount(0);
            const auto official = zelyrachess::packages::officialPackageKeys();
            for (auto it = official.cbegin(); it != official.cend(); ++it) {
                const int row = table->rowCount();
                table->insertRow(row);
                table->setItem(row, 0, new QTableWidgetItem(QObject::tr("Official (built-in)")));
                table->setItem(row, 1, new QTableWidgetItem(it.key()));
                table->setItem(row, 2, new QTableWidgetItem(zelyrachess::packages::packageKeyFingerprint(it.value())));
            }
            const auto custom = zelyrachess::packages::loadTrustedPackageKeys(packageTrustStorePath());
            if (custom) {
                for (auto it = custom.keys.cbegin(); it != custom.keys.cend(); ++it) {
                    const int row = table->rowCount();
                    table->insertRow(row);
                    auto* originItem = new QTableWidgetItem(QObject::tr("User-trusted"));
                    originItem->setData(Qt::UserRole, true);
                    table->setItem(row, 0, originItem);
                    table->setItem(row, 1, new QTableWidgetItem(it.key()));
                    table->setItem(row, 2, new QTableWidgetItem(zelyrachess::packages::packageKeyFingerprint(it.value())));
                }
            }
        };
        reload();

        auto* btns = new QHBoxLayout();
        auto* addBtn = new QPushButton(QObject::tr("Trust new key…"), &dlg);
        auto* revokeBtn = new QPushButton(QObject::tr("Revoke selected key"), &dlg);
        auto* closeBtn = new QPushButton(QObject::tr("Close"), &dlg);
        btns->addWidget(addBtn);
        btns->addWidget(revokeBtn);
        btns->addStretch();
        btns->addWidget(closeBtn);
        lay->addLayout(btns);

        QObject::connect(addBtn, &QPushButton::clicked, &dlg, [&] {
            trustPackagePublisherKey();
            reload();
        });
        QObject::connect(revokeBtn, &QPushButton::clicked, &dlg, [&] {
            const int row = table->currentRow();
            if (row < 0) return;
            const auto* origin = table->item(row, 0);
            if (!origin || !origin->data(Qt::UserRole).toBool()) {
                QMessageBox::information(&dlg, QObject::tr("Trusted Package Publisher Keys"),
                    QObject::tr("Built-in official keys cannot be revoked."));
                return;
            }
            const QString keyId = table->item(row, 1)->text();
            (void)zelyrachess::packages::revokePackageKey(packageTrustStorePath(), keyId);
            reload();
        });
        QObject::connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        dlg.exec();
    }
    void trustPackagePublisherKey() {
        const auto path = QFileDialog::getOpenFileName(this, QObject::tr("Trust package publisher key"), {},
            QObject::tr("ZelyraChess publisher keys (*.zkey *.json);;All files (*)"));
        if (path.isEmpty()) return;
        if (packageTrustStorePath().isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Publisher key storage unavailable"), QObject::tr("A writable application data directory is not available."));
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 16 * 1024) {
            QMessageBox::warning(this, QObject::tr("Invalid publisher key"), QObject::tr("The publisher key file could not be read or is too large."));
            return;
        }
        QJsonParseError parseError;
        const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
        const auto object = document.object();
        const auto keyId = object.value(QStringLiteral("keyId")).toString();
        const auto encoded = object.value(QStringLiteral("publicKey")).toString().toLatin1();
        const auto publicKey = QByteArray::fromBase64(encoded, QByteArray::AbortOnBase64DecodingErrors);
        if (parseError.error != QJsonParseError::NoError || !document.isObject() || keyId.isEmpty() ||
            publicKey.size() != 32 || publicKey.toBase64() != encoded) {
            QMessageBox::warning(this, QObject::tr("Invalid publisher key"), QObject::tr("The file must contain a keyId and a raw 32-byte Ed25519 publicKey in Base64."));
            return;
        }
        if (zelyrachess::packages::officialPackageKeys().contains(keyId)) {
            QMessageBox::information(this, QObject::tr("Publisher key"), QObject::tr("The ZelyraChess publisher key is included in the application."));
            return;
        }
        const auto fingerprint = zelyrachess::packages::packageKeyFingerprint(publicKey);
        bool fingerprintAccepted = false;
        const auto confirmation = QInputDialog::getText(this, QObject::tr("Confirm publisher fingerprint"),
            QObject::tr("Compare the fingerprint with the publisher's independent value. Key %1: %2. Enter the exact fingerprint to continue:").arg(keyId, fingerprint),
            QLineEdit::Normal, {}, &fingerprintAccepted);
        if (!fingerprintAccepted) return;
        const auto trusted = zelyrachess::packages::trustPackageKey(packageTrustStorePath(), keyId, publicKey, confirmation);
        if (!trusted) {
            QMessageBox::warning(this, QObject::tr("Publisher key not trusted"), trusted.error);
            return;
        }
        statusBar()->showMessage(QObject::tr("Trusted package publisher key %1").arg(keyId), 5000);
    }
    void revokePackagePublisherKey() {
        if (packageTrustStorePath().isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Publisher key storage unavailable"), QObject::tr("A writable application data directory is not available."));
            return;
        }
        const auto trusted = zelyrachess::packages::loadTrustedPackageKeys(packageTrustStorePath());
        if (!trusted) {
            QMessageBox::warning(this, QObject::tr("Package publisher keys"), trusted.error);
            return;
        }
        if (trusted.keys.isEmpty()) {
            QMessageBox::information(this, QObject::tr("Package publisher keys"), QObject::tr("No publisher keys are trusted."));
            return;
        }
        QStringList ids = trusted.keys.keys();
        ids.sort();
        bool accepted = false;
        const auto keyId = QInputDialog::getItem(this, QObject::tr("Revoke publisher key"),
            QObject::tr("Choose a trusted publisher key to revoke:"), ids, 0, false, &accepted);
        if (!accepted) return;
        if (QMessageBox::question(this, QObject::tr("Revoke publisher key"),
                QObject::tr("Packages signed with %1 will no longer be accepted. Continue?").arg(keyId),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        const auto result = zelyrachess::packages::revokePackageKey(packageTrustStorePath(), keyId);
        if (!result) QMessageBox::warning(this, QObject::tr("Could not revoke publisher key"), result.error);
        else statusBar()->showMessage(QObject::tr("Revoked package publisher key %1").arg(keyId), 5000);
    }
    void manageInstalledPackages() {
        if (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) return;
        const auto appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (appData.isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Package storage unavailable"), QObject::tr("A writable application data directory is not available."));
            return;
        }
        const auto dataDirectory = std::filesystem::path((appData + QStringLiteral("/package-store")).toStdString());
        auto* progress = new QProgressDialog(QObject::tr("Reading installed packages…"), QString(), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setCancelButton(nullptr);
        auto* watcher = new QFutureWatcher<zelyrachess::packages::PackageStoreReport>(this);
        packageInstallWatcher_ = watcher;
        QObject::connect(watcher, &QFutureWatcher<zelyrachess::packages::PackageStoreReport>::finished,
                         this, [this, watcher, progress, dataDirectory] {
            zelyrachess::packages::PackageStoreReport report;
            try { report = watcher->result(); }
            catch (const std::exception& error) { report.error = QString::fromUtf8(error.what()); }
            progress->close(); progress->deleteLater(); watcher->deleteLater();
            packageInstallWatcher_ = nullptr; packageInstallCancellation_.reset();
            if (closeAfterPackageInstall_) {
                closeAfterPackageInstall_ = false;
                QTimer::singleShot(0, this, [this] { close(); });
                return;
            }
            if (!report) { QMessageBox::warning(this, QObject::tr("Could not read installed packages"), report.error); return; }
            if (report.packages.empty()) { QMessageBox::information(this, QObject::tr("Installed packages"), QObject::tr("No data packages are installed.")); return; }
            QStringList choices;
            for (const auto& package : report.packages) {
                choices.push_back(QStringLiteral("%1 — %2 (%3)%4")
                    .arg(package.title, package.version, package.id, package.active ? QObject::tr(" [active]") : QString()));
            }
            bool selected = false;
            const auto selectedText = QInputDialog::getItem(this, QObject::tr("Installed packages"),
                QObject::tr("Select a package version:"), choices, 0, false, &selected);
            if (!selected) return;
            const auto index = choices.indexOf(selectedText);
            if (index < 0 || static_cast<std::size_t>(index) >= report.packages.size()) return;
            const auto package = report.packages[static_cast<std::size_t>(index)];
            QStringList operations{QObject::tr("Activate selected version")};
            if (!package.active) operations.push_back(QObject::tr("Remove selected version"));
            bool operationSelected = false;
            const auto operation = QInputDialog::getItem(this, QObject::tr("Package version"),
                QObject::tr("Choose an action:"), operations, 0, false, &operationSelected);
            if (!operationSelected) return;
            const bool remove = operation == QObject::tr("Remove selected version");
            if (remove && databaseBatchAnalyzer_ && databaseBatchAnalyzer_->busy()) {
                QMessageBox::information(this, QObject::tr("Database analysis running"), QObject::tr("Wait for database analysis to finish before removing this package."));
                return;
            }
            if (remove && QFileInfo(selectedDatabasePath_).absoluteFilePath() == QFileInfo(
                    QString::fromStdString(package.databasePath.string())).absoluteFilePath()) {
                QMessageBox::information(this, QObject::tr("Package database is selected"), QObject::tr("Select another database before removing this package version."));
                return;
            }
            if (remove && QMessageBox::question(this, QObject::tr("Remove package version?"),
                    QObject::tr("Remove %1 version %2 from this computer?").arg(package.title, package.version),
                    QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
            auto* operationProgress = new QProgressDialog(remove ? QObject::tr("Removing package version…") : QObject::tr("Checking package database…"),
                QString(), 0, 0, this);
            operationProgress->setWindowModality(Qt::WindowModal);
            operationProgress->setMinimumDuration(0);
            operationProgress->setCancelButton(nullptr);
            auto* operationWatcher = new QFutureWatcher<zelyrachess::packages::PackageStoreReport>(this);
            packageInstallWatcher_ = operationWatcher;
            const auto id = package.id;
            const auto version = package.version;
            QObject::connect(operationWatcher, &QFutureWatcher<zelyrachess::packages::PackageStoreReport>::finished,
                             this, [this, operationWatcher, operationProgress, package, remove] {
                zelyrachess::packages::PackageStoreReport result;
                try { result = operationWatcher->result(); }
                catch (const std::exception& error) { result.error = QString::fromUtf8(error.what()); }
                operationProgress->close(); operationProgress->deleteLater(); operationWatcher->deleteLater();
                packageInstallWatcher_ = nullptr;
                if (closeAfterPackageInstall_) {
                    closeAfterPackageInstall_ = false;
                    QTimer::singleShot(0, this, [this] { close(); });
                    return;
                }
                if (!result) { QMessageBox::warning(this, QObject::tr("Package operation failed"), result.error); return; }
                if (remove) {
                    const auto path = QFileInfo(QString::fromStdString(package.databasePath.string())).absoluteFilePath();
                    databaseCatalog_.removeAll(path);
                    if (settings_) settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
                    if (selectedDatabasePath_.isEmpty() || !QFileInfo::exists(selectedDatabasePath_)) {
                        selectedDatabasePath_ = databaseCatalog_.isEmpty() ? QString() : databaseCatalog_.last();
                        if (settings_) settings_->setValue(QStringLiteral("database/selectedPath"), selectedDatabasePath_);
                    }
                    updateDatabaseMenu();
                    statusBar()->showMessage(QObject::tr("Package version removed."), 5000);
                } else {
                    addDatabaseToCatalog(QString::fromStdString(package.databasePath.string()));
                    statusBar()->showMessage(QObject::tr("Package version activated."), 5000);
                }
                if (!result.warning.isEmpty()) QMessageBox::warning(this, QObject::tr("Package operation warning"), result.warning);
            });
            operationWatcher->setFuture(QtConcurrent::run([dataDirectory, id, version, remove] {
                return remove ? zelyrachess::packages::removePackageVersion(dataDirectory, id, version)
                              : zelyrachess::packages::activatePackageVersion(dataDirectory, id, version);
            }));
            operationProgress->show();
        });
        watcher->setFuture(QtConcurrent::run([dataDirectory] {
            return zelyrachess::packages::installedPackages(dataDirectory);
        }));
        progress->show();
    }

    void browsePackageCatalog(bool useOfficialCatalog = false) {
        using namespace zelyrachess::packages;
        if ((packageCatalogWatcher_ && packageCatalogWatcher_->isRunning()) ||
            (packageDownloadWatcher_ && packageDownloadWatcher_->isRunning()) ||
            (optionalTablebaseWatcher_ && optionalTablebaseWatcher_->isRunning()) ||
            (optionalTablebaseRemovalWatcher_ && optionalTablebaseRemovalWatcher_->isRunning())) return;
        QUrl url = officialPackageCatalogUrl();
        if (!useOfficialCatalog) {
            const auto previous = settings_ ? settings_->value(QStringLiteral("packages/catalogUrl"), url.toString()).toString()
                                            : url.toString();
            bool accepted = false;
            const auto text = QInputDialog::getText(this, QObject::tr("Open package catalog"),
                QObject::tr("Catalog HTTPS address:"), QLineEdit::Normal, previous, &accepted).trimmed();
            if (!accepted || text.isEmpty()) return;
            url = QUrl(text, QUrl::StrictMode);
            if (!url.isValid() || url.scheme() != QStringLiteral("https") || url.host().isEmpty() ||
                !url.userInfo().isEmpty() || url.hasFragment()) {
                QMessageBox::warning(this, QObject::tr("Invalid catalog address"), QObject::tr("Catalog URL must use HTTPS and may not include credentials or a fragment."));
                return;
            }
            if (settings_) settings_->setValue(QStringLiteral("packages/catalogUrl"), url.toString());
        }
        const bool official = url == officialPackageCatalogUrl();
        auto* progress = new QProgressDialog(QObject::tr("Loading package catalog…"), QObject::tr("Cancel"), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setAutoClose(false);
        progress->setAutoReset(false);
        auto* watcher = new QFutureWatcher<zelyrachess::packages::CatalogFetchResult>(this);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        packageCatalogWatcher_ = watcher;
        packageNetworkCancellation_ = cancelled;
        QObject::connect(progress, &QProgressDialog::canceled, this, [cancelled, progress] {
            cancelled->store(true, std::memory_order_relaxed);
            progress->setLabelText(QObject::tr("Canceling catalog request…"));
            progress->setCancelButton(nullptr);
        });
        QObject::connect(watcher, &QFutureWatcher<zelyrachess::packages::CatalogFetchResult>::finished,
                         this, [this, watcher, progress, official] {
            zelyrachess::packages::CatalogFetchResult result;
            try { result = watcher->result(); }
            catch (const std::exception& error) { result.error = QString::fromUtf8(error.what()); }
            progress->close(); progress->deleteLater(); watcher->deleteLater();
            packageCatalogWatcher_ = nullptr; packageNetworkCancellation_.reset();
            if (closeAfterPackageNetwork_) {
                closeAfterPackageNetwork_ = false;
                QTimer::singleShot(0, this, [this] { close(); });
                return;
            }
            if (!result) {
                if (!result.error.contains(QStringLiteral("canceled"), Qt::CaseInsensitive))
                    QMessageBox::warning(this, QObject::tr("Could not load package catalog"), result.error);
                return;
            }
            if (result.catalog->packages.empty()) {
                QMessageBox::information(this, QObject::tr("Package catalog"), QObject::tr("This catalog contains no packages."));
                return;
            }
            QStringList choices;
            for (const auto& package : result.catalog->packages)
                choices.push_back(QStringLiteral("%1 — %2 (%3)").arg(package.title, package.version, package.id));
            bool selected = false;
            const auto choice = QInputDialog::getItem(this, result.catalog->name,
                QObject::tr("Select a package to download:"), choices, 0, false, &selected);
            if (!selected) return;
            const auto index = choices.indexOf(choice);
            if (index < 0 || static_cast<std::size_t>(index) >= result.catalog->packages.size()) return;
            const auto package = result.catalog->packages[static_cast<std::size_t>(index)];
            if (!package.minimumApplicationVersion.isEmpty() &&
                QVersionNumber::fromString(QCoreApplication::applicationVersion()) <
                    QVersionNumber::fromString(package.minimumApplicationVersion)) {
                QMessageBox::information(this, QObject::tr("Package catalog"),
                    QObject::tr("This package requires ZelyraChess %1 or later.").arg(package.minimumApplicationVersion));
                return;
            }
            const auto downloadSize = QLocale().formattedDataSize(static_cast<qint64>(package.archiveSize));
            auto details = QObject::tr("Publisher: %1\nLicense: %2\nGames: %3\nDownload size: %4\n\nThe package signature and source license will be checked before installation.")
                .arg(package.publisher, package.licenseSpdx).arg(package.gameCount).arg(downloadSize);
            if (package.uncompressedSize > 0) {
                const auto extractedSize = QLocale().formattedDataSize(static_cast<qint64>(package.uncompressedSize));
                details += QObject::tr("\n\nInstallation needs %1 for extracted files and additional space for the game database.")
                    .arg(extractedSize);
            }
            if (!package.sourceUrl.isEmpty()) details += QObject::tr("\n\nSource: %1").arg(package.sourceUrl.toDisplayString());
            if (QMessageBox::question(this, QObject::tr("Download package?"), details,
                    QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
            startCatalogPackageDownload(package, official);
        });
        progress->show();
        watcher->setFuture(QtConcurrent::run([url, cancelled, official] {
            return zelyrachess::packages::fetchPackageCatalog(url, {},
                [cancelled] { return cancelled->load(std::memory_order_relaxed); }, !official);
        }));
    }

    void startCatalogPackageDownload(const zelyrachess::packages::CatalogPackage& package, bool official) {
        const auto cacheRoot = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        const auto cache = QDir(cacheRoot).filePath(QStringLiteral("package-downloads"));
        if (cacheRoot.isEmpty() || !QDir().mkpath(cache)) {
            QMessageBox::warning(this, QObject::tr("Package download unavailable"), QObject::tr("Could not create the package download cache."));
            return;
        }
        const auto path = QDir(cache).filePath(package.id + QLatin1Char('-') + package.version + QStringLiteral(".zcp"));
        auto* progress = new QProgressDialog(QObject::tr("Downloading %1…").arg(package.title), QObject::tr("Cancel"), 0, 100, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setAutoClose(false);
        progress->setAutoReset(false);
        auto* watcher = new QFutureWatcher<zelyrachess::packages::PackageDownloadResult>(this);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        packageDownloadWatcher_ = watcher;
        packageNetworkCancellation_ = cancelled;
        QObject::connect(progress, &QProgressDialog::canceled, this, [cancelled, progress] {
            cancelled->store(true, std::memory_order_relaxed);
            progress->setLabelText(QObject::tr("Canceling package download…"));
            progress->setCancelButton(nullptr);
        });
        QObject::connect(watcher, &QFutureWatcher<zelyrachess::packages::PackageDownloadResult>::finished,
                         this, [this, watcher, progress, package, official] {
            zelyrachess::packages::PackageDownloadResult result;
            try { result = watcher->result(); }
            catch (const std::exception& error) { result.error = QString::fromUtf8(error.what()); }
            progress->close(); progress->deleteLater(); watcher->deleteLater();
            packageDownloadWatcher_ = nullptr; packageNetworkCancellation_.reset();
            if (closeAfterPackageNetwork_) {
                closeAfterPackageNetwork_ = false;
                QTimer::singleShot(0, this, [this] { close(); });
                return;
            }
            if (!result) {
                if (!result.error.contains(QStringLiteral("canceled"), Qt::CaseInsensitive))
                    QMessageBox::warning(this, QObject::tr("Package download failed"), result.error);
                return;
            }
            const auto verifiedSize = QFileInfo(result.savedPath).size();
            if (verifiedSize < 0 || static_cast<quint64>(verifiedSize) != package.archiveSize) {
                QMessageBox::warning(this, QObject::tr("Package download failed"), QObject::tr("Downloaded package size changed before installation."));
                return;
            }
            installDataPackage(result.savedPath, package, official);
        });
        progress->show();
        watcher->setFuture(QtConcurrent::run([package, path, cancelled, progress, official] {
            return zelyrachess::packages::downloadCatalogPackage(package, path,
                [cancelled] { return cancelled->load(std::memory_order_relaxed); },
                [progress, cancelled](const zelyrachess::packages::PackageDownloadProgress& event) {
                    QMetaObject::invokeMethod(progress, [progress, cancelled, event] {
                        if (cancelled->load(std::memory_order_relaxed)) return;
                        const auto percent = event.total == 0 ? 0 : static_cast<int>(
                            std::min<long double>(100.0L, static_cast<long double>(event.received) * 100.0L / event.total));
                        progress->setLabelText(QObject::tr("Downloaded %1 of %2 MiB")
                            .arg(static_cast<double>(event.received) / (1024.0 * 1024.0), 0, 'f', 1)
                            .arg(static_cast<double>(event.total) / (1024.0 * 1024.0), 0, 'f', 1));
                        progress->setValue(percent);
                    }, Qt::QueuedConnection);
                }, {.allowRedirects = !official, .resume = true});
        }));
    }

    void installDataPackage(const QString& selectedArchive = {},
                            std::optional<zelyrachess::packages::CatalogPackage> catalogEntry = std::nullopt,
                            bool official = false) {
        if (packageInstallWatcher_ && packageInstallWatcher_->isRunning()) return;
        const auto archive = selectedArchive.isEmpty()
            ? QFileDialog::getOpenFileName(this, QObject::tr("Install data package"), {},
                QObject::tr("ZelyraChess data packages (*.zcp);;All files (*)"))
            : selectedArchive;
        if (archive.isEmpty()) return;
        auto trustedKeys = zelyrachess::packages::officialPackageKeys();
        if (!official) {
            const auto additional = zelyrachess::packages::loadTrustedPackageKeys(packageTrustStorePath());
            if (!additional) {
                QMessageBox::warning(this, QObject::tr("Could not load trusted publisher keys"), additional.error);
                return;
            }
            for (auto it = additional.keys.cbegin(); it != additional.keys.cend(); ++it)
                if (!trustedKeys.contains(it.key())) trustedKeys.insert(it.key(), it.value());
        }
        QFile sourceRegistryFile(QStringLiteral(":/zelyrachess/packages/data-sources.json"));
        if (!sourceRegistryFile.open(QIODevice::ReadOnly)) {
            QMessageBox::warning(this, QObject::tr("Data source registry unavailable"), QObject::tr("The reviewed data source registry could not be loaded."));
            return;
        }
        const auto sourceRegistry = zelyrachess::packages::parseDataSourceRegistry(sourceRegistryFile.readAll());
        if (!sourceRegistry) {
            QMessageBox::warning(this, QObject::tr("Data source registry invalid"), sourceRegistry.error);
            return;
        }
        const auto dataDirectory = std::filesystem::path(
            (QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/package-store")).toStdString());
        if (QStandardPaths::writableLocation(QStandardPaths::AppDataLocation).isEmpty()) {
            QMessageBox::warning(this, QObject::tr("Package storage unavailable"), QObject::tr("A writable application data directory is not available."));
            return;
        }
        auto* progress = new QProgressDialog(QObject::tr("Verifying and installing package…"), QObject::tr("Cancel"), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setAutoClose(false);
        progress->setAutoReset(false);
        auto* watcher = new QFutureWatcher<zelyrachess::packages::PackageStoreReport>(this);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        packageInstallWatcher_ = watcher;
        packageInstallCancellation_ = cancelled;
        QObject::connect(progress, &QProgressDialog::canceled, this, [cancelled, progress] {
            cancelled->store(true, std::memory_order_relaxed);
            progress->setLabelText(QObject::tr("Canceling package installation…"));
            progress->setCancelButton(nullptr);
        });
        QObject::connect(watcher, &QFutureWatcher<zelyrachess::packages::PackageStoreReport>::finished,
                         this, [this, watcher, progress] {
            zelyrachess::packages::PackageStoreReport result;
            try { result = watcher->result(); }
            catch (const std::exception& error) { result.error = QString::fromUtf8(error.what()); }
            progress->close();
            progress->deleteLater();
            packageInstallWatcher_ = nullptr;
            packageInstallCancellation_.reset();
            if (result) {
                if (!result.packages.empty() && result.packages.back().active)
                    addDatabaseToCatalog(QString::fromStdString(result.packages.back().databasePath.string()));
                statusBar()->showMessage(QObject::tr("Data package installed."), 7000);
                if (!result.warning.isEmpty()) QMessageBox::warning(this, QObject::tr("Package installed with a warning"), result.warning);
            } else if (!result.error.contains(QStringLiteral("cancel"), Qt::CaseInsensitive)) {
                QMessageBox::warning(this, QObject::tr("Package installation failed"), result.error);
            }
            watcher->deleteLater();
            if (closeAfterPackageInstall_) {
                closeAfterPackageInstall_ = false;
                QTimer::singleShot(0, this, [this] { close(); });
            }
        });
        progress->show();
        const auto archivePath = std::filesystem::path(archive.toStdString());
        packageInstallWatcher_->setFuture(QtConcurrent::run([archivePath, trustedKeys, sourceRegistry,
                dataDirectory, cancelled, progress, catalogEntry = std::move(catalogEntry)] {
            try {
                const auto reportProgress = [progress, cancelled](const zelyrachess::packages::PackageInstallProgress& event) {
                    QMetaObject::invokeMethod(progress, [progress, cancelled, event] {
                        if (cancelled->load(std::memory_order_relaxed)) {
                            progress->setLabelText(QObject::tr("Canceling package installation…"));
                            return;
                        }
                        quint64 completed = event.completed;
                        quint64 total = event.total;
                        switch (event.stage) {
                        case zelyrachess::packages::PackageInstallProgress::Stage::Verifying:
                            progress->setLabelText(QObject::tr("Verifying package…"));
                            break;
                        case zelyrachess::packages::PackageInstallProgress::Stage::Extracting:
                            progress->setLabelText(QObject::tr("Extracting package files…"));
                            break;
                        case zelyrachess::packages::PackageInstallProgress::Stage::Importing:
                            progress->setLabelText(QObject::tr("Importing games: %1 of %2")
                                .arg(event.completed).arg(event.total));
                            break;
                        case zelyrachess::packages::PackageInstallProgress::Stage::Finalizing:
                            progress->setLabelText(QObject::tr("Finalizing package installation…"));
                            completed = total;
                            break;
                        }
                        if (total == 0) progress->setRange(0, 0);
                        else {
                            progress->setRange(0, 100);
                            const auto percentage = static_cast<int>(std::min<long double>(100.0L,
                                static_cast<long double>(completed) * 100.0L / static_cast<long double>(total)));
                            progress->setValue(percentage);
                        }
                    }, Qt::QueuedConnection);
                };
                zelyrachess::packages::PackageInstallOptions installOptions;
                installOptions.catalogEntry = catalogEntry;
                installOptions.pgnImport.classifyEco = builtinEcoClassifier();
                return zelyrachess::packages::installPgnPackage(archivePath, trustedKeys, sourceRegistry,
                    dataDirectory, installOptions,
                    [cancelled] { return cancelled->load(std::memory_order_relaxed); }, reportProgress);
            } catch (const std::exception& error) {
                zelyrachess::packages::PackageStoreReport failed;
                failed.error = QString::fromUtf8(error.what());
                return failed;
            }
        }));
    }

    static std::shared_ptr<const zelyrachess::opening::OpeningCatalog> builtinOpeningCatalog() {
        struct State {
            std::once_flag loadOnce;
            std::shared_ptr<const zelyrachess::opening::OpeningCatalog> catalog;
        };
        static const auto state = std::make_shared<State>();
        std::call_once(state->loadOnce, [] {
            constexpr std::array<const char*, 5> parts{"a", "b", "c", "d", "e"};
            std::vector<std::string> source;
            source.reserve(parts.size());
            for (const auto* part : parts) {
                QFile file(QStringLiteral(":/zelyrachess/openings/") + QString::fromLatin1(part) + QStringLiteral(".tsv"));
                if (!file.open(QIODevice::ReadOnly) || file.size() < 0 || file.size() > 4 * 1024 * 1024) return;
                const auto bytes = file.readAll();
                if (bytes.size() != file.size()) return;
                source.push_back(bytes.toStdString());
            }
            std::vector<std::string_view> sections;
            sections.reserve(source.size());
            for (const auto& text : source) sections.push_back(text);
            zelyrachess::opening::OpeningCatalogError error;
            auto parsed = zelyrachess::opening::OpeningCatalog::fromTsvSections(sections, &error);
            if (parsed) state->catalog = std::make_shared<zelyrachess::opening::OpeningCatalog>(std::move(*parsed));
        });
        return state->catalog;
    }

    static std::function<std::optional<std::string>(const zelyrachess::chess::Position&,
                                                     std::span<const zelyrachess::chess::Move>)>
    builtinEcoClassifier() {
        return [](const zelyrachess::chess::Position& initial,
                  std::span<const zelyrachess::chess::Move> moves) -> std::optional<std::string> {
            const auto catalog = builtinOpeningCatalog();
            if (!catalog) return std::nullopt;
            const auto match = catalog->classify(initial, moves);
            return match ? std::optional<std::string>(match->eco) : std::nullopt;
        };
    }

    QString ownGamesDatabasePath() const {
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        return directory.isEmpty() ? QString{} : QDir(directory).filePath(QStringLiteral("own-games.sqlite"));
    }
    void ensureOwnGamesDatabaseInCatalog(const QString& path) {
        if (path.isEmpty()) return;
        const auto normalized = QFileInfo(path).canonicalFilePath().isEmpty()
            ? QFileInfo(path).absoluteFilePath() : QFileInfo(path).canonicalFilePath();
        if (!databaseCatalog_.contains(normalized)) databaseCatalog_.push_back(normalized);
        if (selectedDatabasePath_.isEmpty()) selectedDatabasePath_ = normalized;
        if (settings_) {
            settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
            settings_->setValue(QStringLiteral("database/selectedPath"), selectedDatabasePath_);
        }
        updateDatabaseMenu();
    }
    void saveCompletedGame(Board* target, bool manual = false) {
        if (!target) return;
        const auto resultOverride = target == board_ ? clockPgnOutcome_ : std::nullopt;
        const auto resultNodeId = target == board_ ? clockPgnOutcomeNodeId_ : std::nullopt;
        const bool completed = target->game().status().outcome != zelyrachess::game::Outcome::Ongoing || resultOverride.has_value();
        if (!manual && !completed) return;
        const auto generation = target->sessionGeneration();
        const auto savedGeneration = target->property("zelyraOwnGameSavedGeneration");
        if (completed && savedGeneration.isValid() && savedGeneration.toULongLong() == generation) {
            if (manual) statusBar()->showMessage(tr("This game is already stored in Own Games."), 6000);
            return;
        }
        const auto savingGeneration = target->property("zelyraOwnGameSavingGeneration");
        if (completed && savingGeneration.isValid() && savingGeneration.toULongLong() == generation) return;
        if (completed) target->setProperty("zelyraOwnGameSavingGeneration", QVariant::fromValue<qulonglong>(generation));
        const auto databasePath = ownGamesDatabasePath();
        QPointer<Board> guardedTarget(target);
        auto* watcher = new QFutureWatcher<OwnGameSaveResult>(this);
        QObject::connect(watcher, &QFutureWatcher<OwnGameSaveResult>::finished, this, [this, watcher, guardedTarget, generation, manual, completed] {
            const auto result = watcher->result();
            watcher->deleteLater();
            if (completed && guardedTarget && guardedTarget->sessionGeneration() == generation) {
                guardedTarget->setProperty("zelyraOwnGameSavingGeneration", QVariant{});
                if (result.error.isEmpty())
                    guardedTarget->setProperty("zelyraOwnGameSavedGeneration", QVariant::fromValue<qulonglong>(generation));
            }
            if (!result.error.isEmpty()) {
                const auto message = manual ? QWidget::tr("The current game could not be saved to Own Games.")
                    : tr("The completed game could not be saved to your local Own Games database.");
                statusBar()->showMessage(clockResult_.isEmpty() ? message
                    : clockResult_ + QStringLiteral(" · ") + message, clockResult_.isEmpty() ? 12000 : 0);
                return;
            }
            ensureOwnGamesDatabaseInCatalog(result.databasePath);
            if (manual || clockResult_.isEmpty())
                statusBar()->showMessage(result.duplicates > 0
                    ? tr("This game is already stored in Own Games.")
                    : manual ? QWidget::tr("Current game saved to Own Games.") : tr("Completed game saved to Own Games."), 6000);
        });
        watcher->setFuture(QtConcurrent::run([databasePath, game = target->game(), resultOverride, resultNodeId, completed]() mutable {
            OwnGameSaveResult result;
            result.databasePath = databasePath;
            if (databasePath.isEmpty()) {
                result.error = QStringLiteral("No writable application data directory is available.");
                return result;
            }
            const auto directory = QFileInfo(databasePath).absolutePath();
            if (!QDir().mkpath(directory)) {
                result.error = QStringLiteral("Could not create the Own Games directory.");
                return result;
            }
            zelyrachess::notation::PgnError pgnError;
            auto pgn = zelyrachess::notation::formatGamePgn(game, &pgnError, resultOverride, resultNodeId);
            if (!pgn) {
                result.error = QStringLiteral("Could not serialize the completed game as PGN.");
                return result;
            }
            auto parsed = zelyrachess::notation::parsePgn(*pgn);
            if (!parsed || !parsed.game) {
                result.error = QStringLiteral("The generated game PGN failed validation.");
                return result;
            }
            const auto updateTag = [&parsed](std::string_view name, std::string value) {
                const auto existing = std::ranges::find(parsed.game->tags, name, &zelyrachess::notation::PgnTag::name);
                if (existing == parsed.game->tags.end()) parsed.game->tags.push_back({std::string(name), std::move(value)});
                else existing->value = std::move(value);
            };
            updateTag("Event", "ZelyraChess local game");
            updateTag("Site", "Local");
            updateTag("Date", QDate::currentDate().toString(QStringLiteral("yyyy.MM.dd")).toStdString());
            if (completed) parsed.game->tags.push_back({"ZelyraGameId", QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString()});
            pgn = zelyrachess::notation::formatPgn(*parsed.game, &pgnError);
            if (!pgn) {
                result.error = QStringLiteral("Could not prepare the game PGN for storage.");
                return result;
            }
            QTemporaryFile temporary(QDir::temp().filePath(QStringLiteral("zelyrachess-own-XXXXXX.pgn")));
            if (!temporary.open()) {
                result.error = QStringLiteral("Could not stage the game for database import.");
                return result;
            }
            const auto bytes = QByteArray::fromStdString(*pgn);
            if (temporary.write(bytes) != bytes.size() || !temporary.flush()) {
                result.error = QStringLiteral("Could not write the staged game PGN.");
                return result;
            }
            const auto pgnPath = QFile::encodeName(temporary.fileName());
            temporary.close();
            const auto databaseBytes = QFile::encodeName(databasePath);
            zelyrachess::database::Database database;
            if (const auto error = database.open(std::filesystem::path(databaseBytes.constData()))) {
                result.error = QString::fromStdString(error->message);
                return result;
            }
            zelyrachess::database::PgnImportOptions options;
            options.batchSize = 1;
            options.maxErrorEntries = 1;
            options.classifyEco = builtinEcoClassifier();
            const auto report = database.importPgnFile(std::filesystem::path(pgnPath.constData()), options);
            if (report.fatalError || report.gamesRejected != 0 || report.gamesImported + report.duplicates != 1) {
                result.error = QString::fromStdString(report.fatalError
                    ? report.fatalError->message : std::string("The completed PGN was rejected by the database importer."));
                return result;
            }
            result.imported = report.gamesImported;
            result.duplicates = report.duplicates;
            return result;
        }));
    }
    static PgnGameBuildResult readDatabaseGame(const QString& path, std::int64_t id) {
        zelyrachess::database::Database database;
        const auto encodedPath = QFile::encodeName(path);
        if (const auto error = database.openReadOnly(std::filesystem::path(encodedPath.constData())))
            return {std::nullopt, QString::fromStdString(error->message)};
        auto pgn = database.gamePgn(id);
        if (pgn.error) return {std::nullopt, QString::fromStdString(pgn.error->message)};
        return buildGameFromPgn(pgn.pgn);
    }

    void showGameSearch() {
        if (auto* existing = findChild<QDialog*>(QStringLiteral("gameSearchDialog"))) {
            existing->raise();
            existing->activateWindow();
            return;
        }
        auto* dialog = new zelyrachess::ui::GameSearchDialog(databaseCatalog_, ownGamesDatabasePath(), selectedDatabasePath_, settings_, this);
        const QString posDbPath = selectedDatabasePath_.isEmpty() ? ownGamesDatabasePath() : selectedDatabasePath_;
        if (!posDbPath.isEmpty() && board_) {
            auto* posTab = new zelyrachess::ui::PositionSearchDialog(posDbPath, board_->currentPosition(), dialog);
            posTab->setWindowFlags(Qt::Widget);
            connect(posTab, &QDialog::accepted, this, [this, dialog, posTab] {
                const auto selected = posTab->selectedPosition();
                if (!selected) return;
                QString error;
                if (!openGameInNewTab(zelyrachess::game::Game(*selected), &error))
                    QMessageBox::information(this, tr("Open position"), error);
                dialog->close();
            });
            connect(posTab, &QDialog::rejected, dialog, &QDialog::close);
            dialog->attachPositionSearchTab(posTab, QObject::tr("Position, Material & Moves"));
        }
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(dialog, &QDialog::accepted, this, [this, dialog] {
            auto selected = dialog->selectedGames();
            if (selected.isEmpty()) return;
            const auto requested = selected.size();
            const int available = 32 - tabs_->count();
            if (selected.size() > available) selected.resize(available);
            if (selected.isEmpty()) {
                statusBar()->showMessage(tr("Close a game tab before loading more games."), 5000);
                return;
            }
            using LoadedGames = std::vector<PgnGameBuildResult>;
            auto* watcher = new QFutureWatcher<LoadedGames>(this);
            connect(watcher, &QFutureWatcher<LoadedGames>::finished, this, [this, watcher, requested] {
                auto games = watcher->result();
                watcher->deleteLater();
                QString firstError;
                int opened = 0;
                for (auto& result : games) {
                    if (result.game && openGameInNewTab(std::move(*result.game), &result.error)) ++opened;
                    else if (firstError.isEmpty()) firstError = result.error;
                }
                if (!firstError.isEmpty()) QMessageBox::warning(this, tr("Could not load game"), firstError);
                statusBar()->showMessage(tr("Opened %1 of %2 selected games.").arg(opened).arg(requested), 5000);
            });
            watcher->setFuture(QtConcurrent::run([selected = std::move(selected)] {
                LoadedGames games;
                games.reserve(selected.size());
                for (const auto& game : selected) games.push_back(readDatabaseGame(game.path, game.gameId));
                return games;
            }));
        });
        dialog->show();
    }

    void showOwnGames() {
        const auto databasePath = ownGamesDatabasePath();
        auto* dialog = new QDialog(this);
        zelyrachess::ui::enableDialogMaximizing(*dialog);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(tr("Own games"));
        dialog->setMinimumSize(720, 440);
        auto* layout = new QVBoxLayout(dialog);
        auto* summary = new QLabel(tr("Completed games are saved automatically in this private local database."), dialog);
        summary->setWordWrap(true);
        layout->addWidget(summary);
        auto* table = new QTableWidget(0, 5, dialog);
        table->setObjectName(QStringLiteral("ownGamesTable"));
        table->setHorizontalHeaderLabels({tr("Date"), tr("White"), tr("Black"), tr("Result"), tr("Event")});
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
        layout->addWidget(table, 1);
        auto* buttons = new QHBoxLayout;
        auto* load = new QPushButton(tr("Load game"), dialog);
        load->setObjectName(QStringLiteral("loadOwnGameButton"));
        auto* close = new QPushButton(tr("Close"), dialog);
        load->setEnabled(false);
        buttons->addWidget(load);
        buttons->addStretch(1);
        buttons->addWidget(close);
        layout->addLayout(buttons);
        const auto selectedGameId = [table]() -> std::int64_t {
            const int row = table->currentRow();
            const auto* item = row >= 0 ? table->item(row, 0) : nullptr;
            return item ? item->data(Qt::UserRole).toLongLong() : 0;
        };
        QObject::connect(table, &QTableWidget::itemSelectionChanged, dialog, [table, load] {
            load->setEnabled(table->currentRow() >= 0);
        });
        QObject::connect(table, &QTableWidget::itemDoubleClicked, dialog, [load] { load->click(); });
        QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);
        QObject::connect(load, &QPushButton::clicked, dialog, [this, dialog, table, load, selectedGameId, databasePath] {
            const auto id = selectedGameId();
            if (id <= 0) return;
            table->setEnabled(false);
            load->setEnabled(false);
            auto* watcher = new QFutureWatcher<PgnGameBuildResult>(dialog);
            QObject::connect(watcher, &QFutureWatcher<PgnGameBuildResult>::finished, dialog,
                [this, dialog, table, load, watcher] {
                    auto result = watcher->result();
                    watcher->deleteLater();
                    table->setEnabled(true);
                    load->setEnabled(table->currentRow() >= 0);
                    if (!result.game) {
                        QMessageBox::warning(this, tr("Could not load game"),
                            result.error.isEmpty() ? tr("The selected game could not be read from Own Games.") : result.error);
                        return;
                    }
                    QString error;
                    if (!openGameInNewTab(std::move(*result.game), &error)) {
                        QMessageBox::information(this, tr("Could not load game"), error);
                        return;
                    }
                    statusBar()->showMessage(tr("Own game loaded in a new tab."), 5000);
                    dialog->accept();
                });
            watcher->setFuture(QtConcurrent::run([databasePath, id] {
                return readDatabaseGame(databasePath, id);
            }));
        });
        auto* listWatcher = new QFutureWatcher<OwnGameListResult>(dialog);
        QObject::connect(listWatcher, &QFutureWatcher<OwnGameListResult>::finished, dialog,
            [table, summary, load, listWatcher] {
                auto result = listWatcher->result();
                listWatcher->deleteLater();
                if (!result.error.isEmpty() || result.report.error) {
                    summary->setText(tr("Own Games could not be opened. Check the local database file."));
                    return;
                }
                for (const auto& game : result.report.games) {
                    const int row = table->rowCount();
                    table->insertRow(row);
                    QString date = QStringLiteral("—");
                    if (game.playedOn) {
                        const auto parsedDate = QDate::fromString(QString::fromStdString(*game.playedOn), Qt::ISODate);
                        if (parsedDate.isValid()) date = QLocale().toString(parsedDate, QLocale::ShortFormat);
                    }
                    auto* dateItem = new QTableWidgetItem(date);
                    dateItem->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(game.id));
                    table->setItem(row, 0, dateItem);
                    table->setItem(row, 1, new QTableWidgetItem(game.white ? QString::fromStdString(*game.white) : QStringLiteral("?")));
                    table->setItem(row, 2, new QTableWidgetItem(game.black ? QString::fromStdString(*game.black) : QStringLiteral("?")));
                    table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(game.result)));
                    table->setItem(row, 4, new QTableWidgetItem(game.event ? QString::fromStdString(*game.event) : QStringLiteral("—")));
                }
                summary->setText(result.report.totalMatches == 0
                    ? tr("No completed games have been saved yet.")
                    : tr("Showing %1 of %2 saved games.").arg(static_cast<qulonglong>(result.report.games.size()))
                        .arg(static_cast<qlonglong>(result.report.totalMatches)));
                if (table->rowCount() > 0) table->selectRow(0);
                else load->setEnabled(false);
            });
        if (databasePath.isEmpty()) {
            summary->setText(tr("A writable application data directory is not available."));
        } else if (!QFileInfo::exists(databasePath)) {
            summary->setText(tr("No completed games have been saved yet."));
        } else {
            listWatcher->setFuture(QtConcurrent::run([databasePath] {
                OwnGameListResult result;
                const auto encodedPath = QFile::encodeName(databasePath);
                zelyrachess::database::Database database;
                if (database.openReadOnly(std::filesystem::path(encodedPath.constData()))) {
                    result.error = QStringLiteral("Could not open database.");
                    return result;
                }
                zelyrachess::database::GameSearchOptions options;
                options.limit = 250;
                result.report = database.searchGames(options);
                return result;
            }));
        }
        dialog->resize(880, 560);
        dialog->open();
    }
    void updateDatabaseMenu() {
        if (!databaseMenu_) return;
        // QMenu::clear() does not delete submenus created via addMenu(); retire the old ones
        // so they neither leak nor shadow the freshly built submenus.
        const auto staleSubMenus = databaseMenu_->findChildren<QMenu*>(QString(), Qt::FindDirectChildrenOnly);
        databaseMenu_->clear();
        for (auto* stale : staleSubMenus) {
            if (stale == dataPackagesSubMenu_) continue;
            stale->setObjectName(QString());
            stale->setParent(nullptr);
            stale->deleteLater();
        }
        if (!ownGamesAction_) {
            ownGamesAction_ = new QAction(this);
            ownGamesAction_->setObjectName(QStringLiteral("actionOwnGames"));
            QObject::connect(ownGamesAction_, &QAction::triggered, this, [this] { showOwnGames(); });
            prepareOpponentAction_ = new QAction(this);
            prepareOpponentAction_->setObjectName(QStringLiteral("actionPrepareAgainstOpponent"));
            QObject::connect(prepareOpponentAction_, &QAction::triggered, this, [this] { prepareAgainstOpponent(); });
            localLibraryAction_ = new QAction(this);
            localLibraryAction_->setObjectName(QStringLiteral("actionLocalDataLibrary"));
            QObject::connect(localLibraryAction_, &QAction::triggered, this, [this] { showLocalDataLibrary(); });
            positionIndexAction_ = new QAction(this);
            positionIndexAction_->setObjectName(QStringLiteral("actionUpdatePositionIndex"));
            QObject::connect(positionIndexAction_, &QAction::triggered, this, [this] { updateSelectedPositionIndex(); });
        }
        ownGamesAction_->setText(QObject::tr("Own games…"));
        databaseMenu_->addAction(ownGamesAction_);
        auto* search = databaseMenu_->addAction(QObject::tr("Search database (games, positions & moves)…"), this, [this] { showGameSearch(); });
        search->setObjectName(QStringLiteral("actionSearchGames"));
        localLibraryAction_->setText(QObject::tr("Local data library…"));
        databaseMenu_->addAction(localLibraryAction_);
        databaseMenu_->addSeparator();

        auto* playersMenu = databaseMenu_->addMenu(QObject::tr("Players & preparation"));
        playersMenu->setObjectName(QStringLiteral("menuDatabasePlayers"));
        auto* encyclopedia = playersMenu->addAction(QObject::tr("Player encyclopedia & statistics…"), this, [this] {
            const QString targetPath = selectedDatabasePath_.isEmpty() ? ownGamesDatabasePath() : selectedDatabasePath_;
            if (targetPath.isEmpty()) return;
            if (playerEncyclopediaDialog_) {
                playerEncyclopediaDialog_->showNormal();
                playerEncyclopediaDialog_->raise();
                playerEncyclopediaDialog_->activateWindow();
                return;
            }
            playerEncyclopediaDialog_ = new zelyrachess::ui::PlayerEncyclopediaDialog(targetPath, nullptr);
            playerEncyclopediaDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
            playerEncyclopediaDialog_->setWindowModality(Qt::NonModal);
            playerEncyclopediaDialog_->setWindowFlag(Qt::Window, true);
            QObject::connect(this, &QObject::destroyed, playerEncyclopediaDialog_, &QWidget::close);
            playerEncyclopediaDialog_->show();
            playerEncyclopediaDialog_->raise();
            playerEncyclopediaDialog_->activateWindow();
        });
        encyclopedia->setObjectName(QStringLiteral("actionPlayerEncyclopedia"));
        prepareOpponentAction_->setText(QWidget::tr("Prepare against an opponent…"));
        playersMenu->addAction(prepareOpponentAction_);

        auto* adminMenu = databaseMenu_->addMenu(QObject::tr("Administration & maintenance"));
        adminMenu->setObjectName(QStringLiteral("menuDatabaseAdmin"));
        auto* registry = adminMenu->addAction(QObject::tr("Database registry…"), this, [this] {
            zelyrachess::ui::DatabaseRegistryDialog dialog(databaseCatalog_, selectedDatabasePath_,
                ownGamesDatabasePath(), settings_, this);
            if (dialog.exec() != QDialog::Accepted || dialog.selectedDatabase().isEmpty()) return;
            selectDatabase(dialog.selectedDatabase());
        });
        registry->setObjectName(QStringLiteral("actionDatabaseRegistry"));
        auto* manager = adminMenu->addAction(QObject::tr("Database manager & maintenance…"), this, [this] {
            const QString targetPath = selectedDatabasePath_.isEmpty() ? ownGamesDatabasePath() : selectedDatabasePath_;
            if (targetPath.isEmpty()) return;
            if (databaseManagerDialog_) {
                databaseManagerDialog_->showNormal();
                databaseManagerDialog_->raise();
                databaseManagerDialog_->activateWindow();
                return;
            }
            databaseManagerDialog_ = new zelyrachess::ui::DatabaseManagerDialog(
                targetPath, [this] { updateDatabaseMenu(); }, nullptr);
            databaseManagerDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
            databaseManagerDialog_->setWindowModality(Qt::NonModal);
            databaseManagerDialog_->setWindowFlag(Qt::Window, true);
            QObject::connect(this, &QObject::destroyed, databaseManagerDialog_, &QWidget::close);
            databaseManagerDialog_->show();
            databaseManagerDialog_->raise();
            databaseManagerDialog_->activateWindow();
        });
        manager->setObjectName(QStringLiteral("actionDatabaseManager"));
        auto* cleanup = adminMenu->addAction(QObject::tr("Duplicates & data cleanup…"), this, [this] {
            const QString targetPath = selectedDatabasePath_.isEmpty() ? ownGamesDatabasePath() : selectedDatabasePath_;
            if (targetPath.isEmpty()) return;
            if (duplicateCleanupDialog_) {
                duplicateCleanupDialog_->showNormal();
                duplicateCleanupDialog_->raise();
                duplicateCleanupDialog_->activateWindow();
                return;
            }
            QStringList allDbs = databaseCatalog_;
            const QString ownPath = ownGamesDatabasePath();
            if (!ownPath.isEmpty() && !allDbs.contains(ownPath)) allDbs.prepend(ownPath);
            duplicateCleanupDialog_ = new zelyrachess::ui::DuplicateCleanupDialog(
                targetPath, [this] { updateDatabaseMenu(); }, nullptr, allDbs);
            duplicateCleanupDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
            duplicateCleanupDialog_->setWindowModality(Qt::NonModal);
            duplicateCleanupDialog_->setWindowFlag(Qt::Window, true);
            QObject::connect(this, &QObject::destroyed, duplicateCleanupDialog_, &QWidget::close);
            duplicateCleanupDialog_->show();
            duplicateCleanupDialog_->raise();
            duplicateCleanupDialog_->activateWindow();
        });
        cleanup->setObjectName(QStringLiteral("actionDuplicateCleanup"));
        positionIndexAction_->setText(QObject::tr("Update position index…"));
        positionIndexAction_->setEnabled(!databaseCatalog_.isEmpty() && !positionIndexRunning_);
        adminMenu->addAction(positionIndexAction_);
        adminMenu->addSeparator();
        adminMenu->addAction(QObject::tr("Add database to library…"), this, [this] {
            const auto path = QFileDialog::getOpenFileName(this, tr("Add database to library"),
                selectedDatabasePath_, tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
            if (!path.isEmpty()) addDatabaseToCatalog(path);
        });

        using FileOperation = zelyrachess::ui::DatabaseFileOperation;
        auto* files = databaseMenu_->addMenu(QObject::tr("Database files"));
        files->setObjectName(QStringLiteral("menuDatabaseFiles"));
        files->addAction(QObject::tr("New database…"), this, [this] { manageDatabaseFile(FileOperation::Create); });
        auto* copy = files->addAction(QObject::tr("Copy selected database…"), this, [this] {
            manageDatabaseFile(FileOperation::Copy);
        });
        auto* backup = files->addAction(QObject::tr("Back up selected database…"), this, [this] {
            manageDatabaseFile(FileOperation::Backup);
        });
        files->addAction(QObject::tr("Restore backup to a new file…"), this, [this] {
            manageDatabaseFile(FileOperation::Restore);
        });
        auto* rename = files->addAction(tr("Rename registered collection…"), this, [this] { switchCollectionFile(false); });
        auto* replace = files->addAction(tr("Replace registered collection from backup…"), this, [this] { switchCollectionFile(true); });
        auto* undo = files->addAction(tr("Undo last collection file change"), this, [this] { undoCollectionFileChange(); });
        const auto activeFile = QFileInfo(selectedDatabasePath_).canonicalFilePath();
        const bool maySwitch = settings_ && !activeFile.isEmpty() &&
            activeFile != QFileInfo(ownGamesDatabasePath()).canonicalFilePath();
        rename->setEnabled(maySwitch);
        replace->setEnabled(maySwitch);
        undo->setEnabled(settings_ && !settings_->value(QStringLiteral("database/fileChanges_v1")).toList().isEmpty());
        auto* compare = files->addAction(tr("Compare with another database…"), this, [this] { previewDatabaseComparison(); });
        compare->setEnabled(!selectedDatabasePath_.isEmpty());
        copy->setEnabled(!selectedDatabasePath_.isEmpty());
        backup->setEnabled(!selectedDatabasePath_.isEmpty());

        if (!dataPackagesSubMenu_) {
            dataPackagesSubMenu_ = new QMenu(this);
            dataPackagesSubMenu_->setObjectName(QStringLiteral("dataPackagesSubMenu"));
        }
        dataPackagesSubMenu_->setTitle(QObject::tr("Data packages & keys"));
        dataPackagesSubMenu_->clear();
        if (installDataPackageAction_) dataPackagesSubMenu_->addAction(installDataPackageAction_);
        if (managePackagesAction_) dataPackagesSubMenu_->addAction(managePackagesAction_);
        if (browsePackageCatalogAction_) {
            browsePackageCatalogAction_->setText(QObject::tr("Custom package catalog (URL)…"));
            dataPackagesSubMenu_->addAction(browsePackageCatalogAction_);
        }
        dataPackagesSubMenu_->addSeparator();
        if (viewTrustedPackageKeysAction_) dataPackagesSubMenu_->addAction(viewTrustedPackageKeysAction_);
        if (trustPackageKeyAction_) dataPackagesSubMenu_->addAction(trustPackageKeyAction_);
        if (revokePackageKeyAction_) dataPackagesSubMenu_->addAction(revokePackageKeyAction_);
        databaseMenu_->addMenu(dataPackagesSubMenu_);
        databaseMenu_->addSeparator();
        for (const auto& path : databaseCatalog_) {
            auto* action = databaseMenu_->addAction(QFileInfo(path).fileName().isEmpty() ? path : QFileInfo(path).fileName());
            action->setCheckable(true);
            action->setChecked(path == selectedDatabasePath_);
            action->setToolTip(path);
            QObject::connect(action, &QAction::triggered, this, [this, path] { selectDatabase(path); });
        }
        if (!databaseCatalog_.isEmpty()) {
            databaseMenu_->addSeparator();
            databaseMenu_->addAction(QObject::tr("Remove selected database from library"), this, [this] {
                if (selectedDatabasePath_.isEmpty()) return;
                databaseCatalog_.removeAll(selectedDatabasePath_);
                selectedDatabasePath_ = databaseCatalog_.isEmpty() ? QString() : databaseCatalog_.last();
                if (settings_) {
                    settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
                    settings_->setValue(QStringLiteral("database/selectedPath"), selectedDatabasePath_);
                }
                QTimer::singleShot(0, this, [this] { updateDatabaseMenu(); });
            });
        }
    }
    void selectDatabase(const QString& path) {
        selectedDatabasePath_ = path;
        if (settings_) settings_->setValue(QStringLiteral("database/selectedPath"), path);
        for (auto* item : databaseMenu_->actions())
            if (item->isCheckable()) item->setChecked(item->toolTip() == selectedDatabasePath_);
        statusBar()->showMessage(QObject::tr("Selected database: %1").arg(path), 5000);
    }

    void manageDatabaseFile(zelyrachess::ui::DatabaseFileOperation operation) {
        using FileOperation = zelyrachess::ui::DatabaseFileOperation;
        if (databaseFileRunning_) return;
        const auto filter = QObject::tr("ZelyraChess databases (*.sqlite *.db);;All files (*)");
        QString source;
        if (operation == FileOperation::Restore)
            source = QFileDialog::getOpenFileName(this, QObject::tr("Choose a database backup"), {}, filter);
        else if (operation != FileOperation::Create)
            source = selectedDatabasePath_;
        if (operation != FileOperation::Create && source.isEmpty()) return;
        const auto directory = source.isEmpty() ? QString{} : QFileInfo(source).absolutePath();
        const auto destination = QFileDialog::getSaveFileName(this, QObject::tr("Choose a new database file"),
            directory, filter, nullptr, QFileDialog::DontConfirmOverwrite);
        if (destination.isEmpty()) return;
        if (QFileInfo::exists(destination) || QFileInfo(destination).isSymLink()) {
            QMessageBox::information(this, QObject::tr("Database files"),
                QObject::tr("The destination must be a new database file."));
            return;
        }
        QMessageBox confirm(QMessageBox::Question, QObject::tr("Create database file?"), {},
                            QMessageBox::Yes | QMessageBox::Cancel, this);
        confirm.setTextFormat(Qt::PlainText);
        confirm.setText(source.isEmpty()
            ? QObject::tr("Create an empty database at %1?").arg(destination)
            : QObject::tr("Read the database at %1 and write a verified copy to %2?").arg(source, destination));
        confirm.setDefaultButton(QMessageBox::Cancel);
        if (confirm.exec() != QMessageBox::Yes) return;

        databaseFileRunning_ = true;
        auto* progress = new QProgressDialog(QObject::tr("Preparing database file…"), {}, 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setCancelButton(nullptr);
        auto* watcher = new QFutureWatcher<QString>(this);
        QObject::connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, progress, source, destination, operation] {
            databaseFileRunning_ = false;
            progress->close();
            progress->deleteLater();
            watcher->deleteLater();
            QString error;
            try { error = watcher->result(); }
            catch (const std::exception& failure) { error = QString::fromUtf8(failure.what()); }
            if (!error.isEmpty()) {
                QMessageBox::warning(this, QObject::tr("Database file could not be created"), error);
                return;
            }
            if (operation != FileOperation::Backup) {
                if (!source.isEmpty()) carryCollectionMetadata(source, QFileInfo(destination).canonicalFilePath());
                addDatabaseToCatalog(destination);
            }
            statusBar()->showMessage(QObject::tr("Database file created."), 5000);
        });
        watcher->setFuture(QtConcurrent::run([operation, source, destination] {
            return zelyrachess::ui::writeNewDatabaseFile(operation, source, destination);
        }));
        progress->show();
    }

    void carryCollectionMetadata(const QString& source, const QString& destination) {
        if (!settings_ || destination.isEmpty()) return;
        const auto key = QLatin1String(zelyrachess::ui::registryMetadataKey);
        auto records = settings_->value(key).toMap();
        const auto existing = records.value(QFileInfo(source).canonicalFilePath());
        if (existing.isValid()) {
            records.insert(destination, existing);
            settings_->setValue(key, records);
        }
    }

    void switchCollectionFile(bool fromBackup) {
        if (!settings_ || databaseFileRunning_) return;
        const auto previous = selectedDatabasePath_;
        if (!QFileInfo(previous).isFile() ||
            QFileInfo(previous).canonicalFilePath() == QFileInfo(ownGamesDatabasePath()).canonicalFilePath()) return;
        const auto filter = tr("ZelyraChess databases (*.sqlite *.db);;All files (*)");
        const auto source = fromBackup ? QFileDialog::getOpenFileName(this, tr("Choose a database backup"), {}, filter) : previous;
        if (source.isEmpty()) return;
        const auto destination = QFileDialog::getSaveFileName(this, tr("Choose a new database file"),
            QFileInfo(previous).absolutePath(), filter, nullptr, QFileDialog::DontConfirmOverwrite);
        if (destination.isEmpty()) return;
        if (QFileInfo::exists(destination) || QFileInfo(destination).isSymLink()) {
            QMessageBox::information(this, tr("Change collection file"), tr("The destination must be a new database file."));
            return;
        }
        QMessageBox confirm(QMessageBox::Question, tr("Change collection file?"), {},
                            QMessageBox::Yes | QMessageBox::Cancel, this);
        confirm.setTextFormat(Qt::PlainText);
        confirm.setText(tr("Create a verified SQLite snapshot from %1 at %2 and use it in the registry? "
            "The previous file %3 stays on disk for undo.").arg(source, destination, previous));
        confirm.setDefaultButton(QMessageBox::Cancel);
        if (confirm.exec() != QMessageBox::Yes) return;
        databaseFileRunning_ = true;
        auto* progress = new QProgressDialog(tr("Preparing database file…"), {}, 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        progress->setCancelButton(nullptr);
        auto* watcher = new QFutureWatcher<QString>(this);
        QObject::connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, progress, previous, destination] {
            databaseFileRunning_ = false;
            progress->close();
            progress->deleteLater();
            watcher->deleteLater();
            const auto failure = watcher->result();
            if (!failure.isEmpty()) { QMessageBox::warning(this, tr("Change collection file"), failure); return; }
            const auto index = databaseCatalog_.indexOf(previous);
            const auto next = QFileInfo(destination).canonicalFilePath();
            if (index < 0 || next.isEmpty() || databaseCatalog_.contains(next)) return;
            auto history = settings_->value(QStringLiteral("database/fileChanges_v1")).toList();
            history.append(QVariantMap{{QStringLiteral("from"), previous}, {QStringLiteral("to"), next},
                {QStringLiteral("at"), QDateTime::currentDateTimeUtc()}});
            if (history.size() > 32) history.removeFirst();
            settings_->setValue(QStringLiteral("database/fileChanges_v1"), history);
            carryCollectionMetadata(previous, next);
            databaseCatalog_[index] = next;
            settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
            selectDatabase(next);
            settings_->sync();
            updateDatabaseMenu();
            statusBar()->showMessage(tr("Collection file changed. The previous file is available for undo."), 8000);
        });
        watcher->setFuture(QtConcurrent::run([source, destination, fromBackup] {
            using Operation = zelyrachess::ui::DatabaseFileOperation;
            return zelyrachess::ui::writeNewDatabaseFile(fromBackup ? Operation::Restore : Operation::Copy, source, destination);
        }));
        progress->show();
    }

    void undoCollectionFileChange() {
        if (!settings_ || databaseFileRunning_) return;
        const auto key = QStringLiteral("database/fileChanges_v1");
        auto history = settings_->value(key).toList();
        if (history.isEmpty()) return;
        const auto entry = history.last().toMap();
        const auto from = entry.value(QStringLiteral("from")).toString();
        const auto to = entry.value(QStringLiteral("to")).toString();
        const auto index = databaseCatalog_.indexOf(to);
        if (index < 0 || !QFileInfo(from).isFile() || databaseCatalog_.contains(from)) {
            QMessageBox::information(this, tr("Undo collection file change"),
                tr("The registry or previous file has changed since this operation."));
            return;
        }
        databaseCatalog_[index] = from;
        history.removeLast();
        settings_->setValue(key, history);
        settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
        selectDatabase(from);
        settings_->sync();
        QTimer::singleShot(0, this, [this] { updateDatabaseMenu(); });
    }

    void previewDatabaseComparison() {
        if (selectedDatabasePath_.isEmpty()) return;
        const auto first = selectedDatabasePath_;
        const auto second = QFileDialog::getOpenFileName(this, tr("Choose a database to compare"), {},
            tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
        if (second.isEmpty()) return;
        auto* progress = new QProgressDialog(tr("Comparing databases…"), tr("Cancel"), 0, 0, this);
        progress->setWindowModality(Qt::WindowModal);
        auto stop = std::make_shared<std::atomic_bool>(false);
        connect(progress, &QProgressDialog::canceled, this, [stop] { stop->store(true, std::memory_order_relaxed); });
        using Report = zelyrachess::database::DatabaseComparisonReport;
        auto* watcher = new QFutureWatcher<Report>(this);
        connect(watcher, &QFutureWatcher<Report>::finished, this, [this, progress, watcher, first, second] {
            progress->close();
            progress->deleteLater();
            watcher->deleteLater();
            const auto report = watcher->result();
            if (report.cancelled) return;
            if (report.error) {
                QMessageBox::warning(this, tr("Compare databases"), QString::fromStdString(report.error->message));
                return;
            }
            QDialog dialog(this);
            zelyrachess::ui::enableDialogMaximizing(dialog);
            dialog.setWindowTitle(tr("Database comparison preview"));
            dialog.resize(780, 500);
            auto* layout = new QVBoxLayout(&dialog);
            auto* summary = new QLabel(tr("%1 · %2 games\n%3 · %4 games")
                .arg(first).arg(report.leftGames).arg(second).arg(report.rightGames), &dialog);
            summary->setTextFormat(Qt::PlainText);
            layout->addWidget(summary);
            auto* table = new QTableWidget(static_cast<int>(report.matches.size()), 3, &dialog);
            table->setHorizontalHeaderLabels({tr("First database game ID"), tr("Second database game ID"), tr("Match")});
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            for (int row = 0; row < table->rowCount(); ++row) {
                const auto& match = report.matches[static_cast<std::size_t>(row)];
                table->setItem(row, 0, new QTableWidgetItem(QString::number(match.leftId)));
                table->setItem(row, 1, new QTableWidgetItem(QString::number(match.rightId)));
                table->setItem(row, 2, new QTableWidgetItem(match.identicalPgn ? tr("Identical PGN") : tr("Same metadata, different PGN")));
            }
            layout->addWidget(table, 1);
            const auto note = report.truncated ? tr("Showing the first 250 candidates. No games were changed.")
                                               : tr("%1 candidates. No games were changed.").arg(report.matches.size());
            layout->addWidget(new QLabel(note, &dialog));
            auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            layout->addWidget(buttons);
            dialog.exec();
        });
        watcher->setFuture(QtConcurrent::run([a = QFile::encodeName(first), b = QFile::encodeName(second), stop] {
            return zelyrachess::database::compareGameDatabases(a.constData(), b.constData(), *stop);
        }));
        progress->show();
    }

    void showLocalDataLibrary() {
        const auto dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (dataPath.isEmpty()) return;
        const QDir root(QDir(dataPath).filePath("library"));
        if (!root.mkpath("openings") || !root.mkpath("tablebases") || !root.mkpath("games") || !root.mkpath("positions")) {
            QMessageBox::warning(this, QWidget::tr("Local data library"), QWidget::tr("Could not create the local library folders."));
            return;
        }
        using Library = zelyrachess::ui::LocalLibraryDialog;
        Library dialog(root, this);
        if (dialog.exec() != QDialog::Accepted) return;
        switch (dialog.action()) {
        case Library::Action::Online: browseOnlineDataLibrary(root); return;
        case Library::Action::SignedPackages: browsePackageCatalog(true); return;
        case Library::Action::SaveCurrent: saveCompletedGame(board_, true); return;
        case Library::Action::ViewOwn: showOwnGames(); return;
        case Library::Action::OpenRegistry: {
            zelyrachess::ui::DatabaseRegistryDialog reg(databaseCatalog_, selectedDatabasePath_,
                ownGamesDatabasePath(), settings_, this);
            if (reg.exec() == QDialog::Accepted && !reg.selectedDatabase().isEmpty()) {
                selectDatabase(reg.selectedDatabase());
            }
            return;
        }
        case Library::Action::ImportOwn: {
            const auto source = QFileDialog::getOpenFileName(this, QWidget::tr("Import own PGN…"), {},
                QWidget::tr("PGN files (*.pgn);;All files (*)"));
            const auto destination = ownGamesDatabasePath();
            if (!source.isEmpty() && !destination.isEmpty()) importLibraryPgn(source, destination);
            return;
        }
        case Library::Action::Use:
            if (const auto item = dialog.selectedEntry()) useLibraryEntry(*item);
            return;
        }
    }
    void useLibraryEntry(const zelyrachess::ui::LocalLibraryDialog::Entry& item) {
        using Library = zelyrachess::ui::LocalLibraryDialog;
        switch (item.kind) {
        case Library::Kind::Book:
            showOpeningWorkspace(false, item.path);
            break;
        case Library::Kind::Tablebase: {
            auto paths = tablebasePaths_;
            paths.removeAll(item.path);
            paths.prepend(item.path);
            applyTablebasePaths(std::move(paths));
            statusBar()->showMessage(QWidget::tr("Syzygy tablebases added from the library."), 7000);
            break;
        }
        case Library::Kind::Database:
            addDatabaseToCatalog(item.path);
            statusBar()->showMessage(tr("Selected database: %1").arg(item.path), 5000);
            break;
        case Library::Kind::Pgn:
            importLibraryPgn(item.path);
            break;
        case Library::Kind::Epd:
            showTrainingStudio(item.path);
            break;
        }
    }
    struct OnlineLibraryProgress {
        std::atomic_bool cancelled{false};
        std::atomic<quint64> received{0};
        std::atomic<quint64> total{0};
    };
    template<class Work, class Complete>
    void runOnlineLibraryJob(const QString& label, Work work, Complete complete) {
        if (onlineLibraryRunning_) return;
        onlineLibraryRunning_ = true;
        auto* progress = new QProgressDialog(label, tr("Cancel"), 0, 0, this);
        zelyrachess::ui::enableDialogMaximizing(*progress);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        progress->setAutoClose(false);
        progress->setAutoReset(false);
        const auto state = std::make_shared<OnlineLibraryProgress>();
        const auto stop = [state] { state->cancelled.store(true); };
        QObject::connect(progress, &QProgressDialog::canceled, this, stop);
        QObject::connect(progress, &QObject::destroyed, stop);
        auto* timer = new QTimer(progress);
        QObject::connect(timer, &QTimer::timeout, progress, [state, progress] {
            const auto total = state->total.load();
            if (total == 0) return;
            progress->setRange(0, 1000);
            progress->setValue(static_cast<int>(std::min(total, state->received.load()) * 1000 / total));
        });
        timer->start(100);
        using Result = std::invoke_result_t<Work, OnlineLibraryProgress&>;
        auto* watcher = new QFutureWatcher<Result>(this);
        QObject::connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, timer, progress, state, complete] {
            onlineLibraryRunning_ = false;
            const bool cancelled = state->cancelled.load();
            timer->stop();
            progress->hide();
            progress->deleteLater();
            watcher->deleteLater();
            if (cancelled) return;
            try {
                const auto result = watcher->result();
                if (!result) QMessageBox::warning(this, QWidget::tr("Online catalog"), result.error());
                else complete(*result);
            } catch (const std::exception& error) {
                QMessageBox::warning(this, QWidget::tr("Online catalog"), QString::fromUtf8(error.what()));
            }
        });
        watcher->setFuture(QtConcurrent::run([work, state] { return work(*state); }));
        progress->show();
    }
    void browseOnlineDataLibrary(const QDir& root) {
        using namespace zelyrachess::packages;
        runOnlineLibraryJob(QWidget::tr("Loading the ZelyraChess catalog…"), [](OnlineLibraryProgress& state) {
            return fetchLibraryCatalog([&state] { return state.cancelled.load(); });
        }, [this, root](const std::vector<LibraryDataset>& datasets) {
            zelyrachess::ui::OnlineLibraryDialog dialog(datasets, this);
            if (dialog.exec() != QDialog::Accepted || !dialog.selectedDataset()) return;
            const auto dataset = *dialog.selectedDataset();
            runOnlineLibraryJob(QWidget::tr("Downloading and verifying the dataset…"), [root, dataset](OnlineLibraryProgress& state) {
                return installLibraryDataset(root, dataset, [&state] { return state.cancelled.load(); },
                    [&state](const auto& progress) {
                        state.total.store(progress.total);
                        state.received.store(progress.received);
                    });
            }, [this, dataset](const QString& path) {
                using LocalKind = zelyrachess::ui::LocalLibraryDialog::Kind;
                switch (dataset.kind) {
                case LibraryKind::Book: useLibraryEntry({LocalKind::Book, path}); break;
                case LibraryKind::Tablebase: useLibraryEntry({LocalKind::Tablebase, path}); break;
                case LibraryKind::Pgn: {
                    if (settings_) {
                        const auto key = QStringLiteral("database/librarySourceMetadata_v1");
                        auto sources = settings_->value(key).toMap();
                        const QFileInfo file(path);
                        const auto entry = std::ranges::find(dataset.files, file.fileName(), &LibraryAsset::name);
                        QVariantMap metadata{{QStringLiteral("source"), dataset.source.toString()},
                            {QStringLiteral("license"), dataset.license},
                            {QStringLiteral("retrievedAt"), file.lastModified().toUTC().toString(Qt::ISODate)}};
                        if (entry != dataset.files.end())
                            metadata.insert(QStringLiteral("checksum"), QStringLiteral("SHA-256 %1").arg(QString::fromLatin1(entry->sha256)));
                        sources.insert(file.canonicalFilePath(), metadata);
                        settings_->setValue(key, sources);
                    }
                    useLibraryEntry({LocalKind::Pgn, path});
                    break;
                }
                case LibraryKind::Epd: useLibraryEntry({LocalKind::Epd, path}); break;
                }
            });
        });
    }
    void importLibraryPgn(const QString& source, const QString& ownDestination = {}) {
        if (libraryImportRunning_) return;
        int maximum = 0;
        if (ownDestination.isEmpty()) {
            bool accepted = false;
            maximum = QInputDialog::getInt(this, QWidget::tr("Import PGN from library"),
                QWidget::tr("Maximum source games to read. Enter 0 to import the whole file."), 25000, 0, 1000000000, 1000, &accepted);
            if (!accepted) return;
        }
        const QFileInfo input(source);
        const auto suffix = maximum == 0 ? QString{} : QStringLiteral("-first-%1").arg(maximum);
        const auto destination = ownDestination.isEmpty()
            ? input.dir().filePath(input.completeBaseName().left(60) + suffix + QStringLiteral(".sqlite")) : ownDestination;
        runLibraryPgnImport(source, destination, maximum, true);
    }

    void runLibraryPgnImport(const QString& source, const QString& destination, int maximum, bool preview) {
        if (QFileInfo(destination).isSymLink()) {
            QMessageBox::warning(this, QWidget::tr("Import PGN from library"), QWidget::tr("The target database is a symbolic link."));
            return;
        }
        const auto fileName = QFileInfo(source).fileName();
        const auto title = preview ? tr("Preparing a preview of %1…").arg(fileName)
                                   : QWidget::tr("Importing %1 into the library…").arg(fileName);
        auto* progress = new QProgressDialog(title, tr("Cancel"), 0, 0, this);
        zelyrachess::ui::enableDialogMaximizing(*progress);
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        auto percent = std::make_shared<std::atomic_int>(-1);
        const auto stop = [cancelled] { cancelled->store(true, std::memory_order_relaxed); };
        QObject::connect(progress, &QProgressDialog::canceled, this, stop);
        QObject::connect(progress, &QObject::destroyed, stop);
        using Report = zelyrachess::database::PgnImportReport;
        auto* watcher = new QFutureWatcher<Report>(this);
        auto* refresh = new QTimer(progress);
        QObject::connect(refresh, &QTimer::timeout, progress, [progress, percent] {
            const int value = percent->load(std::memory_order_relaxed);
            if (value >= 0) {
                if (progress->maximum() == 0) progress->setRange(0, 1000);
                progress->setValue(value);
            }
        });
        refresh->start(200);
        libraryImportRunning_ = true;
        QObject::connect(watcher, &QFutureWatcher<Report>::finished, this,
            [this, watcher, progress, refresh, source, destination, maximum, preview] {
            libraryImportRunning_ = false;
            refresh->stop();
            progress->close();
            progress->deleteLater();
            watcher->deleteLater();
            try {
                const auto report = watcher->result();
                if (report.fatalError) {
                    QMessageBox::warning(this, QWidget::tr("Import PGN from library"), QString::fromStdString(report.fatalError->message));
                    return;
                }
                QStringList issues;
                for (const auto& issue : report.errors)
                    issues.append(tr("Game %1, byte %2: %3").arg(issue.gameNumber).arg(issue.byteOffset)
                        .arg(QString::fromStdString(issue.message)));
                if (report.omittedErrors) issues.append(tr("%1 additional messages omitted.").arg(report.omittedErrors));
                if (preview) {
                    if (report.cancelled) return;
                    QMessageBox confirm(QMessageBox::Question, tr("PGN import preview"), {},
                        QMessageBox::Yes | QMessageBox::Cancel, this);
                    confirm.setObjectName(QStringLiteral("pgnImportPreview"));
                    confirm.setTextFormat(Qt::PlainText);
                    confirm.setText(tr("Source: %1\nDestination: %2\nSample: %3 valid, %4 rejected, %5 duplicates. Import or resume?")
                        .arg(source, destination).arg(report.gamesImported).arg(report.gamesRejected).arg(report.duplicates));
                    if (!issues.isEmpty()) confirm.setDetailedText(issues.join(QLatin1Char('\n')));
                    confirm.setDefaultButton(QMessageBox::Cancel);
                    if (confirm.exec() == QMessageBox::Yes) runLibraryPgnImport(source, destination, maximum, false);
                    return;
                }
                if (report.gamesImported || report.duplicates || report.resumedGames) {
                    if (settings_) {
                        const auto sources = settings_->value(QStringLiteral("database/librarySourceMetadata_v1")).toMap();
                        const auto metadata = sources.value(QFileInfo(source).canonicalFilePath()).toMap();
                        const auto target = QFileInfo(destination).canonicalFilePath();
                        if (!metadata.isEmpty() && !target.isEmpty()) {
                            const auto key = QLatin1String(zelyrachess::ui::registryMetadataKey);
                            auto entries = settings_->value(key).toMap();
                            auto record = entries.value(target).toMap();
                            for (auto it = metadata.cbegin(); it != metadata.cend(); ++it)
                                if (record.value(it.key()).toString().isEmpty()) record.insert(it.key(), it.value());
                            entries.insert(target, record);
                            settings_->setValue(key, entries);
                        }
                    }
                    addDatabaseToCatalog(destination);
                }
                if (report.resumedGames && !report.gamesSeen && !report.cancelled) {
                    statusBar()->showMessage(tr("This source has already been imported."), 10000);
                    return;
                }
                const auto message = report.cancelled
                    ? QWidget::tr("Import cancelled. %1 imported, %2 duplicates, %3 rejected.")
                    : QWidget::tr("Import finished. %1 imported, %2 duplicates, %3 rejected.");
                statusBar()->showMessage(message.arg(report.gamesImported).arg(report.duplicates).arg(report.gamesRejected), 10000);
                if (!issues.isEmpty()) {
                    QMessageBox log(QMessageBox::Information, tr("PGN import log"), {},
                                    QMessageBox::Ok, this);
                    log.setText(message.arg(report.gamesImported).arg(report.duplicates).arg(report.gamesRejected));
                    log.setDetailedText(issues.join(QLatin1Char('\n')));
                    log.exec();
                }
            } catch (const std::exception& error) {
                QMessageBox::warning(this, QWidget::tr("Import PGN from library"), QString::fromUtf8(error.what()));
            }
        });
        watcher->setFuture(QtConcurrent::run([source = QFile::encodeName(source).toStdString(),
                                              target = QFile::encodeName(destination).toStdString(), maximum, preview, cancelled, percent] {
            zelyrachess::database::Database database;
            std::optional<QTemporaryDir> staging;
            std::filesystem::path targetPath(target);
            if (preview) {
                staging.emplace();
                if (!staging->isValid()) {
                    Report report;
                    report.fatalError = zelyrachess::database::DatabaseError{zelyrachess::database::ErrorCode::InvalidPath,
                        0, "Could not create a temporary database for the preview."};
                    return report;
                }
                targetPath = QFile::encodeName(staging->filePath(QStringLiteral("preview.sqlite"))).toStdString();
            }
            std::error_code directoryError;
            std::filesystem::create_directories(targetPath.parent_path(), directoryError);
            if (directoryError) {
                Report report;
                report.fatalError = zelyrachess::database::DatabaseError{zelyrachess::database::ErrorCode::InvalidPath,
                    directoryError.value(), directoryError.message()};
                return report;
            }
            if (const auto error = database.open(targetPath)) { Report report; report.fatalError = error; return report; }
            zelyrachess::database::PgnImportOptions options;
            options.maximumGames = preview ? static_cast<std::size_t>(maximum == 0 ? 10 : std::min(maximum, 10))
                                           : static_cast<std::size_t>(maximum);
            options.shouldCancel = [cancelled](std::size_t) { return cancelled->load(std::memory_order_relaxed); };
            options.resume = !preview;
            if (!preview) options.progress = [percent](std::uint64_t committed, std::uint64_t total) {
                if (total)
                    percent->store(static_cast<int>(1000.0 * static_cast<double>(committed) / static_cast<double>(total)),
                                   std::memory_order_relaxed);
            };
            const auto report = database.importPgnFile(source, options);
            database.close();
            return report;
        }));
        progress->show();
    }
    void updateSelectedPositionIndex() {
        if (positionIndexRunning_) return;
        const auto databasePath = selectedDatabasePath_;
        if (!QFileInfo(databasePath).isFile()) {
            statusBar()->showMessage(QWidget::tr("Select a local chess database first."), 5000);
            return;
        }
        auto* progress = new QProgressDialog(QWidget::tr("Indexing positions in %1…").arg(QFileInfo(databasePath).fileName()),
                                              tr("Cancel"), 0, 0, this);
        zelyrachess::ui::enableDialogMaximizing(*progress);
        progress->setWindowTitle(QWidget::tr("Position index"));
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        const auto stop = [cancelled] { cancelled->store(true, std::memory_order_relaxed); };
        QObject::connect(progress, &QProgressDialog::canceled, this, stop);
        QObject::connect(progress, &QObject::destroyed, stop);

        using Report = zelyrachess::database::PositionIndexReport;
        auto* watcher = new QFutureWatcher<Report>(this);
        positionIndexRunning_ = true;
        positionIndexAction_->setEnabled(false);
        QObject::connect(watcher, &QFutureWatcher<Report>::finished, this, [this, watcher, progress] {
            positionIndexRunning_ = false;
            positionIndexAction_->setEnabled(!databaseCatalog_.isEmpty());
            progress->close();
            progress->deleteLater();
            watcher->deleteLater();
            try {
                const auto report = watcher->result();
                if (report.error) {
                    QMessageBox::warning(this, QWidget::tr("Position index"), QString::fromStdString(report.error->message));
                } else {
                    const auto message = report.cancelled
                        ? QWidget::tr("Position indexing cancelled. %1 games indexed and %2 invalid PGNs skipped.")
                        : QWidget::tr("Position index updated. %1 games indexed and %2 invalid PGNs skipped.");
                    statusBar()->showMessage(message.arg(report.gamesIndexed).arg(report.gamesRejected), 8000);
                }
            } catch (const std::exception& error) {
                QMessageBox::warning(this, QWidget::tr("Position index"), QString::fromUtf8(error.what()));
            }
        });
        const auto encoded = QFile::encodeName(databasePath);
        watcher->setFuture(QtConcurrent::run([path = std::filesystem::path(encoded.constData()), cancelled] {
            zelyrachess::database::Database database;
            if (const auto error = database.open(path)) { Report report; report.error = error; return report; }
            zelyrachess::database::PositionIndexOptions options;
            options.shouldCancel = [cancelled](std::size_t) { return cancelled->load(std::memory_order_relaxed); };
            return database.rebuildPositionIndex(options);
        }));
        progress->show();
    }
    void addDatabaseToCatalog(const QString& path) {
        const auto normalized = QFileInfo(path).canonicalFilePath().isEmpty()
            ? QFileInfo(path).absoluteFilePath() : QFileInfo(path).canonicalFilePath();
        if (!databaseCatalog_.contains(normalized)) databaseCatalog_.push_back(normalized);
        selectedDatabasePath_ = normalized;
        if (settings_) {
            settings_->setValue(QStringLiteral("database/catalog"), databaseCatalog_);
            settings_->setValue(QStringLiteral("database/selectedPath"), selectedDatabasePath_);
        }
        updateDatabaseMenu();
    }
    QString databaseAnalysisQueuePath() const {
        return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/database-analysis-queue.json");
    }
    void prepareAgainstOpponent() {
        auto databasePath = selectedDatabasePath_;
        if (databasePath.isEmpty() || !QFileInfo::exists(databasePath)) {
            databasePath = QFileDialog::getOpenFileName(this, tr("Select a chess database"), selectedDatabasePath_,
                tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
            if (databasePath.isEmpty()) return;
            addDatabaseToCatalog(databasePath);
        }
        bool accepted = false;
        const auto opponent = QInputDialog::getText(this, tr("Opponent preparation"),
            tr("Enter the exact player name as it appears in the database:"), QLineEdit::Normal, {}, &accepted);
        if (!accepted || opponent.trimmed().isEmpty()) return;
        const QStringList sides{tr("White"), tr("Black")};
        const auto side = QInputDialog::getItem(this, tr("Your repertoire color"),
            tr("Which color should your repertoire cover?"), sides, 0, false, &accepted);
        if (!accepted) return;
        const auto repertoirePath = QFileDialog::getOpenFileName(this, tr("Open a repertoire PGN"), {},
            tr("PGN files (*.pgn *.txt);;All files (*)"));
        if (repertoirePath.isEmpty()) return;
        QFile repertoireFile(repertoirePath);
        if (!repertoireFile.open(QIODevice::ReadOnly) || repertoireFile.size() > 8 * 1024 * 1024) {
            QMessageBox::warning(this, tr("Opponent preparation"), tr("The repertoire file could not be read or exceeds 8 MiB."));
            return;
        }
        const auto repertoirePgn = repertoireFile.readAll();
        zelyrachess::opening::Repertoire repertoire(QStringLiteral("Personal repertoire").toStdString(),
            side == sides.at(0) ? zelyrachess::opening::RepertoireSide::White : zelyrachess::opening::RepertoireSide::Black);
        zelyrachess::opening::RepertoireError repertoireError;
        if (!repertoire.addPgn(std::string_view(repertoirePgn.constData(), static_cast<std::size_t>(repertoirePgn.size())),
                               &repertoireError)) {
            QMessageBox::warning(this, tr("Invalid repertoire PGN"), QString::fromStdString(repertoireError.message));
            return;
        }

        auto* progress = new QProgressDialog(tr("Reading opponent games and comparing repertoire lines…"),
            tr("Cancel"), 0, 0, this);
        progress->setWindowTitle(tr("Opponent preparation"));
        progress->setWindowModality(Qt::WindowModal);
        progress->setMinimumDuration(0);
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        QObject::connect(progress, &QProgressDialog::canceled, this, [cancelled] {
            cancelled->store(true, std::memory_order_relaxed);
        });
        const auto dbPath = std::filesystem::path(databasePath.toStdString());
        const auto playerName = opponent.trimmed().toStdString();
        auto* watcher = new QFutureWatcher<zelyrachess::analysis::OpponentPreparationTaskReport>(this);
        QObject::connect(watcher, &QFutureWatcher<zelyrachess::analysis::OpponentPreparationTaskReport>::finished,
            this, [this, watcher, progress, opponent] {
                const auto result = watcher->result();
                progress->close();
                progress->deleteLater();
                watcher->deleteLater();
                if (result.cancelled) {
                    statusBar()->showMessage(tr("Opponent preparation cancelled."), 5000);
                    return;
                }
                if (result.error) {
                    QMessageBox::warning(this, tr("Opponent preparation failed"), QString::fromStdString(*result.error));
                    return;
                }
                QString details = tr("Opponent: %1\nGames read: %2\nMatching color: %3\nSkipped games: %4\nInvalid PGNs: %5\nRepertoire gaps: %6")
                    .arg(opponent)
                    .arg(static_cast<qulonglong>(result.gamesVisited))
                    .arg(static_cast<qulonglong>(result.preparation.gamesMatched))
                    .arg(static_cast<qulonglong>(result.preparation.gamesSkipped))
                    .arg(static_cast<qulonglong>(result.invalidPgn))
                    .arg(static_cast<qulonglong>(result.preparation.gaps.size()));
                details += QStringLiteral("\n\n") + tr("Observed replies missing from your repertoire (not engine evaluations):");
                const auto limit = std::min<std::size_t>(result.preparation.gaps.size(), 40);
                for (std::size_t i = 0; i < limit; ++i) {
                    const auto& gap = result.preparation.gaps[i];
                    const auto position = zelyrachess::chess::Position::fromFen(gap.fen);
                    const auto move = position ? zelyrachess::notation::formatUci(*position, gap.move) : std::nullopt;
                    details += QStringLiteral("\n%1  ·  %2  ·  %3 games  ·  W %4 / D %5 / L %6 / ? %7")
                        .arg(QString::fromStdString(move.value_or("?")), QString::fromStdString(gap.fen))
                        .arg(static_cast<qulonglong>(gap.games))
                        .arg(static_cast<qulonglong>(gap.wins))
                        .arg(static_cast<qulonglong>(gap.draws))
                        .arg(static_cast<qulonglong>(gap.losses))
                        .arg(static_cast<qulonglong>(gap.unknown));
                }
                if (result.preparation.gaps.empty())
                    details += QStringLiteral("\n") + tr("No uncovered replies were found in the matching games.");
                if (result.preparation.gaps.size() > limit)
                    details += QStringLiteral("\n") + tr("Showing the first %1 gaps.").arg(static_cast<qulonglong>(limit));
                const auto summary = tr("Analyzed %1 matching games for %2; found %3 repertoire gaps.")
                    .arg(static_cast<qulonglong>(result.preparation.gamesMatched))
                    .arg(opponent)
                    .arg(static_cast<qulonglong>(result.preparation.gaps.size()));
                QMessageBox box(QMessageBox::Information, tr("Opponent preparation"), summary, QMessageBox::Ok, this);
                box.setDetailedText(details);
                box.setMinimumWidth(720);
                box.exec();
            });
        progress->show();
        watcher->setFuture(QtConcurrent::run([dbPath, repertoire = std::move(repertoire), playerName, cancelled]() mutable {
            return zelyrachess::analysis::analyzeOpponentDatabase(dbPath, repertoire, playerName,
                [cancelled] { return cancelled->load(std::memory_order_relaxed); });
        }));
    }
    void analyzeDatabase() {
        if (!databaseBatchAnalyzer_ || databaseBatchAnalyzer_->busy()) return;
        auto databasePath = selectedDatabasePath_;
        if (databasePath.isEmpty() || !QFileInfo::exists(databasePath)) {
            databasePath = QFileDialog::getOpenFileName(this, tr("Select a chess database"), selectedDatabasePath_,
                tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
            if (databasePath.isEmpty()) return;
            addDatabaseToCatalog(databasePath);
        }
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setWindowTitle(tr("Analyze database"));
        auto* form = new QFormLayout(&dialog);
        auto* player = new QLineEdit(&dialog);
        player->setPlaceholderText(tr("Leave empty to analyze all games"));
        auto* searchDepth = new QSpinBox(&dialog);
        searchDepth->setRange(1, 128);
        searchDepth->setValue(depth_ ? depth_->value() : 16);
        auto* lines = new QSpinBox(&dialog);
        lines->setRange(1, 8);
        lines->setValue(analysisMultiPv_ ? analysisMultiPv_->value() : 1);
        form->addRow(tr("Player (either color)"), player);
        form->addRow(tr("Search depth"), searchDepth);
        form->addRow(tr("Principal variations"), lines);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        form->addRow(buttons);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted) return;
        zelyrachess::database::GameSearchOptions filter;
        if (!player->text().trimmed().isEmpty()) filter.playerName = player->text().trimmed().toStdString();
        if (settings_) settings_->setValue(QStringLiteral("database/lastBatchPath"), databasePath);
        if (!databaseBatchAnalyzer_->start(databasePath, databaseAnalysisQueuePath(), std::move(filter),
                                           searchDepth->value(), lines->value())) {
            QMessageBox::warning(this, tr("Database analysis"),
                tr("Add a ready analysis engine and choose valid analysis settings before starting."));
            return;
        }
        if (settings_) {
            settings_->setValue(QStringLiteral("database/batchDepth"), searchDepth->value());
            settings_->setValue(QStringLiteral("database/batchMultiPv"), lines->value());
        }
        analyzeDatabaseAction_->setEnabled(false);
        pauseDatabaseAnalysisAction_->setEnabled(true);
        cancelDatabaseAnalysisAction_->setEnabled(true);
        resumeDatabaseAnalysisAction_->setEnabled(false);
    }
    void resumeDatabaseAnalysis() {
        if (!databaseBatchAnalyzer_ || databaseBatchAnalyzer_->busy()) return;
        auto path = selectedDatabasePath_;
        if (path.isEmpty() || !QFileInfo::exists(path))
            path = QFileDialog::getOpenFileName(this, tr("Select the original database to resume"), {},
                tr("ZelyraChess databases (*.sqlite *.db);;All files (*)"));
        if (path.isEmpty()) return;
        if (settings_) settings_->setValue(QStringLiteral("database/lastBatchPath"), path);
        const auto depth = settings_ ? settings_->value(QStringLiteral("database/batchDepth"), 16).toInt() : 16;
        const auto multiPv = settings_ ? settings_->value(QStringLiteral("database/batchMultiPv"), 1).toInt() : 1;
        if (!databaseBatchAnalyzer_->resumeSaved(path, databaseAnalysisQueuePath(), depth, multiPv)) {
            QMessageBox::warning(this, tr("Database analysis"), tr("The saved queue could not be resumed. Add a ready analysis engine and verify the database."));
            return;
        }
        analyzeDatabaseAction_->setEnabled(false);
        pauseDatabaseAnalysisAction_->setEnabled(true);
        cancelDatabaseAnalysisAction_->setEnabled(true);
        resumeDatabaseAnalysisAction_->setEnabled(false);
    }
    void chooseEngine() {
        using zelyrachess::engine::EngineProfile;
        auto profiles=zelyrachess::engine::detectInstalledEngines();
        if(settings_) {
            for(const auto& saved:zelyrachess::engine::loadSavedProfiles(*settings_)) {
                const auto duplicate=std::find_if(profiles.begin(),profiles.end(),[&](const auto& item) {
                    return QFileInfo(item.program).canonicalFilePath()==QFileInfo(saved.program).canonicalFilePath();
                });
                if(duplicate==profiles.end()) profiles.push_back(saved);
                else if(!saved.name.isEmpty()) duplicate->name=saved.name;
            }
        }
        QStringList labels;
        for(const auto& profile:profiles) labels.push_back(QStringLiteral("%1 (%2)").arg(profile.name,QFileInfo(profile.program).fileName()));
        labels.push_back(tr("Browse for engine…"));
        bool accepted=false;
        const auto selected=QInputDialog::getItem(this,tr("Choose UCI engine"),tr("Installed engines and saved profiles:"),labels,0,false,&accepted);
        if(!accepted) return;
        const auto index=labels.indexOf(selected);
        if(index>=0 && index<profiles.size()) {
            const auto& profile=profiles[index];
            launchEngine(profile.program,profile.arguments,profile.arguments.join(QLatin1Char(' ')));
            return;
        }
        const auto program=QFileDialog::getOpenFileName(this,tr("Choose UCI engine"),engineProgram_);
        if(program.isEmpty()) return;
        bool argumentsAccepted=false;
        const auto initialArguments=settings_?settings_->value("engine/uci_arguments_text_v1").toString():QString();
        const auto argumentText=QInputDialog::getText(this,tr("Engine arguments"),tr("Optional command-line arguments:"),QLineEdit::Normal,initialArguments,&argumentsAccepted);
        if(!argumentsAccepted) return;
        const auto profileName=QInputDialog::getText(this,tr("Save engine profile"),tr("Profile name:"),QLineEdit::Normal,QFileInfo(program).completeBaseName(),&accepted);
        if(!accepted) return;
        const auto arguments=QProcess::splitCommand(argumentText);
        if(settings_) {
            auto saved=zelyrachess::engine::loadSavedProfiles(*settings_);
            saved.erase(std::remove_if(saved.begin(),saved.end(),[&](const EngineProfile& item) { return item.program==program || item.name==profileName; }),saved.end());
            if(saved.size()<64) saved.push_back({profileName.trimmed().isEmpty()?QFileInfo(program).completeBaseName():profileName.trimmed(),program,arguments,false});
            zelyrachess::engine::saveProfiles(*settings_,saved);
        }
        launchEngine(program,arguments,argumentText);
    }
    QString analysisStateText(zelyrachess::engine::UciProcess::State state) const {
        using State = zelyrachess::engine::UciProcess::State;
        switch (state) {
        case State::Stopped: return tr("Stopped");
        case State::Starting: return tr("Starting");
        case State::AwaitingUciOk: return tr("Connecting");
        case State::AwaitingReadyOk: return tr("Configuring");
        case State::Ready: return tr("Ready");
        case State::Stopping: return tr("Stopping");
        case State::Failed: return tr("Failed");
        }
        return tr("Unknown");
    }
    QTreeWidgetItem* analysisEngineItem(quint64 id) const {
        for (int i = 0; i < analysisTree_->topLevelItemCount(); ++i) {
            auto* item = analysisTree_->topLevelItem(i);
            if (item->data(0, Qt::UserRole).toULongLong() == id) return item;
        }
        return nullptr;
    }
    void chooseAnalysisEngine() {
        using zelyrachess::engine::EngineProfile;
        auto profiles = zelyrachess::engine::detectInstalledEngines();
        if (settings_) {
            for (const auto& saved : zelyrachess::engine::loadSavedProfiles(*settings_)) {
                const auto duplicate = std::find_if(profiles.begin(), profiles.end(), [&](const auto& item) {
                    return QFileInfo(item.program).canonicalFilePath() == QFileInfo(saved.program).canonicalFilePath() && item.arguments == saved.arguments;
                });
                if (duplicate == profiles.end()) profiles.push_back(saved);
            }
        }
        QStringList labels;
        for (const auto& profile : profiles)
            labels.push_back(QStringLiteral("%1 (%2)").arg(profile.name, QFileInfo(profile.program).fileName()));
        labels.push_back(tr("Browse for engine…"));
        bool accepted = false;
        const auto selected = QInputDialog::getItem(this, tr("Add analysis engine"), tr("Choose an engine profile:"), labels, 0, false, &accepted);
        if (!accepted) return;
        const auto index = labels.indexOf(selected);
        if (index >= 0 && index < static_cast<int>(profiles.size())) {
            const auto& profile = profiles[static_cast<std::size_t>(index)];
            addAnalysisEngine({profile.program, profile.arguments, profile.name});
            return;
        }
        const auto program = QFileDialog::getOpenFileName(this, tr("Choose UCI engine"), engineProgram_);
        if (program.isEmpty()) return;
        bool argsAccepted = false;
        const auto argsText = QInputDialog::getText(this, tr("Engine arguments"), tr("Optional command-line arguments:"),
                                                     QLineEdit::Normal, QString(), &argsAccepted);
        if (!argsAccepted) return;
        const auto name = QInputDialog::getText(this, tr("Analysis engine name"), tr("Profile name:"),
                                                 QLineEdit::Normal, QFileInfo(program).completeBaseName(), &accepted);
        if (!accepted) return;
        addAnalysisEngine({program, QProcess::splitCommand(argsText), name});
    }
    void addAnalysisEngine(const zelyrachess::engine::AnalysisEngineProfile& profile) {
        const auto id = analysisManager_.addEngine(profile);
        if (!id) {
            QMessageBox::information(this, tr("Analysis engines"),
                analysisManager_.engineCount() >= zelyrachess::engine::AnalysisManager::kMaxEngines
                    ? tr("The maximum of eight analysis engines has been reached.")
                    : tr("This engine profile is invalid or already added."));
            return;
        }
        engineDock_->show();
        stopAnalyses_->setEnabled(true);
    }
    void removeSelectedAnalysisEngine() {
        auto* item = analysisTree_->currentItem();
        if (!item) return;
        if (item->parent()) item = item->parent();
        const auto id = item->data(0, Qt::UserRole).toULongLong();
        if (id) (void)analysisManager_.removeEngine(id);
    }
    void analyzeWithEngines() {
        if (analysisManager_.engineCount() == 0 && !engineProgram_.isEmpty()) {
            syncPrimaryEngineToAnalysisManager(engineProgram_, engineArguments_);
        }
        if (analysisManager_.engineCount() == 0) {
            QMessageBox::information(
                this, QObject::tr("No analysis engine loaded"),
                QObject::tr("No analysis engine is currently active.\n\nChoose an engine under \"Position -> Choose engine…\" or add one in the \"Engines\" tab (e.g. Stockfish)."));
            if (analysisWorkspace_) analysisWorkspace_->setCurrentIndex(2);
            return;
        }
        auto position = board_->game().initialPosition();
        QStringList moves;
        const auto history = board_->game().allMoves();
        for (std::size_t i = 0; i < board_->game().currentIndex(); ++i) {
            const auto encoded = zelyrachess::notation::formatUci(position, history[i]);
            const auto next = position.played(history[i]);
            if (!encoded || !next) {
                engineOutput_->appendPlainText(tr("Could not construct the position for multi-engine analysis."));
                return;
            }
            moves.push_back(QString::fromStdString(*encoded));
            position = *next;
        }
        activeAnalysisPosition_ = position;
        activeAnalysisPositionFen_ = QString::fromStdString(position.toFen());
        for (int row = 0; row < analysisTree_->topLevelItemCount(); ++row) {
            auto* engineItem = analysisTree_->topLevelItem(row);
            if (engineItem->data(0, Qt::UserRole).toULongLong() == 0) continue;
            while (engineItem->childCount() > 0) delete engineItem->takeChild(0);
        }
        zelyrachess::engine::AnalysisRequest request;
        request.fen = QString::fromStdString(board_->game().initialPosition().toFen());
        request.moves = std::move(moves);
        request.chess960 = position.isChess960();
        request.depth = depth_->value();
        request.multiPv = analysisMultiPv_->value();
        request.infinite = continuousAnalysis_->isChecked();
        if (!analysisManager_.analyze(std::move(request))) {
            engineOutput_->appendPlainText(tr("Could not start multi-engine analysis."));
            activeAnalysisPosition_.reset();
            activeAnalysisRequest_ = 0;
            return;
        }
        activeAnalysisRequest_ = analysisManager_.currentRequestId();
        activeAnalysisNodeId_ = board_->game().currentNodeId();
        stopAnalyses_->setEnabled(true);
        syncAnalysisMenuActions();
        engineDock_->show();
    }
    void switchSelectedAnalysisEngine() {
        const auto ids = analysisManager_.engineIds();
        if (ids.empty()) {
            statusBar()->showMessage(tr("Add an analysis engine first."), 4000);
            return;
        }
        quint64 targetId = ids.front();
        if (auto* item = analysisTree_->currentItem()) {
            if (item->parent()) item = item->parent();
            const auto selectedId = item->data(0, Qt::UserRole).toULongLong();
            if (selectedId != 0) targetId = selectedId;
        }
        const auto profiles = availableEngineProfiles();
        if (profiles.isEmpty()) {
            statusBar()->showMessage(tr("No saved or detected engine profiles available."), 5000);
            return;
        }
        QStringList labels;
        for (const auto& p : profiles) {
            labels.push_back(p.name + QStringLiteral(" (") + QFileInfo(p.program).fileName() + QLatin1Char(')'));
        }
        bool ok = false;
        const auto chosen = QInputDialog::getItem(this, tr("Switch analysis engine"),
            tr("Select replacement engine profile for %1:").arg(analysisManager_.engineName(targetId)),
            labels, 0, false, &ok);
        if (!ok) return;
        const int idx = labels.indexOf(chosen);
        if (idx < 0 || idx >= profiles.size()) return;
        const auto& p = profiles[idx];
        const auto newId = analysisManager_.switchEngine(targetId, {p.program, p.arguments, p.name});
        if (!newId) {
            statusBar()->showMessage(tr("Could not switch to engine profile %1.").arg(p.name), 5000);
            return;
        }
        const auto caps = analysisManager_.engineCapabilities(*newId);
        const QString learnText = caps.supportsLearning
            ? tr("Learning options advertised: %1").arg(caps.learningOptions.join(QStringLiteral(", ")))
            : tr("Engine learning: not advertised by this engine (disabled).");
        engineOutput_->appendPlainText(tr("Switched analysis engine to %1. %2").arg(p.name, learnText));
        statusBar()->showMessage(tr("Switched analysis engine to %1.").arg(p.name), 5000);
    }
    void configureAndStartAnalysisJob() {
        if (fullGameAnalysisRunning_ || analysisManager_.engineCount() == 0) return;
        const auto ids = analysisManager_.engineIds();
        std::vector<std::pair<quint64, QString>> engines;
        engines.reserve(ids.size());
        for (const auto id : ids) engines.emplace_back(id, analysisManager_.engineName(id));
        const auto maxPly = board_->game().allMoves().size();
        zelyrachess::ui::AnalysisJobDialog dialog(maxPly, board_->game().currentIndex(), engines,
            depth_->value(), analysisMultiPv_->value(), this);
        if (dialog.exec() != QDialog::Accepted) return;
        analyzeGameWithConfig(dialog.jobConfig(), dialog.selectedEngineId());
    }
    void analyzeFullGame() {
        zelyrachess::engine::AnalysisJobConfig cfg;
        cfg.depth = depth_->value();
        cfg.multiPv = 1;
        cfg.side = zelyrachess::engine::AnalysisJobConfig::SideFilter::Both;
        cfg.budgetMode = zelyrachess::engine::AnalysisJobConfig::BudgetMode::Depth;
        cfg.startPly = 0;
        cfg.endPly = 0;
        analyzeGameWithConfig(cfg, 0);
    }
    void analyzeGameWithConfig(const zelyrachess::engine::AnalysisJobConfig& config, quint64 selectedEngineId) {
        if (fullGameAnalysisRunning_) return;
        if (analysisManager_.engineCount() == 0 && !engineProgram_.isEmpty()) {
            syncPrimaryEngineToAnalysisManager(engineProgram_, engineArguments_);
        }
        if (analysisManager_.engineCount() == 0) return;
        auto engineIds = analysisManager_.engineIds();
        if (selectedEngineId != 0) {
            engineIds.erase(std::remove_if(engineIds.begin(), engineIds.end(),
                [selectedEngineId](quint64 id) { return id != selectedEngineId; }), engineIds.end());
        }
        if (engineIds.empty()) return;
        for (const auto id : engineIds) {
            if (analysisManager_.engineState(id) != zelyrachess::engine::UciProcess::State::Ready) {
                statusBar()->showMessage(tr("Wait until every analysis engine is ready."), 5000);
                return;
            }
        }
        activeJobConfig_ = config;
        fullGamePositions_.clear();
        fullGameSamples_.clear();
        fullGameEngineIds_ = engineIds;
        const auto& game = board_->game();
        std::vector<FullGamePosition> allPositions;
        allPositions.reserve(game.nodeCount());
        FullGamePosition root;
        root.nodeId = 0;
        root.fen = QString::fromStdString(game.initialPosition().toFen());
        allPositions.push_back(root);
        for (std::size_t node = 1; node < game.nodeCount(); ++node) {
            const auto parent = game.parentOf(node);
            const auto position = game.positionAt(node);
            if (!parent || !position) {
                statusBar()->showMessage(tr("Could not read the complete game tree."), 6000);
                return;
            }
            const auto parentPosition = game.positionAt(*parent);
            const auto move = game.moveAt(node);
            const auto uci = parentPosition && move
                ? zelyrachess::notation::formatUci(*parentPosition, *move) : std::nullopt;
            const auto next = parentPosition && move ? parentPosition->played(*move) : std::nullopt;
            if (*parent >= node || !parentPosition || !move || !uci || !next || next->toFen() != position->toFen()) {
                statusBar()->showMessage(tr("Could not reconstruct a legal game-tree line."), 6000);
                return;
            }
            FullGamePosition entry;
            entry.nodeId = node;
            entry.parentId = *parent;
            entry.ply = allPositions[*parent].ply + 1;
            entry.san = QString::fromStdString(game.sanAt(node).value_or("?"));
            entry.fen = QString::fromStdString(position->toFen());
            entry.moveUci = QString::fromStdString(*uci);
            entry.mover = parentPosition->sideToMove();
            allPositions.push_back(std::move(entry));
        }
        const bool isFilteredRange = config.startPly > 0 || config.endPly > 0
            || config.side != zelyrachess::engine::AnalysisJobConfig::SideFilter::Both;
        for (const auto& entry : allPositions) {
            if (isFilteredRange) {
                if (entry.ply < config.startPly) continue;
                if (config.endPly > 0 && entry.ply > config.endPly) continue;
                if (config.side == zelyrachess::engine::AnalysisJobConfig::SideFilter::White
                    && entry.nodeId != 0 && entry.mover != 'w') continue;
                if (config.side == zelyrachess::engine::AnalysisJobConfig::SideFilter::Black
                    && entry.nodeId != 0 && entry.mover != 'b') continue;
            }
            fullGamePositions_.push_back(entry);
        }
        if (fullGamePositions_.empty()) {
            statusBar()->showMessage(tr("No positions matched the selected analysis job range."), 5000);
            return;
        }
        if (config.backward && fullGamePositions_.size() > 1) {
            std::reverse(fullGamePositions_.begin(), fullGamePositions_.end());
        }
        std::vector<zelyrachess::engine::AnalysisQueueJob> jobs;
        jobs.reserve(fullGamePositions_.size());
        const auto initialFen = QString::fromStdString(game.initialPosition().toFen());
        for (const auto& entry : fullGamePositions_) {
            zelyrachess::engine::AnalysisQueueJob job;
            job.nodeId = entry.nodeId;
            job.ply = entry.ply;
            job.rootFen = initialFen;
            job.fen = entry.fen;
            const auto target = zelyrachess::chess::Position::fromFen(entry.fen.toStdString());
            if (!target) {
                fullGamePositions_.clear();
                statusBar()->showMessage(tr("Could not validate a position for the analysis queue."), 6000);
                return;
            }
            job.chess960 = target->isChess960();
            auto cursor = entry.nodeId;
            while (cursor != 0) {
                if (cursor >= allPositions.size() || static_cast<std::size_t>(job.moves.size()) >= allPositions.size()) {
                    fullGamePositions_.clear();
                    statusBar()->showMessage(tr("The game tree contains an invalid path."), 6000);
                    return;
                }
                job.moves.push_back(allPositions[cursor].moveUci);
                cursor = allPositions[cursor].parentId;
            }
            std::reverse(job.moves.begin(), job.moves.end());
            jobs.push_back(std::move(job));
        }
        analysisQueue_.setJobConfig(config);
        if (!analysisQueue_.replace(std::move(jobs))) {
            fullGamePositions_.clear();
            statusBar()->showMessage(tr("Could not save the analysis queue."), 6000);
            return;
        }
        fullGameAnalysisRunning_ = true;
        fullGameAnalysisIndex_ = analysisQueue_.cursor();
        activeFullGameRequest_ = 0;
        stopAnalyses_->setEnabled(true);
        resumeFullGame_->setEnabled(false);
        resumeFullGameAnalysisAction_->setEnabled(false);
        cancelAnalysisQueueAction_->setEnabled(true);
        analyzeFullGame_->setEnabled(false);
        analyzeWithEngines_->setEnabled(false);
        syncAnalysisMenuActions();
        engineDock_->show();
        advanceFullGameAnalysis();
    }
    void advanceFullGameAnalysis() {
        if (!fullGameAnalysisRunning_) return;
        if (!fullGameSnapshotStillCurrent()) {
            cancelFullGameAnalysis(tr("The game changed during full-game analysis."));
            return;
        }
        fullGamePendingEngines_.clear();
        if (fullGameAnalysisIndex_ >= fullGamePositions_.size()) {
            fullGameAnalysisRunning_ = false;
            activeFullGameRequest_ = 0;
            activeAnalysisRequest_ = 0;
            stopAnalyses_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeFullGame_->setEnabled(analysisManager_.engineCount() > 0);
            analyzeWithEngines_->setEnabled(analysisManager_.engineCount() > 0);
            showFullGameAnalysisResults();
            resumeFullGame_->setEnabled(false);
            cancelAnalysisQueueAction_->setEnabled(false);
            return;
        }
        if (fullGameEngineIds_.empty()) {
            cancelFullGameAnalysis(tr("No analysis engines remain available."));
            return;
        }
        const auto& entry = fullGamePositions_[fullGameAnalysisIndex_];
        const auto* queuedJob = analysisQueue_.current();
        if (!queuedJob || queuedJob->nodeId != entry.nodeId || queuedJob->fen != entry.fen) {
            pauseFullGameAnalysis(tr("The saved analysis queue does not match this game."));
            return;
        }
        const auto position = zelyrachess::chess::Position::fromFen(entry.fen.toStdString());
        if (!position) {
            cancelFullGameAnalysis(tr("Analysis stopped because a position was invalid."));
            return;
        }
        activeAnalysisPosition_ = *position;
        activeAnalysisPositionFen_ = entry.fen;
        activeAnalysisNodeId_ = entry.nodeId;
        zelyrachess::engine::AnalysisRequest request;
        request.fen = queuedJob->rootFen;
        request.moves = queuedJob->moves;
        request.excludedMoves = activeJobConfig_.excludedMoves;
        request.chess960 = position->isChess960();
        request.depth = std::clamp(activeJobConfig_.depth, 1, 256);
        request.movetimeMs = activeJobConfig_.budgetMode == zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs
            ? std::clamp(activeJobConfig_.moveTimeMs, 100, 3'600'000) : 0;
        request.multiPv = std::clamp(activeJobConfig_.multiPv, 1, 8);
        request.infinite = false;
        if (!analysisManager_.analyze(std::move(request))) {
            cancelFullGameAnalysis(tr("The analysis engine rejected a full-game analysis request."));
            return;
        }
        activeFullGameRequest_ = analysisManager_.currentRequestId();
        activeAnalysisRequest_ = activeFullGameRequest_;
        fullGamePendingEngines_.insert(fullGameEngineIds_.begin(), fullGameEngineIds_.end());
        statusBar()->showMessage(tr("Analyzing position %1 of %2…")
            .arg(static_cast<qulonglong>(fullGameAnalysisIndex_ + 1))
            .arg(static_cast<qulonglong>(fullGamePositions_.size())));
    }
    void fullGameEngineFinished(quint64 id, quint64 requestId) {
        if (!fullGameAnalysisRunning_ || requestId != activeFullGameRequest_ ||
            fullGamePendingEngines_.erase(id) == 0) return;
        if (fullGameAnalysisIndex_ < fullGamePositions_.size()) {
            const auto& entry = fullGamePositions_[fullGameAnalysisIndex_];
            const auto prov = analysisManager_.completedRequestProvenance(id, requestId);
            const auto sampleIt = fullGameSamples_.find({id, entry.nodeId});
            if (sampleIt != fullGameSamples_.end()) {
                zelyrachess::analysis::AnalysisEvidenceRecord rec;
                rec.positionFen = entry.fen;
                rec.ply = entry.ply;
                rec.nodeId = entry.nodeId;
                rec.moveUci = entry.moveUci;
                rec.moveSan = entry.san;
                rec.engineName = analysisManager_.engineName(id);
                rec.engineAuthor = prov.value(QStringLiteral("engineAuthor")).toString();
                const auto engineObj = prov.value(QStringLiteral("engine")).toObject();
                rec.engineBinary = engineObj.value(QStringLiteral("binary")).toString();
                rec.engineSha256 = engineObj.value(QStringLiteral("binarySha256")).toString();
                rec.engineFingerprint = analysisManager_.engineFingerprint(id);
                rec.effectiveOptions = prov.value(QStringLiteral("effectiveOptions")).toObject();
                rec.budgetKind = activeJobConfig_.budgetMode == zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs
                    ? QStringLiteral("movetime_ms") : QStringLiteral("depth");
                rec.budgetValue = activeJobConfig_.budgetMode == zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs
                    ? activeJobConfig_.moveTimeMs : activeJobConfig_.depth;
                rec.multiPv = std::clamp(activeJobConfig_.multiPv, 1, 8);
                rec.sideFilter = activeJobConfig_.side == zelyrachess::engine::AnalysisJobConfig::SideFilter::White
                    ? QStringLiteral("white")
                    : (activeJobConfig_.side == zelyrachess::engine::AnalysisJobConfig::SideFilter::Black
                        ? QStringLiteral("black") : QStringLiteral("both"));
                rec.scoreType = sampleIt->second.score.type == zelyrachess::analysis::EvaluationType::Mate
                    ? QStringLiteral("mate") : QStringLiteral("cp");
                rec.scoreWhite = sampleIt->second.score.whiteValue;
                rec.depth = prov.value(QStringLiteral("depth")).toInt(activeJobConfig_.depth);
                rec.recordedUtc = prov.value(QStringLiteral("recordedUtc")).toString();
                const auto beforeIt = fullGameSamples_.find({id, entry.parentId});
                if (beforeIt != fullGameSamples_.end()) {
                    zelyrachess::analysis::EngineJudgment primary;
                    primary.engineName = rec.engineName;
                    primary.score = sampleIt->second.score;
                    primary.wdl = sampleIt->second.wdl;
                    primary.depth = rec.depth;
                    primary.budgetKind = rec.budgetKind;
                    primary.budgetValue = rec.budgetValue;
                    std::vector<zelyrachess::analysis::EngineJudgment> alts;
                    for (const auto otherId : fullGameEngineIds_) {
                        if (otherId == id) continue;
                        const auto otherIt = fullGameSamples_.find({otherId, entry.nodeId});
                        if (otherIt == fullGameSamples_.end()) continue;
                        zelyrachess::analysis::EngineJudgment alt;
                        alt.engineName = analysisManager_.engineName(otherId);
                        alt.score = otherIt->second.score;
                        alt.wdl = otherIt->second.wdl;
                        alt.depth = rec.depth;
                        alt.budgetKind = rec.budgetKind;
                        alt.budgetValue = rec.budgetValue;
                        alts.push_back(std::move(alt));
                    }
                    const auto annotated = zelyrachess::analysis::classifyContextualAnnotation(
                        beforeIt->second.score, sampleIt->second.score, entry.mover,
                        beforeIt->second.wdl, sampleIt->second.wdl, primary, alts);
                    rec.autoComment = annotated.summaryText;
                }
                (void)analysisEvidenceStore_.upsert(std::move(rec));
            }
        }
        if (!fullGamePendingEngines_.empty()) return;
        if (!analysisQueue_.completeCurrent()) {
            pauseFullGameAnalysis(tr("Could not save analysis queue progress."));
            return;
        }
        ++fullGameAnalysisIndex_;
        QTimer::singleShot(0, this, [this] { advanceFullGameAnalysis(); });
    }
    bool fullGameSnapshotStillCurrent() const {
        if (!board_ || fullGamePositions_.empty() || fullGamePositions_.size() > board_->game().nodeCount()) return false;
        return fullGameAnalysisIndex_ >= fullGamePositions_.size() ||
            fullGameNodeStillCurrent(fullGamePositions_[fullGameAnalysisIndex_]);
    }
    void cancelFullGameAnalysis(const QString& message) {
        if (!fullGameAnalysisRunning_ && analysisQueue_.state() != zelyrachess::engine::AnalysisQueue::State::Paused) return;
        fullGameAnalysisRunning_ = false;
        activeFullGameRequest_ = 0;
        activeAnalysisRequest_ = 0;
        fullGamePendingEngines_.clear();
        analysisManager_.stop();
        const bool queueCancelled = analysisQueue_.cancel();
        resumeFullGame_->setEnabled(false);
        resumeFullGameAnalysisAction_->setEnabled(false);
        cancelAnalysisQueueAction_->setEnabled(false);
        stopAnalyses_->setEnabled(analysisManager_.engineCount() > 0);
        analyzeFullGame_->setEnabled(analysisManager_.engineCount() > 0);
        analyzeWithEngines_->setEnabled(analysisManager_.engineCount() > 0);
        syncAnalysisMenuActions();
        statusBar()->showMessage(queueCancelled ? message : tr("The analysis stopped, but its saved queue could not be updated."), 6000);
    }
    void pauseFullGameAnalysis(const QString& message) {
        if (!fullGameAnalysisRunning_) return;
        fullGameAnalysisRunning_ = false;
        activeFullGameRequest_ = 0;
        activeAnalysisRequest_ = 0;
        fullGamePendingEngines_.clear();
        analysisManager_.stop();
        if (!analysisQueue_.pause()) {
            statusBar()->showMessage(tr("Could not persist the paused analysis queue."), 6000);
            fullGameAnalysisRunning_ = true;
            QTimer::singleShot(0, this, [this] { advanceFullGameAnalysis(); });
            return;
        }
        resumeFullGame_->setEnabled(true);
        resumeFullGameAnalysisAction_->setEnabled(true);
        cancelAnalysisQueueAction_->setEnabled(true);
        stopAnalyses_->setEnabled(analysisManager_.engineCount() > 0);
        analyzeFullGame_->setEnabled(analysisManager_.engineCount() > 0);
        analyzeWithEngines_->setEnabled(analysisManager_.engineCount() > 0);
        syncAnalysisMenuActions();
        statusBar()->showMessage(message, 6000);
    }
    void resumeFullGameAnalysis() {
        if (fullGameAnalysisRunning_ || analysisQueue_.state() != zelyrachess::engine::AnalysisQueue::State::Paused) return;
        if (fullGamePositions_.size() != board_->game().nodeCount()) restoreFullGameAnalysisQueue();
        if (fullGamePositions_.size() != board_->game().nodeCount() || !fullGameSnapshotStillCurrent()) {
            statusBar()->showMessage(tr("The saved analysis queue belongs to a different game."), 6000);
            return;
        }
        const auto availableEngines = analysisManager_.engineIds();
        if (availableEngines.empty()) {
            statusBar()->showMessage(tr("Add an analysis engine before resuming the saved queue."), 5000);
            return;
        }
        for (const auto id : availableEngines) {
            if (analysisManager_.engineState(id) != zelyrachess::engine::UciProcess::State::Ready) {
                statusBar()->showMessage(tr("Wait until every analysis engine is ready."), 5000);
                return;
            }
        }
        if (!analysisQueue_.resume()) return;
        fullGameAnalysisIndex_ = analysisQueue_.cursor();
        fullGameEngineIds_ = availableEngines;
        fullGameAnalysisRunning_ = true;
        activeFullGameRequest_ = 0;
        resumeFullGame_->setEnabled(false);
        resumeFullGameAnalysisAction_->setEnabled(false);
        stopAnalyses_->setEnabled(true);
        syncAnalysisMenuActions();
        advanceFullGameAnalysis();
    }
    void restoreFullGameAnalysisQueue() {
        if (analysisQueue_.state() != zelyrachess::engine::AnalysisQueue::State::Paused || !fullGamePositions_.empty()) return;
        const auto& jobs = analysisQueue_.jobs();
        if (jobs.size() != board_->game().nodeCount()) return;
        std::vector<FullGamePosition> snapshot;
        snapshot.reserve(jobs.size());
        const auto initialFen = QString::fromStdString(board_->game().initialPosition().toFen());
        for (std::size_t node = 0; node < board_->game().nodeCount(); ++node) {
            const auto position = board_->game().positionAt(node);
            if (!position || jobs[node].nodeId != node || jobs[node].rootFen != initialFen ||
                jobs[node].fen != QString::fromStdString(position->toFen())) return;
            FullGamePosition entry;
            entry.nodeId = node;
            entry.fen = jobs[node].fen;
            entry.ply = jobs[node].ply;
            if (node != 0) {
                const auto parent = board_->game().parentOf(node);
                const auto move = board_->game().moveAt(node);
                const auto parentPosition = parent ? board_->game().positionAt(*parent) : std::nullopt;
                const auto uci = parent && move && parentPosition
                    ? zelyrachess::notation::formatUci(*parentPosition, *move) : std::nullopt;
                if (!parent || !uci || jobs[node].rootFen != QString::fromStdString(board_->game().initialPosition().toFen())) return;
                entry.parentId = *parent;
                entry.moveUci = QString::fromStdString(*uci);
                entry.san = QString::fromStdString(board_->game().sanAt(node).value_or("?"));
                entry.mover = parentPosition->sideToMove();
                auto expectedMoves = jobs[*parent].moves;
                expectedMoves.push_back(entry.moveUci);
                if (jobs[node].moves != expectedMoves) return;
            }
            snapshot.push_back(std::move(entry));
        }
        activeJobConfig_ = analysisQueue_.jobConfig();
        fullGamePositions_ = std::move(snapshot);
        fullGameAnalysisIndex_ = analysisQueue_.cursor();
        resumeFullGame_->setEnabled(fullGameAnalysisIndex_ < fullGamePositions_.size());
        cancelAnalysisQueueAction_->setEnabled(true);
        statusBar()->showMessage(tr("A saved full-game analysis can be resumed."), 6000);
    }
    QString moveQualityText(zelyrachess::analysis::MoveQuality quality) const {
        using zelyrachess::analysis::MoveQuality;
        switch (quality) {
        case MoveQuality::Best: return tr("Best");
        case MoveQuality::Good: return tr("Good");
        case MoveQuality::Inaccuracy: return tr("Inaccuracy");
        case MoveQuality::Mistake: return tr("Mistake");
        case MoveQuality::Blunder: return tr("Blunder");
        case MoveQuality::Unknown: return tr("Unknown");
        }
        return tr("Unknown");
    }
    void showFullGameAnalysisResults() {
        auto* dialog = new QDialog(this);
        zelyrachess::ui::enableDialogMaximizing(*dialog);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setObjectName(QStringLiteral("fullGameAnalysisDialog"));
        dialog->setWindowTitle(tr("Full-game analysis"));
        dialog->resize(760, 420);
        auto* layout = new QVBoxLayout(dialog);
        auto* explanation = new QLabel(tr("Move quality uses expected-score loss (centipawns mapped by a logistic curve, or engine WDL when available). Thresholds are heuristic."), dialog);
        explanation->setWordWrap(true);
        layout->addWidget(explanation);
        auto* table = new QTableWidget(dialog);
        table->setObjectName(QStringLiteral("fullGameAnalysisResults"));
        table->setColumnCount(5);
        table->setHorizontalHeaderLabels({tr("Ply"), tr("Move"), tr("Engine"), tr("Evaluation"), tr("Quality / expected-score loss")});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table->horizontalHeader()->setStretchLastSection(true);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        auto* accuracyLabel = new QLabel(dialog);
        accuracyLabel->setObjectName(QStringLiteral("fullGameAccuracySummaryLabel"));
        accuracyLabel->setTextFormat(Qt::RichText);
        accuracyLabel->setWordWrap(true);
        layout->addWidget(accuracyLabel);
        layout->addWidget(table);

        lastGameAccuracy_ = {};
        criticalNodeCursor_ = 0;
        const auto primaryEngineId = fullGameEngineIds_.empty() ? 0 : fullGameEngineIds_.front();
        for (std::size_t i = 1; i < fullGamePositions_.size(); ++i) {
            const auto& position = fullGamePositions_[i];
            for (const auto engineId : fullGameEngineIds_) {
                const auto after = fullGameSamples_.find({engineId, position.nodeId});
                const auto before = fullGameSamples_.find({engineId, position.parentId});
                const bool hasBothScores = after != fullGameSamples_.end() && before != fullGameSamples_.end();
                const auto quality = hasBothScores
                    ? zelyrachess::analysis::classifyMove(before->second.score, after->second.score, position.mover,
                        before->second.wdl ? &*before->second.wdl : nullptr,
                        after->second.wdl ? &*after->second.wdl : nullptr)
                    : zelyrachess::analysis::MoveQuality::Unknown;
                if (hasBothScores) {
                    nodeMoveQualities_[position.nodeId] = quality;
                    if (engineId == primaryEngineId) {
                        zelyrachess::ui::recordAccuracyMove(
                            lastGameAccuracy_, position.nodeId, position.mover,
                            before->second.score, after->second.score, quality);
                    }
                }
                const auto loss = hasBothScores
                    ? zelyrachess::analysis::expectedScoreLoss(before->second.score, after->second.score,
                        position.mover, before->second.wdl ? &*before->second.wdl : nullptr,
                        after->second.wdl ? &*after->second.wdl : nullptr)
                    : 0.0;
                const auto row = table->rowCount();
                table->insertRow(row);
                table->setItem(row, 0, new QTableWidgetItem(QString::number(static_cast<qulonglong>(position.ply))));
                table->setItem(row, 1, new QTableWidgetItem(position.san));
                table->setItem(row, 2, new QTableWidgetItem(analysisManager_.engineName(engineId)));
                const zelyrachess::analysis::Evaluation emptyScore{};
                const auto& reportedScore = after != fullGameSamples_.end() ? after->second.score : emptyScore;
                const zelyrachess::engine::WhitePerspectiveScore displayScore{
                    reportedScore.type == zelyrachess::analysis::EvaluationType::Mate
                        ? zelyrachess::engine::ScoreType::Mate : zelyrachess::engine::ScoreType::Centipawns,
                    reportedScore.whiteValue,
                    reportedScore.bound == zelyrachess::analysis::EvaluationBound::LowerBound
                        ? zelyrachess::engine::ScoreBound::LowerBound
                        : reportedScore.bound == zelyrachess::analysis::EvaluationBound::UpperBound
                            ? zelyrachess::engine::ScoreBound::UpperBound : zelyrachess::engine::ScoreBound::Exact};
                table->setItem(row, 3, new QTableWidgetItem(hasBothScores
                    ? QString::fromStdString(zelyrachess::engine::formatWhiteScore(displayScore)) : tr("No score")));
                table->setItem(row, 4, new QTableWidgetItem(hasBothScores
                    ? tr("%1 (%2%)").arg(moveQualityText(quality)).arg(loss * 100.0, 0, 'f', 1)
                    : moveQualityText(quality)));
            }
        }
        zelyrachess::ui::finalizeSideAccuracy(lastGameAccuracy_.white);
        zelyrachess::ui::finalizeSideAccuracy(lastGameAccuracy_.black);
        if (lastGameAccuracy_.hasData()) {
            accuracyLabel->setText(zelyrachess::ui::formatAccuracySummaryHtml(lastGameAccuracy_));
        } else {
            accuracyLabel->hide();
        }
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, dialog);
        if (!lastGameAccuracy_.criticalNodes.empty()) {
            auto* nextCritBtn = buttons->addButton(
                tr("Next critical move (%1)").arg(lastGameAccuracy_.criticalNodes.size()),
                QDialogButtonBox::ActionRole);
            nextCritBtn->setObjectName(QStringLiteral("nextCriticalMoveButton"));
            QObject::connect(nextCritBtn, &QPushButton::clicked, dialog, [this] {
                if (!board_ || lastGameAccuracy_.criticalNodes.empty()) return;
                const std::size_t nodeId = lastGameAccuracy_.criticalNodes[criticalNodeCursor_ % lastGameAccuracy_.criticalNodes.size()];
                criticalNodeCursor_ = (criticalNodeCursor_ + 1) % lastGameAccuracy_.criticalNodes.size();
                board_->selectGameNode(nodeId);
            });
        }
        auto* exportBtn = buttons->addButton(tr("Export comments as PGN…"), QDialogButtonBox::ActionRole);
        exportBtn->setObjectName(QStringLiteral("exportAnalysisCommentsButton"));
        QObject::connect(exportBtn, &QPushButton::clicked, dialog, [this, dialog] {
            const auto path = QFileDialog::getSaveFileName(dialog, tr("Export analysis comments as PGN"),
                QDir::homePath() + QStringLiteral("/zelyrachess-analysis.pgn"), tr("PGN files (*.pgn)"));
            if (path.isEmpty()) return;
            std::vector<zelyrachess::analysis::ExportedPlyComment> exported;
            QStringList engineNames;
            for (const auto engineId : fullGameEngineIds_) engineNames.push_back(analysisManager_.engineName(engineId));
            auto sortedPositions = fullGamePositions_;
            std::sort(sortedPositions.begin(), sortedPositions.end(),
                [](const auto& a, const auto& b) { return a.ply < b.ply; });
            for (const auto& pos : sortedPositions) {
                if (pos.ply == 0 || fullGameEngineIds_.empty()) continue;
                const auto primaryId = fullGameEngineIds_.front();
                const auto after = fullGameSamples_.find({primaryId, pos.nodeId});
                const auto before = fullGameSamples_.find({primaryId, pos.parentId});
                zelyrachess::analysis::ExportedPlyComment item;
                item.ply = pos.ply;
                item.san = pos.san;
                if (after != fullGameSamples_.end() && before != fullGameSamples_.end()) {
                    zelyrachess::analysis::EngineJudgment primary;
                    primary.engineName = analysisManager_.engineName(primaryId);
                    primary.score = after->second.score;
                    primary.wdl = after->second.wdl;
                    primary.depth = activeJobConfig_.depth;
                    primary.budgetKind = activeJobConfig_.budgetMode == zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs
                        ? QStringLiteral("movetime_ms") : QStringLiteral("depth");
                    primary.budgetValue = activeJobConfig_.budgetMode == zelyrachess::engine::AnalysisJobConfig::BudgetMode::TimeMs
                        ? activeJobConfig_.moveTimeMs : activeJobConfig_.depth;
                    std::vector<zelyrachess::analysis::EngineJudgment> alts;
                    for (std::size_t idx = 1; idx < fullGameEngineIds_.size(); ++idx) {
                        const auto otherId = fullGameEngineIds_[idx];
                        const auto otherIt = fullGameSamples_.find({otherId, pos.nodeId});
                        if (otherIt == fullGameSamples_.end()) continue;
                        zelyrachess::analysis::EngineJudgment alt;
                        alt.engineName = analysisManager_.engineName(otherId);
                        alt.score = otherIt->second.score;
                        alt.wdl = otherIt->second.wdl;
                        alt.depth = activeJobConfig_.depth;
                        alts.push_back(std::move(alt));
                    }
                    const auto ann = zelyrachess::analysis::classifyContextualAnnotation(
                        before->second.score, after->second.score, pos.mover,
                        before->second.wdl, after->second.wdl, primary, alts);
                    item.nag = ann.nag;
                    item.comment = ann.summaryText;
                }
                exported.push_back(std::move(item));
            }
            const auto pgnText = zelyrachess::analysis::buildExportedAnnotatedPgn(
                QString::fromStdString(board_->game().initialPosition().toFen()),
                exported, engineNames.join(QStringLiteral(", ")));
            QSaveFile out(path);
            if (!out.open(QIODevice::WriteOnly) || out.write(pgnText.toUtf8()) == -1 || !out.commit()) {
                QMessageBox::warning(dialog, tr("Export failed"), tr("Could not write %1.").arg(path));
                return;
            }
            statusBar()->showMessage(tr("Exported annotated PGN to %1.").arg(path), 6000);
        });
        QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::close);
        QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::close);
        layout->addWidget(buttons);
        dialog->show();
        statusBar()->showMessage(tr("Full-game analysis complete."), 6000);
    }
    void stopMultiEngineAnalysis() {
        if (fullGameAnalysisRunning_) {
            pauseFullGameAnalysis(tr("Full-game analysis paused and saved."));
            return;
        }
        analysisManager_.stop();
        activeAnalysisRequest_ = 0;
        stopAnalyses_->setEnabled(false);
        syncAnalysisMenuActions();
    }
    [[nodiscard]] static QColor evaluationSeriesColor(quint64 id) {
        static const std::array<QColor, 9> colors{
            QColor("#2369bd"), QColor("#c44e52"), QColor("#16866b"), QColor("#9c59a8"), QColor("#cb7b18"),
            QColor("#278fa5"), QColor("#a33f77"), QColor("#617c2b"), QColor("#5555bb")};
        return colors[static_cast<std::size_t>(id % colors.size())];
    }
    void recordEvaluation(quint64 seriesId, const QString& name, std::size_t nodeId,
                          zelyrachess::engine::WhitePerspectiveScore score,
                          std::optional<zelyrachess::engine::WdlScore> wdl) {
        if (!board_ || nodeId >= board_->game().nodeCount()) return;
        auto& sample = evaluationSamples_[seriesId][nodeId];
        sample.nodeId = nodeId;
        sample.seriesId = seriesId;
        sample.seriesName = name.isEmpty() ? tr("Engine") : name;
        sample.color = evaluationSeriesColor(seriesId);
        sample.score = score;
        sample.wdl = wdl;
        refreshEvaluationGraph();
    }
    void refreshEvaluationGraph() {
        if (!evaluationGraph_ || !board_) return;
        std::vector<std::size_t> reversePath;
        auto node = board_->game().currentNodeId();
        reversePath.push_back(node);
        for (;;) {
            const auto parent = board_->game().parentOf(node);
            if (!parent) break;
            node = *parent;
            reversePath.push_back(node);
            if (reversePath.size() > board_->game().nodeCount()) break;
        }
        std::reverse(reversePath.begin(), reversePath.end());
        std::vector<zelyrachess::ui::EvaluationGraphSample> samples;
        for (const auto& [seriesId, byNode] : evaluationSamples_) {
            (void)seriesId;
            for (std::size_t ply = 0; ply < reversePath.size(); ++ply) {
                const auto found = byNode.find(reversePath[ply]);
                if (found == byNode.end()) continue;
                auto sample = found->second;
                sample.ply = static_cast<int>(ply);
                samples.push_back(std::move(sample));
            }
        }
        std::sort(samples.begin(), samples.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.seriesId != rhs.seriesId) return lhs.seriesId < rhs.seriesId;
            return lhs.ply < rhs.ply;
        });
        if (liveEvaluationGraph_) liveEvaluationGraph_->setSamples(samples, reversePath);
        evaluationGraph_->setSamples(std::move(samples), std::move(reversePath));
    }
    void resetEvaluationGraphForBoard(Board* target) {
        evaluationSamples_.clear();
        graphBoard_ = target;
        graphSessionGeneration_ = target ? target->sessionGeneration() : 0;
        refreshEvaluationGraph();
    }
    void updateAnalysisLine(quint64 id, quint64 requestId, const QString& line) {
        if (fullGameAnalysisRunning_ && requestId == activeFullGameRequest_ && activeAnalysisPosition_) {
            if (fullGameAnalysisIndex_ >= fullGamePositions_.size() ||
                !fullGameNodeStillCurrent(fullGamePositions_[fullGameAnalysisIndex_])) {
                cancelFullGameAnalysis(tr("The game changed during full-game analysis."));
                return;
            }
            const auto info = zelyrachess::engine::parseUciInfo(line.toStdString());
            if (info && info->scoreType && info->multiPv == 1) {
                const auto score = zelyrachess::engine::toWhitePerspective(*info->scoreType, info->scoreValue,
                    info->bound, activeAnalysisPosition_->sideToMove());
                const auto wdl = info->wdl
                    ? std::optional<zelyrachess::engine::WdlScore>(zelyrachess::engine::toWhitePerspective(
                          *info->wdl, activeAnalysisPosition_->sideToMove()))
                    : std::nullopt;
                const zelyrachess::analysis::Evaluation qualityScore{
                    score.type == zelyrachess::engine::ScoreType::Mate
                        ? zelyrachess::analysis::EvaluationType::Mate : zelyrachess::analysis::EvaluationType::Centipawns,
                    score.value,
                    score.bound == zelyrachess::engine::ScoreBound::LowerBound
                        ? zelyrachess::analysis::EvaluationBound::LowerBound
                        : score.bound == zelyrachess::engine::ScoreBound::UpperBound
                            ? zelyrachess::analysis::EvaluationBound::UpperBound : zelyrachess::analysis::EvaluationBound::Exact};
                const auto qualityWdl = wdl
                    ? std::optional<zelyrachess::analysis::WdlScore>(zelyrachess::analysis::WdlScore{
                          wdl->winPerMille, wdl->drawPerMille, wdl->lossPerMille})
                    : std::nullopt;
                fullGameSamples_[{id, fullGamePositions_[fullGameAnalysisIndex_].nodeId}] = {qualityScore, qualityWdl};
                recordEvaluation(id, analysisManager_.engineName(id), fullGamePositions_[fullGameAnalysisIndex_].nodeId, score, wdl);
            }
            return;
        }
        if (requestId != activeAnalysisRequest_ || !activeAnalysisPosition_ ||
            activeAnalysisPositionFen_ != QString::fromStdString(board_->game().position().toFen())) return;
        const auto info = zelyrachess::engine::parseUciInfo(line.toStdString());
        if (!info) return;
        if (info->scoreType && info->multiPv == 1) {
            const auto score = zelyrachess::engine::toWhitePerspective(*info->scoreType, info->scoreValue,
                info->bound, activeAnalysisPosition_->sideToMove());
            const auto wdl = info->wdl
                ? std::optional<zelyrachess::engine::WdlScore>(zelyrachess::engine::toWhitePerspective(
                      *info->wdl, activeAnalysisPosition_->sideToMove()))
                : std::nullopt;
            recordEvaluation(id, analysisManager_.engineName(id), activeAnalysisNodeId_, score, wdl);
        }
        if (info->pvUci.empty()) return;
        auto* engineItem = analysisEngineItem(id);
        if (!engineItem) return;
        QTreeWidgetItem* pvItem = nullptr;
        for (int i = 0; i < engineItem->childCount(); ++i) {
            if (engineItem->child(i)->data(0, Qt::UserRole + 1).toInt() == info->multiPv) {
                pvItem = engineItem->child(i);
                break;
            }
        }
        if (!pvItem) {
            pvItem = new QTreeWidgetItem(engineItem);
            pvItem->setData(0, Qt::UserRole + 1, info->multiPv);
        }
        const auto score = info->scoreType
            ? QString::fromStdString(zelyrachess::engine::formatWhiteScore(zelyrachess::engine::toWhitePerspective(
                  *info->scoreType, info->scoreValue, info->bound, activeAnalysisPosition_->sideToMove())))
            : QStringLiteral("—");
        const auto wdl = info->wdl
            ? QString::fromStdString(zelyrachess::engine::formatWhiteWdl(zelyrachess::engine::toWhitePerspective(
                  *info->wdl, activeAnalysisPosition_->sideToMove())))
            : QString();
        const auto san = zelyrachess::engine::formatPvSan(*activeAnalysisPosition_, info->pvUci);
        QStringList sanMoves;
        for (const auto& move : san) sanMoves.push_back(QString::fromStdString(move));
        QString detail = tr("PV %1").arg(info->multiPv);
        if (info->depth) detail += QStringLiteral(" · ") + tr("Depth %1").arg(*info->depth);
        pvItem->setText(0, detail + QStringLiteral("   ") + sanMoves.join(QLatin1Char(' ')));
        pvItem->setText(1, wdl.isEmpty() ? score : score + QStringLiteral(" · ") + wdl);
        pvItem->setToolTip(0, tr("Double-click to add this line to the game tree.") +
            QStringLiteral("\n") + pvItem->text(0));
        pvItem->setToolTip(1, pvItem->text(1));
        QStringList pv;
        for (const auto& move : info->pvUci) pv.push_back(QString::fromStdString(move));
        pvItem->setData(0, Qt::UserRole + 2, pv);
        engineItem->setExpanded(true);
    }
    bool fullGameNodeStillCurrent(const FullGamePosition& entry) const {
        if (!board_ || entry.nodeId >= board_->game().nodeCount()) return false;
        const auto position = board_->game().positionAt(entry.nodeId);
        if (!position || QString::fromStdString(position->toFen()) != entry.fen) return false;
        if (entry.nodeId == 0) return true;
        return board_->game().parentOf(entry.nodeId) == entry.parentId &&
            QString::fromStdString(board_->game().sanAt(entry.nodeId).value_or("?")) == entry.san;
    }
    void playAnalysisVariation(QTreeWidgetItem* item) {
        if (!item || !item->parent() || !activeAnalysisPosition_ ||
            activeAnalysisPositionFen_ != QString::fromStdString(board_->game().position().toFen())) return;
        const auto variation = item->data(0, Qt::UserRole + 2).toStringList();
        if (variation.isEmpty()) return;
        auto cursor = board_->game().position();
        std::vector<zelyrachess::chess::Move> legalLine;
        for (const auto& token : variation) {
            const auto move = zelyrachess::notation::parseUci(cursor, token.toStdString());
            if (!move) break;
            const auto next = cursor.played(*move);
            if (!next) break;
            legalLine.push_back(*move);
            cursor = *next;
        }
        if (legalLine.empty()) return;
        for (const auto move : legalLine) {
            if (board_->game().status().outcome != zelyrachess::game::Outcome::Ongoing || !board_->playMove(move)) break;
        }
    }
    void launchEngine(const QString& program,const QStringList& arguments,const QString& argumentsText) {
        if (!dualViewActive_ || dualViewShowRightSidebar_) engineDock_->show();
        if(engine_.state()!=zelyrachess::engine::UciProcess::State::Stopped) {
            pendingEngineProgram_=program;
            pendingEngineArguments_=arguments;
            pendingEngineArgumentsText_=argumentsText;
            (void)engine_.stopSearch();
            engine_.shutdown();
            return;
        }
        startEngineProgram(program,arguments,argumentsText);
    }
    void syncPrimaryEngineToAnalysisManager(const QString& program, const QStringList& arguments) {
        if (program.isEmpty()) return;
        // Automatically mirror the engine selected in the Position tab into AnalysisManager
        // so the Live +5/-5 graph and full-game analysis work without selecting an engine twice.
        if (analysisManager_.engineCount() == 0) {
            const QString displayName = QFileInfo(program).completeBaseName();
            if (analysisManager_.addEngine({program, arguments, displayName})) {
                stopAnalyses_->setEnabled(true);
            }
        }
        if (gameAnalysisNoEngineHint_) {
            gameAnalysisNoEngineHint_->setVisible(analysisManager_.engineCount() == 0);
        }
    }

    void autoStartDefaultEngine(bool force = false) {
        if (!force && QGuiApplication::platformName() == QLatin1String("offscreen")) return;
        if (engine_.state() != zelyrachess::engine::UciProcess::State::Stopped && analysisManager_.engineCount() > 0) return;

        QString program;
        QStringList arguments;
        if (settings_) {
            const QString saved = settings_->value(QStringLiteral("engine/uci_program_v1")).toString().trimmed();
            if (!saved.isEmpty() && QFileInfo::exists(saved) && QFileInfo(saved).isExecutable()) {
                program = saved;
                arguments = settings_->value(QStringLiteral("engine/uci_arguments_v1")).toStringList();
            }
        }
        if (program.isEmpty()) {
            const auto detected = zelyrachess::engine::detectInstalledEngines();
            if (!detected.empty()) {
                program = detected.front().program;
                arguments = detected.front().arguments;
            }
        }
        if (program.isEmpty()) return;

        launchEngine(program, arguments, arguments.join(QLatin1Char(' ')));
        syncPrimaryEngineToAnalysisManager(program, arguments);
        if (autoLiveAnalysis_ && autoLiveAnalysis_->isChecked() && liveAnalysisTimer_) {
            liveAnalysisTimer_->start(350);
        }
    }

    void startEngine(const QString& program, const QStringList& arguments, const QString& argumentsText) {
        engineProgram_=program;
        engineArguments_=arguments;
        engineConfigurationInitialized_=false;
        appliedEngineMultiPv_ = -1;
        if(settings_) settings_->setValue("engine/uci_program_v1",engineProgram_);
        if(settings_) settings_->setValue("engine/uci_arguments_v1",engineArguments_);
        if(settings_) settings_->setValue("engine/uci_arguments_text_v1",argumentsText.isEmpty()?arguments.join(QLatin1Char(' ')):argumentsText);
        engineOutput_->clear();
        if(!engine_.start(engineProgram_,engineArguments_)) engineOutput_->appendPlainText(tr("Could not start engine."));
        if (analyzeFullGame_) analyzeFullGame_->setEnabled(true);
        if (analyzeFullGameAction_) analyzeFullGameAction_->setEnabled(true);
        if (analyzeWithEngines_) analyzeWithEngines_->setEnabled(true);
        if (analyzeWithEnginesAction_) analyzeWithEnginesAction_->setEnabled(true);
        if (configureAnalysisJobAction_) configureAnalysisJobAction_->setEnabled(true);
        if (gameAnalysisNoEngineHint_) gameAnalysisNoEngineHint_->setVisible(false);
    }
    QString engineOptionSettingKey(const QString& option) const {
        const auto engineId=QCryptographicHash::hash(engineProgram_.toUtf8(),QCryptographicHash::Sha256).toHex();
        return QStringLiteral("engine/options/")+QString::fromLatin1(engineId)+QLatin1Char('/')+QString::fromLatin1(QUrl::toPercentEncoding(option));
    }
    void applySavedEngineOptions() {
        engineConfigurationInitialized_=true;
        bool changed=false;
        if (const auto wdl = advertisedOption(QStringLiteral("UCI_ShowWDL"), zelyrachess::engine::UciOption::Type::Check)) {
            const auto key = engineOptionSettingKey(*wdl);
            const auto value = settings_ && settings_->contains(key)
                ? settings_->value(key).toString() : QStringLiteral("true");
            if ((value == QStringLiteral("true") || value == QStringLiteral("false")) && engine_.setOption(*wdl, value))
                changed = true;
        }
        if(!settings_) {
            if (changed && !engine_.isReady()) engineOutput_->appendPlainText(tr("Could not apply saved engine options."));
            return;
        }
        for(auto it=engine_.options().cbegin();it!=engine_.options().cend();++it) {
            const auto key=engineOptionSettingKey(it.key());
            if(!settings_->contains(key)) continue;
            const auto value=settings_->value(key).toString();
            if(!engine_.setOption(it.key(),value)) {
                engineOutput_->appendPlainText(tr("Saved engine option %1 is not valid for this engine and was ignored.").arg(it.key()));
                continue;
            }
            changed=true;
        }
        const auto limits=zelyrachess::engine::ResourceLimits::load(*settings_);
        const int effectiveMultiPv = currentRightPanelMultiPv();
        const QMap<QString,int> desired{{QStringLiteral("threads"),limits.maxThreads},
                                        {QStringLiteral("hash"),limits.maxHashMb},
                                        {QStringLiteral("multipv"),effectiveMultiPv}};
        for(auto option=engine_.options().cbegin();option!=engine_.options().cend();++option) {
            const auto key=option.key().toLower();
            const auto desiredValue=desired.constFind(key);
            if(desiredValue==desired.cend() || option->type!=zelyrachess::engine::UciOption::Type::Spin) continue;
            bool minOk=false,maxOk=false;
            const int minimum=option->minimum.toInt(&minOk), maximum=option->maximum.toInt(&maxOk);
            if(!minOk || !maxOk || minimum>maximum) continue;
            const int applied=std::clamp(*desiredValue,minimum,maximum);
            if(engine_.setOption(option.key(),QString::number(applied))) {
                changed=true;
                if (key == QStringLiteral("multipv")) appliedEngineMultiPv_ = applied;
            }
        }
        applySavedStrengthProfile();
        if (const auto ponder=advertisedOption(QStringLiteral("Ponder"),zelyrachess::engine::UciOption::Type::Check)) {
            const auto key=engineOptionSettingKey(*ponder);
            const auto value=settings_->value(key,engine_.options().value(*ponder).defaultValue).toString();
            if ((value==QStringLiteral("true") || value==QStringLiteral("false")) && engine_.setOption(*ponder,value)) changed=true;
        }
        if(changed && !engine_.isReady()) engineOutput_->appendPlainText(tr("Could not apply saved engine options."));
    }
    void showResourceLimits() {
        if(!settings_) {
            QMessageBox::information(this,tr("Engine resource limits"),tr("Resource limits are stored in application settings and are unavailable in this temporary window."));
            return;
        }
        auto limits=zelyrachess::engine::ResourceLimits::load(*settings_);
        QDialog dialog(this); zelyrachess::ui::enableDialogMaximizing(dialog); dialog.setWindowTitle(tr("Engine resource limits"));
        auto* layout=new QVBoxLayout(&dialog); auto* form=new QFormLayout;
        QSpinBox threads(&dialog); threads.setRange(1,zelyrachess::engine::ResourceLimits::hardwareThreads()); threads.setValue(limits.maxThreads);
        threads.setObjectName("engineMaxThreads");
        QSpinBox hash(&dialog); hash.setRange(1,16384); hash.setValue(limits.maxHashMb); hash.setSuffix(tr(" MB"));
        hash.setObjectName("engineHashMb");
        QSpinBox multipv(&dialog); multipv.setRange(1,8); multipv.setValue(limits.multiPv);
        multipv.setObjectName("engineMultiPv");
        form->addRow(tr("Maximum engine threads"),&threads); form->addRow(tr("Hash memory"),&hash); form->addRow(tr("MultiPV lines"),&multipv);
        layout->addLayout(form);
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);
        QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[&] {
            limits.maxThreads=threads.value(); limits.maxHashMb=hash.value(); limits.multiPv=multipv.value();
            limits.save(*settings_); dialog.accept();
        });
        QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject); layout->addWidget(buttons);
        dialog.exec();
        if(dialog.result()==QDialog::Accepted && engine_.state()==zelyrachess::engine::UciProcess::State::Ready) {
            if (rightPanelMultiPvCombo_) {
                rightPanelMultiPvCombo_->blockSignals(true);
                rightPanelMultiPvCombo_->setCurrentIndex(std::clamp(limits.multiPv, 1, 5) - 1);
                rightPanelMultiPvCombo_->blockSignals(false);
            }
            engineConfigurationInitialized_=false;
            applySavedEngineOptions();
        }
    }
    [[nodiscard]] int currentRightPanelMultiPv() const {
        if (!rightPanelMultiPvCombo_ || rightPanelMultiPvCombo_->currentIndex() < 0) return 3;
        return std::clamp(rightPanelMultiPvCombo_->currentData().toInt(), 1, 5);
    }
    void setEngineLogDetached(bool detached) {
        if (!engineOutput_ || !engineOutputDock_ || !engineLogTabLayout_) return;
        engineLogDetached_ = detached;
        if (detached) {
            engineLogTabLayout_->removeWidget(engineOutput_);
            engineOutput_->setParent(engineOutputDock_);
            engineOutputDock_->setWidget(engineOutput_);
            engineOutput_->show();
            engineOutputDock_->show();
            engineOutputDock_->raise();
            if (engineLogDetachedHint_) engineLogDetachedHint_->show();
        } else {
            engineOutputDock_->setWidget(nullptr);
            engineOutputDock_->hide();
            engineOutput_->setParent(engineLogTabLayout_->parentWidget());
            engineLogTabLayout_->addWidget(engineOutput_, 1);
            engineOutput_->show();
            if (engineLogDetachedHint_) engineLogDetachedHint_->hide();
        }
        if (detachEngineLogBtn_) {
            detachEngineLogBtn_->setText(detached
                ? QObject::tr("Dock in sidebar")
                : QObject::tr("Detach window"));
        }
        if (engineLogVisibilityAction_) {
            const QSignalBlocker blocker(engineLogVisibilityAction_);
            engineLogVisibilityAction_->setChecked(detached);
        }
    }
    void changeEvent(QEvent* event) override {
        QMainWindow::changeEvent(event);
        if (event && (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)) {
            refreshEnginePvDisplay();
        }
    }
    void refreshEnginePvDisplay() {
        if (!enginePv_) return;
        if (enginePvLines_.empty()) {
            enginePv_->clear();
            enginePv_->hide();
            return;
        }
        const bool isDarkUi = palette().color(QPalette::Window).lightness() < 128;
        const QString idxColor = isDarkUi ? QStringLiteral("#94a3b8") : QStringLiteral("#475569");
        const QString posColor = isDarkUi ? QStringLiteral("#4ade80") : QStringLiteral("#15803d");
        const QString negColor = isDarkUi ? QStringLiteral("#f87171") : QStringLiteral("#b91c1c");
        const QString eqColor  = isDarkUi ? QStringLiteral("#cbd5e1") : QStringLiteral("#334155");
        const QString stripeBg = isDarkUi ? QStringLiteral("rgba(255,255,255,0.05)") : QStringLiteral("rgba(15,23,42,0.05)");

        QString html = QStringLiteral("<table width='100%' cellspacing='0' cellpadding='0' style='font-size:10.5pt;'>");
        for (const auto& [idx, entry] : enginePvLines_) {
            const QString& scoreColor = (entry.sign > 0) ? posColor : (entry.sign < 0) ? negColor : eqColor;
            const QString rowBg = (idx % 2 == 0)
                ? QStringLiteral(" style='background:%1;'").arg(stripeBg)
                : QString{};
            html += QStringLiteral(
                "<tr%1>"
                "<td style='color:%2;font-weight:700;padding:3px 6px 3px 3px;white-space:nowrap;font-size:10.5pt;'>#%3</td>"
                "<td style='color:%4;font-weight:800;padding:3px 8px 3px 2px;white-space:nowrap;text-align:right;font-size:10.5pt;'>%5</td>"
                "<td style='padding:3px 3px;font-size:10.5pt;'>%6</td>"
                "</tr>")
                .arg(rowBg, idxColor)
                .arg(idx)
                .arg(scoreColor, entry.scoreText.toHtmlEscaped(), entry.movesText.toHtmlEscaped());
        }
        html += QStringLiteral("</table>");
        enginePv_->setText(html);
        enginePv_->show();
    }
    void exportCurrentLayoutAsDefault() {
        const QByteArray dockState = saveState(1);
        const QByteArray winGeom = saveGeometry();
        if (settings_) {
            settings_->setValue(QStringLiteral("ui/customDefaultDockState_v1"), dockState);
            settings_->setValue(QStringLiteral("ui/customDefaultRightPanelOrder_v1"), rightPanelOrder_);
            settings_->setValue(QStringLiteral("ui/customDefaultRightPanelHidden_v1"), rightPanelHidden_);
            settings_->sync();
        }
        const QString outPath = QFileDialog::getSaveFileName(
            this, QObject::tr("Export layout template (for sharing or global default)"),
            QDir::home().filePath(QStringLiteral("zelyrachess-default-layout.json")),
            QObject::tr("ZelyraChess Layout (*.json)"));
        if (outPath.isEmpty()) {
            statusBar()->showMessage(QObject::tr("Current layout saved locally as your default."), 4000);
            return;
        }
        QJsonArray orderArr, hiddenArr;
        for (const auto& k : rightPanelOrder_) orderArr.append(k);
        for (const auto& k : rightPanelHidden_) hiddenArr.append(k);
        const QJsonObject root{
            {QStringLiteral("schema"), QStringLiteral("zelyra-layout/v1")},
            {QStringLiteral("dockStateBase64"), QString::fromLatin1(dockState.toBase64())},
            {QStringLiteral("windowGeometryBase64"), QString::fromLatin1(winGeom.toBase64())},
            {QStringLiteral("rightPanelOrder"), orderArr},
            {QStringLiteral("rightPanelHidden"), hiddenArr},
            {QStringLiteral("multiPv"), currentRightPanelMultiPv()},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
        QSaveFile f(outPath);
        if (f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit()) {
            statusBar()->showMessage(QObject::tr("Layout saved as default and exported to %1").arg(outPath), 5000);
        } else {
            QMessageBox::warning(this, QObject::tr("Export failed"), QObject::tr("Could not write layout file."));
        }
    }
    void importLayoutTemplate() {
        const QString inPath = QFileDialog::getOpenFileName(
            this, QObject::tr("Import layout template"), QDir::homePath(),
            QObject::tr("ZelyraChess Layout (*.json);;All files (*)"));
        if (inPath.isEmpty()) return;
        QFile f(inPath);
        if (!f.open(QIODevice::ReadOnly)) return;
        const auto doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject() || doc.object().value(QStringLiteral("schema")).toString() != QStringLiteral("zelyra-layout/v1")) {
            QMessageBox::warning(this, QObject::tr("Invalid layout file"), QObject::tr("The selected file is not a valid zelyra-layout/v1 file."));
            return;
        }
        const auto obj = doc.object();
        const QByteArray dockState = QByteArray::fromBase64(obj.value(QStringLiteral("dockStateBase64")).toString().toLatin1());
        if (!dockState.isEmpty()) (void)restoreState(dockState, 1);
        QStringList order, hidden;
        for (const auto& v : obj.value(QStringLiteral("rightPanelOrder")).toArray()) order.push_back(v.toString());
        for (const auto& v : obj.value(QStringLiteral("rightPanelHidden")).toArray()) hidden.push_back(v.toString());
        if (!order.isEmpty()) setRightPanelOrderAndHidden(order, hidden);
        if (rightPanelMultiPvCombo_ && obj.contains(QStringLiteral("multiPv"))) {
            rightPanelMultiPvCombo_->setCurrentIndex(std::clamp(obj.value(QStringLiteral("multiPv")).toInt(3), 1, 5) - 1);
        }
        statusBar()->showMessage(QObject::tr("Layout template imported and applied."), 4000);
    }
    void applyRightPanelMultiPvToEngine() {
        if (!rightPanelMultiPvCombo_ || engine_.state() != zelyrachess::engine::UciProcess::State::Ready || engine_.isSearching()) return;
        const int desired = currentRightPanelMultiPv();
        for (auto option = engine_.options().cbegin(); option != engine_.options().cend(); ++option) {
            if (option.key().compare(QStringLiteral("MultiPV"), Qt::CaseInsensitive) != 0 ||
                option->type != zelyrachess::engine::UciOption::Type::Spin) {
                continue;
            }
            bool minOk = false, maxOk = false;
            const int minimum = option->minimum.toInt(&minOk);
            const int maximum = option->maximum.toInt(&maxOk);
            if (!minOk || !maxOk || minimum > maximum) break;
            const int applied = std::clamp(desired, minimum, maximum);
            if (applied != appliedEngineMultiPv_) {
                if (engine_.setOption(option.key(), QString::number(applied))) {
                    appliedEngineMultiPv_ = applied;
                }
            }
            break;
        }
    }
    void showAcademyMode() {
        if (!academyDialog_) {
            const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            const QString storePath = QDir(baseDir).filePath(QStringLiteral("academy/academy_v1.json"));
            academyDialog_ = new zelyrachess::ui::AcademyDialog(
                storePath,
                [this](const zelyrachess::chess::Position& pos) {
                    QString err;
                    (void)openGameInNewTab(zelyrachess::game::Game(pos), &err);
                },
                this);
            academyDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
        }
        academyDialog_->show();
        academyDialog_->raise();
        academyDialog_->activateWindow();
    }
    void showExamStudio() {
        if (!examStudioDialog_) {
            const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
            const QString storePath = QDir(baseDir).filePath(QStringLiteral("academy/exam_studio_v1.json"));
            examStudioDialog_ = new zelyrachess::ui::ExamStudioDialog(
                storePath,
                [this](const zelyrachess::chess::Position& pos) {
                    QString err;
                    (void)openGameInNewTab(zelyrachess::game::Game(pos), &err);
                },
                [this](bool locked) { setFairPlayEngineLock(locked); },
                this);
            examStudioDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
        }
        examStudioDialog_->show();
        examStudioDialog_->raise();
        examStudioDialog_->activateWindow();
    }
    void analyzePosition() {
        if (engine_.state() == zelyrachess::engine::UciProcess::State::AwaitingReadyOk ||
            engine_.state() == zelyrachess::engine::UciProcess::State::AwaitingUciOk) {
            pendingRestartPositionAnalysis_ = true;
            return;
        }
        if(engine_.state()!=zelyrachess::engine::UciProcess::State::Ready) return;
        if (engine_.isSearching()) {
            pendingRestartPositionAnalysis_ = true;
            (void)engine_.stopSearch();
            return;
        }
        pendingRestartPositionAnalysis_ = false;
        applyRightPanelMultiPvToEngine();
        auto position=board_->game().initialPosition();
        QStringList moves;
        const auto history=board_->game().allMoves();
        for(std::size_t i=0;i<board_->game().currentIndex();++i) {
            auto text=zelyrachess::notation::formatUci(position,history[i]);
            if(!text) { engineOutput_->appendPlainText(tr("Could not encode current game position.")); return; }
            moves.push_back(QString::fromStdString(*text));
            const auto next=position.played(history[i]);
            if(!next) { engineOutput_->appendPlainText(tr("Current game history is invalid.")); return; }
            position=*next;
        }
        engineAnalyzedPosition_=position;
        activeEngineNodeId_ = board_->game().currentNodeId();
        enginePvLines_.clear();
        enginePvBestMoves_.clear();
        engineScore_->setText(tr("Analyzing…")); engineMetrics_->clear(); enginePv_->clear(); enginePv_->hide();
        if(!sendEnginePosition(QString::fromStdString(board_->game().initialPosition().toFen()), moves,
                               board_->game().position().isChess960()) ||
           !(continuousAnalysis_->isChecked()?engine_.goInfinite():engine_.goDepth(depth_->value()))) {
            engineAnalyzedPosition_.reset();
            engineOutput_->appendPlainText(tr("Could not start analysis.")); return;
        }
        activeAnalysisGeneration_=engine_.searchGeneration();
        stopEngine_->setEnabled(true); stopEngineAction_->setEnabled(true);
        if (!dualViewActive_ || dualViewShowRightSidebar_) engineDock_->show();
    }
    static QString describeUciOption(const QString& optionName) {
        const QString k = optionName.trimmed().toLower();
        if (k == QStringLiteral("threads"))
            return QObject::tr("Number of CPU threads used in parallel. Higher values increase search speed; keep 1–2 cores free for the system.");
        if (k == QStringLiteral("hash"))
            return QObject::tr("Transposition table size in MB. Stores already calculated positions; 128–1024 MB is ideal for desktop analysis.");
        if (k == QStringLiteral("clear hash"))
            return QObject::tr("Clears all cached positions from the engine's transposition table immediately.");
        if (k == QStringLiteral("ponder"))
            return QObject::tr("Allows the engine to think during the opponent's clock time in engine games.");
        if (k == QStringLiteral("multipv"))
            return QObject::tr("Number of best candidate lines calculated and displayed in parallel (1 = fastest single line).");
        if (k == QStringLiteral("skill level"))
            return QObject::tr("Reduces playing strength artificially (0 = weakest, 20 = full strength) by introducing human-like inaccuracies.");
        if (k == QStringLiteral("uci_limitstrength"))
            return QObject::tr("Enables artificial playing strength reduction to the Elo rating configured in UCI_Elo.");
        if (k == QStringLiteral("uci_elo"))
            return QObject::tr("Target playing strength in Elo when UCI_LimitStrength is enabled.");
        if (k == QStringLiteral("uci_showwdl"))
            return QObject::tr("Reports Win / Draw / Loss probabilities (per mille) alongside centipawn evaluations.");
        if (k == QStringLiteral("uci_chess960"))
            return QObject::tr("Enables Chess960 (Fischer Random) castling notation and rules.");
        if (k == QStringLiteral("uci_analysemode"))
            return QObject::tr("Hints to the engine that it is running in interactive analysis mode rather than a timed game.");
        if (k == QStringLiteral("move overhead"))
            return QObject::tr("Safety buffer in milliseconds reserved for communication delay to avoid time forfeits in fast games.");
        if (k == QStringLiteral("slow mover"))
            return QObject::tr("Controls time usage aggressiveness (100 = normal; lower plays faster, higher thinks longer per move).");
        if (k == QStringLiteral("nodestime"))
            return QObject::tr("Use node count instead of wall-clock milliseconds for time management (0 = disabled).");
        if (k == QStringLiteral("minimum thinking time"))
            return QObject::tr("Minimum time in milliseconds the engine spends before outputting a move.");
        if (k == QStringLiteral("contempt"))
            return QObject::tr("Adjusts draw avoidance: positive values avoid draws, negative values prefer safer play.");
        if (k == QStringLiteral("syzygypath"))
            return QObject::tr("Directory path(s) to local Syzygy endgame tablebase files (.rtbw / .rtbz).");
        if (k == QStringLiteral("syzygyprobedepth"))
            return QObject::tr("Minimum search depth before probing Syzygy tablebases on disk (reduces disk I/O).");
        if (k == QStringLiteral("syzygy50moverule"))
            return QObject::tr("Respect the 50-move draw rule when querying Syzygy tablebases.");
        if (k == QStringLiteral("syzygyprobelimit"))
            return QObject::tr("Maximum number of pieces on the board for which Syzygy tablebases are probed.");
        if (k.startsWith(QStringLiteral("evalfile")))
            return QObject::tr("Path or name of the NNUE neural evaluation network file loaded by the engine.");
        if (k == QStringLiteral("numapolicy"))
            return QObject::tr("NUMA memory/CPU binding policy on multi-socket systems (auto is recommended).");
        if (k == QStringLiteral("debug log file"))
            return QObject::tr("Optional file path for writing raw UCI engine debug logs (leave empty to disable).");
        return QObject::tr("Engine-specific UCI parameter provided by this chess engine.");
    }

    static int uciOptionCategory(const QString& optionName) {
        const QString k = optionName.trimmed().toLower();
        if (k == QStringLiteral("threads") || k == QStringLiteral("hash") || k == QStringLiteral("clear hash") ||
            k == QStringLiteral("ponder") || k == QStringLiteral("move overhead") || k == QStringLiteral("slow mover") ||
            k == QStringLiteral("minimum thinking time") || k == QStringLiteral("nodestime") || k == QStringLiteral("numapolicy")) {
            return 0; // Performance & Memory
        }
        if (k == QStringLiteral("multipv") || k == QStringLiteral("skill level") || k == QStringLiteral("uci_limitstrength") ||
            k == QStringLiteral("uci_elo") || k == QStringLiteral("uci_showwdl") || k == QStringLiteral("uci_chess960") ||
            k == QStringLiteral("uci_analysemode") || k == QStringLiteral("contempt") || k.startsWith(QStringLiteral("evalfile"))) {
            return 1; // Analysis & Playing Strength
        }
        if (k.startsWith(QStringLiteral("syzygy"))) {
            return 2; // Endgame Tablebases (Syzygy)
        }
        return 3; // Additional Engine Options
    }

    void showEngineOptions() {
        if(engine_.state()!=zelyrachess::engine::UciProcess::State::Ready) return;
        const auto& options=engine_.options();
        if(options.isEmpty()) {
            QMessageBox::information(this,QObject::tr("Engine options"),QObject::tr("This engine did not advertise any configurable UCI options."));
            return;
        }
        QDialog dialog(this);
        zelyrachess::ui::enableDialogMaximizing(dialog);
        dialog.setObjectName("engineOptionsDialog");
        dialog.setWindowTitle(QObject::tr("Engine options"));
        dialog.resize(740, 600);

        auto* layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(10);

        // Professional engine header box
        auto* headerCard = new QFrame(&dialog);
        headerCard->setObjectName(QStringLiteral("engineOptionsHeaderCard"));
        headerCard->setFrameShape(QFrame::StyledPanel);
        auto* headerLayout = new QVBoxLayout(headerCard);
        headerLayout->setContentsMargins(12, 10, 12, 10);
        headerLayout->setSpacing(4);
        const QString engTitle = engine_.engineName().isEmpty()
            ? QFileInfo(engineProgram_).completeBaseName()
            : engine_.engineName();
        auto* titleLbl = new QLabel(QStringLiteral("<b>%1</b>%2")
            .arg(engTitle.toHtmlEscaped(),
                 engine_.engineAuthor().isEmpty()
                     ? QString{}
                     : QStringLiteral(" &nbsp;&middot;&nbsp; <span style='opacity:0.75;'>%1</span>").arg(engine_.engineAuthor().toHtmlEscaped())),
            headerCard);
        titleLbl->setStyleSheet(QStringLiteral("font-size: 11.5pt;"));
        auto* subLbl = new QLabel(
            QObject::tr("Configure UCI parameters for this engine. Settings are saved per engine profile and applied immediately on OK."),
            headerCard);
        subLbl->setWordWrap(true);
        subLbl->setStyleSheet(QStringLiteral("font-size: 9pt; opacity: 0.80;"));
        headerLayout->addWidget(titleLbl);
        headerLayout->addWidget(subLbl);
        layout->addWidget(headerCard);

        // Live filter box
        auto* filterEdit = new QLineEdit(&dialog);
        filterEdit->setObjectName(QStringLiteral("engineOptionsFilter"));
        filterEdit->setPlaceholderText(QObject::tr("Filter engine options by name or description…"));
        filterEdit->setClearButtonEnabled(true);
        layout->addWidget(filterEdit);

        auto* scroll = new QScrollArea(&dialog);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        auto* scrollContent = new QWidget(scroll);
        auto* scrollLayout = new QVBoxLayout(scrollContent);
        scrollLayout->setContentsMargins(2, 2, 6, 2);
        scrollLayout->setSpacing(10);

        const QStringList catTitles{
            QObject::tr("Performance & Memory"),
            QObject::tr("Analysis & Playing Strength"),
            QObject::tr("Endgame Tablebases (Syzygy)"),
            QObject::tr("Additional Engine Options"),
        };
        std::array<QGroupBox*, 4> groupBoxes{};
        std::array<QVBoxLayout*, 4> groupLayouts{};
        for (int c = 0; c < 4; ++c) {
            groupBoxes[static_cast<std::size_t>(c)] = new QGroupBox(catTitles[c], scrollContent);
            groupLayouts[static_cast<std::size_t>(c)] = new QVBoxLayout(groupBoxes[static_cast<std::size_t>(c)]);
            groupLayouts[static_cast<std::size_t>(c)]->setContentsMargins(10, 12, 10, 10);
            groupLayouts[static_cast<std::size_t>(c)]->setSpacing(8);
            groupBoxes[static_cast<std::size_t>(c)]->setVisible(false);
            scrollLayout->addWidget(groupBoxes[static_cast<std::size_t>(c)]);
        }

        struct OptionRowRef {
            int category = 3;
            QString searchBlob;
            QWidget* rowWidget = nullptr;
        };
        std::vector<OptionRowRef> rowRefs;
        QMap<QString, QWidget*> editors;

        for (auto it = options.cbegin(); it != options.cend(); ++it) {
            const auto& option = it.value();
            const int cat = uciOptionCategory(option.name);
            auto* parentBox = groupBoxes[static_cast<std::size_t>(cat)];
            parentBox->setVisible(true);

            auto* rowFrame = new QFrame(parentBox);
            rowFrame->setFrameShape(QFrame::StyledPanel);
            rowFrame->setStyleSheet(QStringLiteral("QFrame { border-radius: 7px; padding: 2px; }"));
            auto* rowH = new QHBoxLayout(rowFrame);
            rowH->setContentsMargins(8, 6, 8, 6);
            rowH->setSpacing(12);

            auto* textCol = new QVBoxLayout();
            textCol->setContentsMargins(0, 0, 0, 0);
            textCol->setSpacing(2);
            auto* nameLbl = new QLabel(QStringLiteral("<b>%1</b>").arg(option.name.toHtmlEscaped()), rowFrame);
            nameLbl->setStyleSheet(QStringLiteral("font-size: 10pt;"));
            const QString desc = describeUciOption(option.name);
            QString meta;
            if (option.type == zelyrachess::engine::UciOption::Type::Spin) {
                meta = QObject::tr("Default: %1 · Range: %2–%3").arg(option.defaultValue, option.minimum, option.maximum);
            } else if (!option.defaultValue.isEmpty() && option.defaultValue != QStringLiteral("<empty>")) {
                meta = QObject::tr("Default: %1").arg(option.defaultValue);
            }
            auto* descLbl = new QLabel(meta.isEmpty() ? desc : QStringLiteral("%1  (%2)").arg(desc, meta), rowFrame);
            descLbl->setWordWrap(true);
            descLbl->setStyleSheet(QStringLiteral("font-size: 8.8pt; opacity: 0.78;"));
            textCol->addWidget(nameLbl);
            textCol->addWidget(descLbl);
            rowH->addLayout(textCol, 1);

            QString initial = option.defaultValue;
            if (settings_ && settings_->contains(engineOptionSettingKey(option.name))) {
                initial = settings_->value(engineOptionSettingKey(option.name)).toString();
            }

            if (option.type == zelyrachess::engine::UciOption::Type::Button) {
                auto* btn = new QPushButton(option.name, rowFrame);
                btn->setMinimumWidth(140);
                btn->setToolTip(desc);
                QObject::connect(btn, &QPushButton::clicked, &dialog, [this, &dialog, name = option.name] {
                    if (!engine_.setOption(name, QString()) || !engine_.isReady()) {
                        QMessageBox::warning(&dialog, QObject::tr("Engine options"), QObject::tr("The engine rejected option %1.").arg(name));
                    }
                });
                rowH->addWidget(btn, 0, Qt::AlignVCenter);
            } else {
                QWidget* editor = nullptr;
                if (option.type == zelyrachess::engine::UciOption::Type::Check) {
                    auto* check = new QCheckBox(QObject::tr("Enabled"), rowFrame);
                    check->setObjectName(QStringLiteral("uciOption:") + option.name);
                    check->setChecked(initial == QStringLiteral("true"));
                    editor = check;
                } else if (option.type == zelyrachess::engine::UciOption::Type::Combo) {
                    auto* combo = new QComboBox(rowFrame);
                    combo->setObjectName(QStringLiteral("uciOption:") + option.name);
                    combo->setMinimumWidth(180);
                    combo->addItems(option.choices);
                    const int selected = combo->findText(initial);
                    if (selected >= 0) combo->setCurrentIndex(selected);
                    editor = combo;
                } else if (option.type == zelyrachess::engine::UciOption::Type::Spin) {
                    auto* field = new QLineEdit(rowFrame);
                    field->setObjectName(QStringLiteral("uciOption:") + option.name);
                    field->setText(initial == QStringLiteral("<empty>") ? QString() : initial);
                    field->setPlaceholderText(QObject::tr("Range %1–%2").arg(option.minimum, option.maximum));
                    field->setAlignment(Qt::AlignRight);
                    field->setFixedWidth(140);
                    editor = field;
                } else {
                    auto* field = new QLineEdit(rowFrame);
                    field->setObjectName(QStringLiteral("uciOption:") + option.name);
                    field->setText(initial == QStringLiteral("<empty>") ? QString() : initial);
                    field->setMinimumWidth(210);
                    editor = field;
                }
                editor->setToolTip(desc);
                editors.insert(option.name, editor);
                rowH->addWidget(editor, 0, Qt::AlignVCenter);
            }

            groupLayouts[static_cast<std::size_t>(cat)]->addWidget(rowFrame);
            rowRefs.push_back({cat, (option.name + QLatin1Char(' ') + desc).toLower(), rowFrame});
        }
        scrollLayout->addStretch(1);
        scroll->setWidget(scrollContent);
        layout->addWidget(scroll, 1);

        QObject::connect(filterEdit, &QLineEdit::textChanged, &dialog, [&rowRefs, &groupBoxes](const QString& q) {
            const QString needle = q.trimmed().toLower();
            std::array<bool, 4> anyVisible{false, false, false, false};
            for (const auto& r : rowRefs) {
                const bool show = needle.isEmpty() || r.searchBlob.contains(needle);
                r.rowWidget->setVisible(show);
                if (show) anyVisible[static_cast<std::size_t>(r.category)] = true;
            }
            for (int c = 0; c < 4; ++c) {
                groupBoxes[static_cast<std::size_t>(c)]->setVisible(anyVisible[static_cast<std::size_t>(c)]);
            }
        });

        auto* footerRow = new QHBoxLayout();
        auto* resetBtn = new QPushButton(QObject::tr("Reset defaults"), &dialog);
        QObject::connect(resetBtn, &QPushButton::clicked, &dialog, [&editors, &options] {
            for (auto it = editors.cbegin(); it != editors.cend(); ++it) {
                const auto& opt = options.value(it.key());
                if (auto* check = qobject_cast<QCheckBox*>(it.value())) {
                    check->setChecked(opt.defaultValue == QStringLiteral("true"));
                } else if (auto* combo = qobject_cast<QComboBox*>(it.value())) {
                    const int idx = combo->findText(opt.defaultValue);
                    if (idx >= 0) combo->setCurrentIndex(idx);
                } else if (auto* spin = qobject_cast<QSpinBox*>(it.value())) {
                    spin->setValue(opt.defaultValue.toInt());
                } else if (auto* field = qobject_cast<QLineEdit*>(it.value())) {
                    field->setText(opt.defaultValue == QStringLiteral("<empty>") ? QString() : opt.defaultValue);
                }
            }
        });
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        footerRow->addWidget(resetBtn);
        footerRow->addStretch(1);
        footerRow->addWidget(buttons);
        layout->addLayout(footerRow);

        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [this, &dialog, &editors, &options] {
            QMap<QString, QString> values;
            for (auto it = editors.cbegin(); it != editors.cend(); ++it) {
                if (auto* check = qobject_cast<QCheckBox*>(it.value())) values.insert(it.key(), check->isChecked() ? QStringLiteral("true") : QStringLiteral("false"));
                else if (auto* combo = qobject_cast<QComboBox*>(it.value())) values.insert(it.key(), combo->currentText());
                else if (auto* spin = qobject_cast<QSpinBox*>(it.value())) values.insert(it.key(), QString::number(spin->value()));
                else if (auto* field = qobject_cast<QLineEdit*>(it.value())) values.insert(it.key(), field->text());
            }
            for (auto it = values.cbegin(); it != values.cend(); ++it) {
                const auto& option = options.value(it.key());
                if (option.type != zelyrachess::engine::UciOption::Type::Spin) continue;
                bool valueOk = false, minOk = false, maxOk = false;
                const auto value = it.value().toLongLong(&valueOk), minimum = option.minimum.toLongLong(&minOk), maximum = option.maximum.toLongLong(&maxOk);
                if (!valueOk || !minOk || !maxOk || value < minimum || value > maximum) {
                    QMessageBox::warning(&dialog, QObject::tr("Engine options"), QObject::tr("Option %1 must be between %2 and %3.").arg(it.key(), option.minimum, option.maximum));
                    return;
                }
            }
            for (auto it = values.cbegin(); it != values.cend(); ++it) {
                if (!engine_.setOption(it.key(), it.value())) {
                    QMessageBox::warning(&dialog, QObject::tr("Engine options"), QObject::tr("The engine rejected option %1. Check its value and try again.").arg(it.key()));
                    return;
                }
            }
            if (!values.isEmpty() && !engine_.isReady()) {
                QMessageBox::warning(&dialog, QObject::tr("Engine options"), QObject::tr("The engine did not accept the updated options."));
                return;
            }
            if (settings_) {
                for (auto it = values.cbegin(); it != values.cend(); ++it) {
                    settings_->setValue(engineOptionSettingKey(it.key()), it.value());
                }
            }
            dialog.accept();
        });
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        dialog.exec();
    }

    void updateMoveListDisplayControls() {
        if (moveListOrderBtn_) {
            moveListOrderBtn_->setText(moveListTopToBottom_ ? QObject::tr("↓ 1 → N") : QObject::tr("↑ N → 1"));
            moveListOrderBtn_->setToolTip(moveListTopToBottom_
                ? QObject::tr("Move list order: top to bottom (1 → N). Click to switch to newest first.")
                : QObject::tr("Move list order: bottom to top (newest first). Click to switch to 1 → N."));
        }
        if (moveListStyleBtn_) {
            moveListStyleBtn_->setText(moveListShowFigurines_ ? QObject::tr("♞ Figurines") : QObject::tr("Classic"));
            moveListStyleBtn_->setToolTip(moveListShowFigurines_
                ? QObject::tr("Move list style: with piece figurines. Click to switch to classic move list.")
                : QObject::tr("Move list style: classic move list. Click to switch to piece figurines."));
        }
        auto syncAct = [](QAction* act, bool checked) {
            if (!act) return;
            const QSignalBlocker blocker(act);
            act->setChecked(checked);
        };
        syncAct(moveListTopToBottomAction_, moveListTopToBottom_);
        syncAct(moveListBottomToTopAction_, !moveListTopToBottom_);
        syncAct(moveListFigurinesAction_, moveListShowFigurines_);
        syncAct(moveListClassicAction_, !moveListShowFigurines_);
    }
    void setMoveListTopToBottom(bool topToBottom) {
        moveListTopToBottom_ = topToBottom;
        if (settings_) settings_->setValue(QStringLiteral("ui/moveListTopToBottom_v1"), moveListTopToBottom_);
        updateMoveListDisplayControls();
        updateMoves();
    }
    void setMoveListShowFigurines(bool showFigurines) {
        moveListShowFigurines_ = showFigurines;
        if (settings_) settings_->setValue(QStringLiteral("ui/moveListShowFigurines_v1"), moveListShowFigurines_);
        updateMoveListDisplayControls();
        updateMoves();
    }
    void updateMoves() {
        updateCapturedMaterialBars();
        updatePositionInsightCard();
        updateMoveNoteEditor();
        rebuildingMoves_ = true;
        const QSignalBlocker blocker(moves_);
        moves_->clear();
        moves_->setColumnCount(3);
        moves_->header()->setSectionResizeMode(0, QHeaderView::Fixed);
        moves_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
        moves_->header()->setSectionResizeMode(2, QHeaderView::Stretch);
        moves_->setColumnWidth(0, 42);
        const int rowHeight = moveListShowFigurines_ ? 44 : 30;
        auto* root = new QTreeWidgetItem(moves_, {tr("Start"), {}, {}});
        root->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(0));
        for (int column = 0; column < moves_->columnCount(); ++column) root->setSizeHint(column, QSize(0, rowHeight));
        auto rootFont = moves_->font();
        rootFont.setBold(true);
        root->setFont(0, rootFont);
        const auto currentNode = board_->game().currentNodeId();
        const auto displaySan = [](const std::string& san) {
            auto result = QString::fromStdString(san);
            const auto lang = QLocale().language();
            if (lang != QLocale::German && lang != QLocale::French && lang != QLocale::Spanish) return result;
            const auto localizedPiece = [lang](QChar symbol) -> char {
                if (lang == QLocale::German) {
                    switch (symbol.unicode()) {
                    case 'Q': return 'D'; case 'R': return 'T'; case 'B': return 'L'; case 'N': return 'S';
                    default: return '\0';
                    }
                }
                if (lang == QLocale::French) {
                    switch (symbol.unicode()) {
                    case 'K': return 'R'; case 'Q': return 'D'; case 'R': return 'T'; case 'B': return 'F'; case 'N': return 'C';
                    default: return '\0';
                    }
                }
                // Spanish
                switch (symbol.unicode()) {
                case 'K': return 'R'; case 'Q': return 'D'; case 'R': return 'T'; case 'B': return 'A'; case 'N': return 'C';
                default: return '\0';
                }
            };
            if (!result.isEmpty()) {
                const auto translated = localizedPiece(result.front());
                if (translated != '\0') result[0] = QLatin1Char(translated);
            }
            const auto promotion = result.indexOf(QLatin1Char('='));
            if (promotion >= 0 && promotion + 1 < result.size()) {
                const auto translated = localizedPiece(result.at(promotion + 1));
                if (translated != '\0') result[promotion + 1] = QLatin1Char(translated);
            }
            return result;
        };
        const auto fullmoveNumber = [](const zelyrachess::chess::Position& position) {
            bool ok = false;
            const auto number = QString::fromStdString(position.toFen()).section(QLatin1Char(' '), -1).toInt(&ok);
            return ok ? number : 1;
        };
        const auto setMoveCell = [&](QTreeWidgetItem* item, int column, std::size_t nodeId,
                                     const std::string& san, bool variation) {
            QString label = displaySan(san);
            if (variation) label += tr(" (variation)");
            const auto noteIt = nodeMoveNotes_.find(nodeId);
            const bool hasNote = noteIt != nodeMoveNotes_.end() && !noteIt->second.trimmed().isEmpty();
            if (hasNote) label += QStringLiteral(" ✎");
            item->setText(column, label);
            item->setData(column, Qt::UserRole, QVariant::fromValue<qulonglong>(nodeId));
            if (moveListShowFigurines_) {
                if (const auto parentNode = board_->game().parentOf(nodeId)) {
                    const auto before = board_->game().positionAt(*parentNode);
                    const auto move = board_->game().moveAt(nodeId);
                    if (before && move)
                        item->setData(column, MoveFigurineDelegate::FigurineRole,
                                      static_cast<int>(before->at(move->from % 8, move->from / 8)));
                }
            }
            if (variation) {
                auto variationFont = moves_->font();
                variationFont.setItalic(true);
                item->setFont(column, variationFont);
                item->setToolTip(column, hasNote ? noteIt->second : tr("Alternative move line"));
            } else if (hasNote) {
                item->setToolTip(column, noteIt->second);
            }
        };
        std::function<void(QTreeWidgetItem*, std::size_t, bool)> appendTurns = [&](QTreeWidgetItem* parentItem, std::size_t parentId, bool mainLine) {
            const auto children = board_->game().childrenOf(parentId);
            const auto parentPosition = board_->game().positionAt(parentId);
            if (!parentPosition) return;
            QTreeWidgetItem* mainLineAnchor = nullptr;
            for (std::size_t index = 0; index < children.size(); ++index) {
                const auto childId = children[index];
                const auto san = board_->game().sanAt(childId);
                if (!san) continue;
                const bool followsMainLine = mainLine && index == 0;
                auto* row = new QTreeWidgetItem;
                if (followsMainLine) {
                    if (moveListTopToBottom_)
                        moves_->addTopLevelItem(row);
                    else
                        moves_->insertTopLevelItem(0, row);
                    mainLineAnchor = row;
                } else if (mainLine && mainLineAnchor) {
                    mainLineAnchor->addChild(row);
                } else if (parentItem) {
                    parentItem->addChild(row);
                } else {
                    moves_->addTopLevelItem(row);
                }
                for (int column = 0; column < moves_->columnCount(); ++column) row->setSizeHint(column, QSize(0, rowHeight));
                const auto moveNumber = QString::number(fullmoveNumber(*parentPosition));
                if (parentPosition->sideToMove() == 'w') {
                    row->setText(0, moveNumber + QLatin1Char('.'));
                    setMoveCell(row, 1, childId, *san, index > 0);
                    const auto blackChildren = board_->game().childrenOf(childId);
                    if (!blackChildren.empty()) {
                        if (const auto blackSan = board_->game().sanAt(blackChildren.front()))
                            setMoveCell(row, 2, blackChildren.front(), *blackSan, false);
                        for (std::size_t blackIndex = 1; blackIndex < blackChildren.size(); ++blackIndex) {
                            const auto blackId = blackChildren[blackIndex];
                            const auto blackAlternative = board_->game().sanAt(blackId);
                            if (!blackAlternative) continue;
                            auto* alternativeRow = new QTreeWidgetItem(row, {{}, {}, {}});
                            for (int column = 0; column < moves_->columnCount(); ++column)
                                alternativeRow->setSizeHint(column, QSize(0, rowHeight));
                            alternativeRow->setText(0, moveNumber + QStringLiteral("…"));
                            setMoveCell(alternativeRow, 2, blackId, *blackAlternative, true);
                            appendTurns(alternativeRow, blackId, false);
                        }
                        appendTurns(followsMainLine ? nullptr : row, blackChildren.front(), followsMainLine);
                    } else {
                        appendTurns(followsMainLine ? nullptr : row, childId, followsMainLine);
                    }
                } else {
                    row->setText(0, moveNumber + QStringLiteral("…"));
                    setMoveCell(row, 2, childId, *san, index > 0);
                    appendTurns(followsMainLine ? nullptr : row, childId, followsMainLine);
                }
            }
        };
        appendTurns(nullptr, 0, true);
        const int startMarkerHeight = moveListTopToBottom_
            ? rowHeight
            : (currentNode == 0 ? 40 : std::max(240, moves_->viewport()->height()));
        for (int column = 0; column < moves_->columnCount(); ++column)
            root->setSizeHint(column, QSize(0, startMarkerHeight));
        std::function<QTreeWidgetItem*(QTreeWidgetItem*, std::size_t)> findNode = [&](QTreeWidgetItem* parentItem, std::size_t nodeId) -> QTreeWidgetItem* {
            for (int i = 0; i < parentItem->childCount(); ++i) {
                auto* child = parentItem->child(i);
                for (int column = 0; column < moves_->columnCount(); ++column)
                    if (child->data(column, Qt::UserRole).isValid() && child->data(column, Qt::UserRole).toULongLong() == nodeId) return child;
                if (auto* found = findNode(child, nodeId)) return found;
            }
            return nullptr;
        };
        const auto findTopLevelNode = [&](std::size_t nodeId) -> QTreeWidgetItem* {
            for (int index = 0; index < moves_->topLevelItemCount(); ++index) {
                auto* item = moves_->topLevelItem(index);
                for (int column = 0; column < moves_->columnCount(); ++column)
                    if (item->data(column, Qt::UserRole).isValid() && item->data(column, Qt::UserRole).toULongLong() == nodeId) return item;
                if (auto* found = findNode(item, nodeId)) return found;
            }
            return nullptr;
        };
        const auto scrollHint = moveListTopToBottom_ ? QAbstractItemView::EnsureVisible : QAbstractItemView::PositionAtTop;
        if (currentNode == 0) {
            moves_->setCurrentItem(root);
            moves_->scrollToItem(root, scrollHint);
        }
        else if (auto* selected = findTopLevelNode(currentNode)) {
            int column = 1;
            if (!selected->data(column, Qt::UserRole).isValid() || selected->data(column, Qt::UserRole).toULongLong() != currentNode)
                column = 2;
            moves_->setCurrentItem(selected, column);
            moves_->scrollToItem(selected, scrollHint);
        }
        root->setExpanded(true);
        moves_->expandAll();
        if (moves_->currentItem()) moves_->scrollToItem(moves_->currentItem(), scrollHint);
        rebuildingMoves_ = false;
    }
    void applyVariationOrder() {
        std::map<std::size_t, std::vector<std::size_t>> orderedNodes;
        std::function<void(QTreeWidgetItem*)> collect = [&](QTreeWidgetItem* item) {
            if (!item) return;
            for (int column = 1; column < moves_->columnCount(); ++column) {
                const auto nodeData = item->data(column, Qt::UserRole);
                if (!nodeData.isValid()) continue;
                const auto nodeId = static_cast<std::size_t>(nodeData.toULongLong());
                if (const auto parent = board_->game().parentOf(nodeId)) orderedNodes[*parent].push_back(nodeId);
            }
            for (int i = 0; i < item->childCount(); ++i) collect(item->child(i));
        };
        for (int index = 0; index < moves_->topLevelItemCount(); ++index) collect(moves_->topLevelItem(index));
        bool valid = moves_->topLevelItemCount() > 0;
        std::vector<std::pair<std::size_t, std::vector<std::size_t>>> groups;
        for (auto& [parent, order] : orderedNodes) {
            const auto children = board_->game().childrenOf(parent);
            auto sortedOrder = order;
            auto sortedChildren = children;
            std::sort(sortedOrder.begin(), sortedOrder.end());
            std::sort(sortedChildren.begin(), sortedChildren.end());
            if (sortedOrder != sortedChildren) { valid = false; break; }
            groups.emplace_back(parent, std::move(order));
        }
        if (valid) for (const auto& [parent, order] : groups)
            if (!board_->reorderGameVariations(parent, order)) { valid = false; break; }
        if (valid) board_->notifyGameTreeChanged();
        else updateMoves();
    }
    Board* board_; // current tab's board, owned by tabs_
    QTabWidget* tabs_ = nullptr;
    QSplitter* centralSplitter_ = nullptr;
    QStackedWidget* mainCenterStack_ = nullptr;
    QByteArray preVariantWindowState_;
    QPointer<zelyrachess::ui::ChessVariantsDialog> embeddedVariantView_;
    QPointer<zelyrachess::ui::XiangqiDialog> embeddedXiangqiView_;
    QWidget* whiteViewContainer_ = nullptr;
    QWidget* dualViewContainer_ = nullptr;
    Board* dualViewBoard_ = nullptr;
    void updateCapturedMaterialBars() {
        if (!board_ || !topCapturedBar_ || !bottomCapturedBar_) return;
        const auto snap = zelyrachess::ui::computeCapturedMaterial(board_->currentPosition());
        const auto pieceSet = board_->boardAppearance().pieces;
        const bool flipped = board_->isFlipped();
        QString whiteName = board_->property("zelyraWhiteLabel").toString().trimmed();
        if (whiteName.isEmpty()) {
            whiteName = QString::fromStdString(board_->game().whitePlayerName());
        }
        QString blackName = board_->property("zelyraBlackLabel").toString().trimmed();
        if (blackName.isEmpty()) {
            blackName = QString::fromStdString(board_->game().blackPlayerName());
        }
        if (!flipped) {
            topCapturedBar_->updateDisplay(false, snap.capturedByBlack, -snap.whiteAdvantage, pieceSet, blackName);
            bottomCapturedBar_->updateDisplay(true, snap.capturedByWhite, snap.whiteAdvantage, pieceSet, whiteName);
        } else {
            topCapturedBar_->updateDisplay(true, snap.capturedByWhite, snap.whiteAdvantage, pieceSet, whiteName);
            bottomCapturedBar_->updateDisplay(false, snap.capturedByBlack, -snap.whiteAdvantage, pieceSet, blackName);
        }
        if (dualTopCapturedBar_ && dualBottomCapturedBar_) {
            const auto dualPieceSet = dualViewBoard_ ? dualViewBoard_->boardAppearance().pieces : pieceSet;
            dualTopCapturedBar_->updateDisplay(true, snap.capturedByWhite, snap.whiteAdvantage, dualPieceSet, whiteName);
            dualBottomCapturedBar_->updateDisplay(false, snap.capturedByBlack, -snap.whiteAdvantage, dualPieceSet, blackName);
        }
        if (gameInfoBanner_) {
            const QString banner = board_->property("zelyraGameBanner").toString().trimmed();
            if (banner.isEmpty() || dualViewActive_) {
                gameInfoBanner_->clear();
                gameInfoBanner_->hide();
            } else {
                gameInfoBanner_->setText(banner);
                gameInfoBanner_->show();
            }
        }
    }

    void updatePositionInsightCard() {
        if (!board_ || !positionInsightCard_) return;
        const QString opening = (openingLabel_ && !openingLabel_->text().isEmpty()
                                 && !openingLabel_->text().contains(QStringLiteral("not classified"), Qt::CaseInsensitive)
                                 && !openingLabel_->text().contains(QStringLiteral("nicht klassifiziert"), Qt::CaseInsensitive))
            ? openingLabel_->text() : QString();
        positionInsightCard_->updateFromPosition(board_->currentPosition(), opening);
    }

    QWidget* whiteViewHeader_ = nullptr;
    QLabel* whiteViewLabel_ = nullptr;
    QToolButton* dualViewSidebarBtn_ = nullptr;
    QAction* dualViewSidebarAction_ = nullptr;
    QLabel* gameInfoBanner_ = nullptr;
    zelyrachess::ui::PositionInsightCard* positionInsightCard_ = nullptr;
    zelyrachess::ui::CapturedMaterialBar* topCapturedBar_ = nullptr;
    zelyrachess::ui::CapturedMaterialBar* bottomCapturedBar_ = nullptr;
    zelyrachess::ui::CapturedMaterialBar* dualTopCapturedBar_ = nullptr;
    zelyrachess::ui::CapturedMaterialBar* dualBottomCapturedBar_ = nullptr;
    QLabel* whiteViewStatus_ = nullptr;
    QWidget* dualViewHeader_ = nullptr;
    QLabel* dualViewLabel_ = nullptr;
    QLabel* dualViewStatus_ = nullptr;
    QToolButton* dualViewDetachBtn_ = nullptr;
    QAction* detachDualViewAction_ = nullptr;
    bool dualViewActive_ = false;
    bool dualViewDetached_ = false;
    bool dualViewShowRightSidebar_ = true;
    bool dualViewSideDocksHidden_ = false;
    bool dualViewSyncingGeometry_ = false;
    bool previousBoardFlipped_ = false;
    QList<int> previousCentralSizes_;
    std::vector<std::pair<QDockWidget*, bool>> savedSideDockVisibility_;
    std::map<int, std::unique_ptr<TabRecovery>> tabRecovery_;
    QDockWidget* dock_; // owned by QMainWindow
    QDockWidget* engineOutputDock_ = nullptr;
    VariationTreeWidget* moves_; // owned by dock_
    bool rebuildingMoves_ = false;
    QSettings* settings_; // non-owning; must outlive the window
    zelyrachess::engine::AnalysisQueue analysisQueue_;
    zelyrachess::analysis::AnalysisEvidenceStore analysisEvidenceStore_;
    zelyrachess::analysis::BookmarkAndNoteStore bookmarkStore_;
    zelyrachess::opening::OpeningBookLearner bookLearner_;
    zelyrachess::learning::LearningProgressStore learningProgressStore_;
    zelyrachess::learning::LearnerProfileStore learnerProfileStore_;
    zelyrachess::learning::IndexedTacticsLibrary tacticsLibrary_;
    zelyrachess::learning::HistoricalLessonNoteStore historicalNoteStore_;
    zelyrachess::learning::ExamHistoryStore examHistoryStore_;
    zelyrachess::learning::LocalBookLibrary localBookLibrary_;
    zelyrachess::learning::BookReaderStore bookReaderStore_;
    zelyrachess::analysis::LocalChangeHistory changeHistory_;
    zelyrachess::engine::AnalysisJobConfig activeJobConfig_;
    zelyrachess::ui::SessionStore sessionStore_;
    std::shared_ptr<zelyrachess::ui::RecoveryLease> recoveryLease_;
    zelyrachess::ui::RecoveryQueue recoveryQueue_;
    zelyrachess::ui::RecoveryStatus* recoveryStatus_;
    zelyrachess::engine::UciProcess engine_;
    zelyrachess::engine::EngineMatch engineMatch_;
    zelyrachess::engine::AnalysisManager analysisManager_;
    std::unique_ptr<zelyrachess::engine::DatabaseBatchAnalyzer> databaseBatchAnalyzer_;
    QString engineProgram_;
    QString engineMatchWhiteProgram_;
    QString engineMatchBlackProgram_;
    QStringList engineMatchWhiteArguments_;
    QStringList engineMatchBlackArguments_;
    QString pendingEngineMatchWhiteProgram_;
    QString pendingEngineMatchBlackProgram_;
    QStringList pendingEngineMatchWhiteArguments_;
    QStringList pendingEngineMatchBlackArguments_;
    std::string pendingEngineMatchWhiteName_ = "White engine";
    std::string pendingEngineMatchBlackName_ = "Black engine";
    std::optional<PendingGameSetup> pendingNewGameSetup_;
    QProcess* engineInstallerProcess_ = nullptr;
    int gameSearchDepth_ = 7;
    int gameDifficultyLevel_ = 2;
    bool gameStrengthUsesUciOption_ = false;
    QDockWidget* engineDock_;
    bool restoredDockLayout_ = false;
    QMenu* fileMenu_ = nullptr;
    QMenu* engineMenu_;
    QMenu* enginePlayMenu_ = nullptr;
    QMenu* engineAnalysisMenu_ = nullptr;
    QMenu* engineManageMenu_ = nullptr;
    QMenu* engineOpeningMenu_ = nullptr;
    QAction* manageTablebasesAction_ = nullptr;
    QAction* openingBookAction_ = nullptr;
    void showOpeningResearch() {
        if (!board_) return;
        (void)bookLearner_.load();
        std::vector<zelyrachess::opening::LocalGameSummary> localGames;
        if (tabs_) {
            for (int i = 0; i < tabs_->count(); ++i) {
                auto* b = dynamic_cast<Board*>(tabs_->widget(i));
                if (!b) continue;
                const auto& g = b->game();
                zelyrachess::opening::LocalGameSummary summary;
                summary.sourceLabel = tr("Open tab: %1").arg(tabs_->tabText(i));
                summary.white = QString::fromStdString(g.whitePlayerName());
                summary.black = QString::fromStdString(g.blackPlayerName());
                summary.result = QStringLiteral("*");
                summary.pgn = QString::fromStdString(zelyrachess::notation::formatGamePgn(g).value_or(""));
                localGames.push_back(std::move(summary));
            }
        }
        zelyrachess::ui::OpeningResearchDialog dialog(
            QString::fromStdString(board_->currentPosition().toFen()),
            bookLearner_, localGames, this);
        dialog.exec();
    }

    QAction* openingAdvisorAction_ = nullptr;
    QAction* openingResearchAction_ = nullptr;
    QAction* endgameAction_ = nullptr;
    QPointer<zelyrachess::ui::OpeningDialog> openingWorkspace_;
    QPointer<zelyrachess::ui::EndgameDialog> endgameExplorer_;
    std::function<void(zelyrachess::ui::GameSound)> gameSoundHandler_;
    QMenu* databaseMenu_ = nullptr;
    QMenu* dataPackagesSubMenu_ = nullptr;
    bool databaseFileRunning_ = false;
    QAction* localLibraryAction_ = nullptr;
    QAction* positionIndexAction_ = nullptr;
    bool positionIndexRunning_ = false;
    bool libraryImportRunning_ = false;
    bool onlineLibraryRunning_ = false;
    QStringList databaseCatalog_;
    QString selectedDatabasePath_;
    QAction* playEngineAction_;
    QAction* moveEngineNowAction_ = nullptr;
    QAction* manageEnginesAction_ = nullptr;
    QAction* engineMatchAction_ = nullptr;
    QAction* tournamentLabAction_ = nullptr;
    void showLearningCenter() {
        if (learningCenterDialog_) {
            learningCenterDialog_->showNormal();
            learningCenterDialog_->raise();
            learningCenterDialog_->activateWindow();
            return;
        }
        const auto appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        (void)learnerProfileStore_.load();
        (void)tacticsLibrary_.load();
        (void)historicalNoteStore_.load();
        (void)examHistoryStore_.load();
        (void)localBookLibrary_.loadIndex();
        (void)bookReaderStore_.load();
        const auto activeId = learnerProfileStore_.activeProfile().id;
        learningProgressStore_.setFilePath(learnerProfileStore_.progressFilePathFor(activeId, appDataDir));
        (void)learningProgressStore_.load();
        const bool isGerman = QLocale().language() == QLocale::German;
        auto courses = zelyrachess::learning::builtInCurriculumCourses(isGerman);
        learningCenterDialog_ = new zelyrachess::ui::LearningCenterDialog(
            std::move(courses), learningProgressStore_,
            [this](const QString& fen) {
                if (const auto pos = zelyrachess::chess::Position::fromFen(fen.toStdString())) {
                    QString error;
                    (void)openGameInNewTab(zelyrachess::game::Game(*pos), &error);
                    this->raise();
                    this->activateWindow();
                }
            }, nullptr, &learnerProfileStore_, appDataDir,
            &tacticsLibrary_, &historicalNoteStore_,
            [this](const zelyrachess::learning::HistoricalGameLesson& lesson, int plyIndex) {
                zelyrachess::game::Game g(*zelyrachess::chess::Position::fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
                if (lesson.parseToGame(g)) {
                    (void)g.selectNode(static_cast<std::size_t>(std::max(0, plyIndex)));
                    showStandardMainBoard();
                    QString error;
                    if (openGameInNewTab(std::move(g), &error) && board_) {
                        QStringList parts;
                        if (!lesson.title.trimmed().isEmpty()) {
                            parts.push_back(QStringLiteral("<b>%1</b>").arg(lesson.title.toHtmlEscaped()));
                        }
                        QString eventYear = lesson.event.trimmed();
                        if (lesson.year > 0) {
                            eventYear = eventYear.isEmpty()
                                ? QString::number(lesson.year)
                                : QStringLiteral("%1 (%2)").arg(eventYear).arg(lesson.year);
                        }
                        if (!eventYear.isEmpty()) parts.push_back(eventYear.toHtmlEscaped());
                        if (!lesson.summary.trimmed().isEmpty()) parts.push_back(lesson.summary.toHtmlEscaped());
                        board_->setProperty("zelyraGameBanner", parts.join(QStringLiteral(" · ")));
                        if (tabs_) {
                            const int tabIdx = tabs_->indexOf(board_);
                            if (tabIdx >= 0 && !lesson.title.trimmed().isEmpty()) {
                                const QString shortTitle = lesson.title.size() > 34
                                    ? lesson.title.left(31) + QStringLiteral("…")
                                    : lesson.title;
                                tabs_->setTabText(tabIdx, shortTitle);
                            }
                        }
                        updateCapturedMaterialBars();
                    }
                    this->raise();
                    this->activateWindow();
                }
            }, isGerman, &examHistoryStore_, &localBookLibrary_, &bookReaderStore_);
        learningCenterDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
        learningCenterDialog_->setWindowModality(Qt::NonModal);
        learningCenterDialog_->setWindowFlag(Qt::Window, true);
        QObject::connect(this, &QObject::destroyed, learningCenterDialog_, &QWidget::close);
        learningCenterDialog_->show();
        learningCenterDialog_->raise();
        learningCenterDialog_->activateWindow();
    }

    QPointer<zelyrachess::ui::LearningCenterDialog> learningCenterDialog_;

    void showOnlinePlayDialog(int tabIndex = 0) {
        if (onlinePlayDialog_) {
            onlinePlayDialog_->selectTab(tabIndex);
            onlinePlayDialog_->showFullScreen();
            onlinePlayDialog_->raise();
            onlinePlayDialog_->activateWindow();
            return;
        }
        const auto appearance = board_ ? board_->boardAppearance() : zelyrachess::ui::BoardAppearance{};
        onlinePlayDialog_ = new zelyrachess::ui::OnlinePlayDialog(
            appearance,
            [this](const zelyrachess::game::Game& onlineGame, const QString& /*title*/) {
                QString error;
                (void)openGameInNewTab(onlineGame, &error);
                this->raise();
                this->activateWindow();
            },
            settings_,
            nullptr);
        onlinePlayDialog_->selectTab(tabIndex);
        onlinePlayDialog_->setAttribute(Qt::WA_DeleteOnClose, true);
        onlinePlayDialog_->setWindowModality(Qt::NonModal);
        onlinePlayDialog_->setWindowFlag(Qt::Window, true);
        onlinePlayDialog_->onLiveOnlineGameActiveChanged = [this](bool active) {
            setFairPlayEngineLock(active);
        };
        QObject::connect(onlinePlayDialog_, &QObject::destroyed, this, [this] {
            setFairPlayEngineLock(false);
        });
        QObject::connect(this, &QObject::destroyed, onlinePlayDialog_, &QWidget::close);
        onlinePlayDialog_->showFullScreen();
        onlinePlayDialog_->raise();
        onlinePlayDialog_->activateWindow();
    }

    static QStringList defaultRightPanelOrder() {
        return {
            QStringLiteral("insight"),
            QStringLiteral("liveGraph"),
            QStringLiteral("engineSummary"),
            QStringLiteral("engineControls"),
            QStringLiteral("quickAccess")
        };
    }

    QWidget* rightPanelWidgetForKey(const QString& key) const {
        if (key == QLatin1String("insight")) return positionInsightCard_;
        if (key == QLatin1String("liveGraph")) return liveEvaluationGraph_;
        if (key == QLatin1String("engineSummary")) return engineSummaryCard_;
        if (key == QLatin1String("engineControls")) return engineControlsCard_;
        if (key == QLatin1String("quickAccess")) return positionQuickActionsCard_;
        return nullptr;
    }

    static QString rightPanelLabelForKey(const QString& key) {
        if (key == QLatin1String("insight")) return QObject::tr("Position Telemetry Dashboard");
        if (key == QLatin1String("liveGraph")) return QObject::tr("Live +5/−5 Evaluation Graph");
        if (key == QLatin1String("engineSummary")) return QObject::tr("Engine Evaluation & Principal Variation");
        if (key == QLatin1String("engineControls")) return QObject::tr("Engine Controls");
        if (key == QLatin1String("quickAccess")) return QObject::tr("Studio Quick Access");
        return key;
    }

    void loadRightPanelLayoutSettings() {
        const QStringList defaults = defaultRightPanelOrder();
        QStringList loaded = settings_
            ? settings_->value(QStringLiteral("ui/rightPanelOrder_v1"), defaults).toStringList()
            : defaults;
        rightPanelOrder_.clear();
        for (const auto& k : loaded) {
            if (defaults.contains(k) && !rightPanelOrder_.contains(k)) rightPanelOrder_.append(k);
        }
        for (const auto& k : defaults) {
            if (!rightPanelOrder_.contains(k)) rightPanelOrder_.append(k);
        }
        rightPanelHidden_ = settings_
            ? settings_->value(QStringLiteral("ui/rightPanelHidden_v1")).toStringList()
            : QStringList{};
    }

    void applyRightPanelLayout() {
        if (!positionLayout_) return;
        for (const auto& key : defaultRightPanelOrder()) {
            if (auto* w = rightPanelWidgetForKey(key)) positionLayout_->removeWidget(w);
        }
        // Remove trailing stretch items before re-adding widgets in the user's chosen order.
        for (int i = positionLayout_->count() - 1; i >= 0; --i) {
            if (positionLayout_->itemAt(i)->spacerItem()) {
                delete positionLayout_->takeAt(i);
            }
        }
        for (const auto& key : rightPanelOrder_) {
            if (auto* w = rightPanelWidgetForKey(key)) {
                positionLayout_->addWidget(w);
                w->setVisible(!rightPanelHidden_.contains(key));
            }
        }
        positionLayout_->addStretch(1);
    }

    void setRightPanelOrderAndHidden(const QStringList& order, const QStringList& hidden) {
        const QStringList defaults = defaultRightPanelOrder();
        rightPanelOrder_.clear();
        for (const auto& k : order) {
            if (defaults.contains(k) && !rightPanelOrder_.contains(k)) rightPanelOrder_.append(k);
        }
        for (const auto& k : defaults) {
            if (!rightPanelOrder_.contains(k)) rightPanelOrder_.append(k);
        }
        rightPanelHidden_ = hidden;
        if (settings_) {
            settings_->setValue(QStringLiteral("ui/rightPanelOrder_v1"), rightPanelOrder_);
            settings_->setValue(QStringLiteral("ui/rightPanelHidden_v1"), rightPanelHidden_);
        }
        applyRightPanelLayout();
    }

    [[nodiscard]] QStringList rightPanelOrder() const { return rightPanelOrder_; }
    [[nodiscard]] QStringList rightPanelHidden() const { return rightPanelHidden_; }

    void customizeRightPanelLayout() {
        QDialog dlg(this);
        dlg.setObjectName(QStringLiteral("customizeRightPanelDialog"));
        dlg.setWindowTitle(QObject::tr("Customize Right Sidebar"));
        dlg.resize(440, 360);
        auto* root = new QVBoxLayout(&dlg);
        auto* info = new QLabel(
            QObject::tr("Check modules to show or hide them. Drag items or use Up/Down to arrange the order:"), &dlg);
        info->setWordWrap(true);
        root->addWidget(info);

        auto* list = new QListWidget(&dlg);
        list->setObjectName(QStringLiteral("rightPanelModulesList"));
        list->setDragDropMode(QAbstractItemView::InternalMove);
        list->setDefaultDropAction(Qt::MoveAction);
        for (const auto& key : rightPanelOrder_) {
            auto* item = new QListWidgetItem(rightPanelLabelForKey(key), list);
            item->setData(Qt::UserRole, key);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsDragEnabled);
            item->setCheckState(rightPanelHidden_.contains(key) ? Qt::Unchecked : Qt::Checked);
        }
        root->addWidget(list, 1);

        auto* moveRow = new QHBoxLayout();
        auto* upBtn = new QPushButton(QObject::tr("Move up"), &dlg);
        auto* downBtn = new QPushButton(QObject::tr("Move down"), &dlg);
        auto* resetBtn = new QPushButton(QObject::tr("Reset defaults"), &dlg);
        QObject::connect(upBtn, &QPushButton::clicked, &dlg, [list] {
            const int r = list->currentRow();
            if (r > 0) {
                auto* it = list->takeItem(r);
                list->insertItem(r - 1, it);
                list->setCurrentRow(r - 1);
            }
        });
        QObject::connect(downBtn, &QPushButton::clicked, &dlg, [list] {
            const int r = list->currentRow();
            if (r >= 0 && r < list->count() - 1) {
                auto* it = list->takeItem(r);
                list->insertItem(r + 1, it);
                list->setCurrentRow(r + 1);
            }
        });
        QObject::connect(resetBtn, &QPushButton::clicked, &dlg, [list] {
            list->clear();
            for (const auto& key : defaultRightPanelOrder()) {
                auto* item = new QListWidgetItem(rightPanelLabelForKey(key), list);
                item->setData(Qt::UserRole, key);
                item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsDragEnabled);
                item->setCheckState(Qt::Checked);
            }
        });
        moveRow->addWidget(upBtn);
        moveRow->addWidget(downBtn);
        moveRow->addStretch(1);
        moveRow->addWidget(resetBtn);
        root->addLayout(moveRow);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        root->addWidget(buttons);

        if (dlg.exec() != QDialog::Accepted) return;
        QStringList newOrder;
        QStringList newHidden;
        for (int i = 0; i < list->count(); ++i) {
            auto* item = list->item(i);
            const QString key = item->data(Qt::UserRole).toString();
            newOrder.append(key);
            if (item->checkState() != Qt::Checked) newHidden.append(key);
        }
        setRightPanelOrderAndHidden(newOrder, newHidden);
    }

public:
    void setFairPlayEngineLock(bool locked) {
        if (fairPlayEngineLocked_ == locked) return;
        fairPlayEngineLocked_ = locked;
        if (locked) {
            (void)engine_.stopSearch();
            analysisManager_.stop();
        }
        if (engineAnalysisMenu_) engineAnalysisMenu_->setEnabled(!locked);
        if (enginePlayMenu_) enginePlayMenu_->setEnabled(!locked);
        if (engineDock_) engineDock_->setEnabled(!locked);
        if (locked) {
            statusBar()->showMessage(QObject::tr("Fair-Play active: engine analysis is disabled during a live online game."), 8000);
        } else {
            statusBar()->showMessage(QObject::tr("Live online game ended: local engine analysis is available again."), 4000);
        }
    }
    [[nodiscard]] bool isFairPlayEngineLocked() const { return fairPlayEngineLocked_; }
private:
    bool fairPlayEngineLocked_ = false;
    QPointer<zelyrachess::ui::OnlinePlayDialog> onlinePlayDialog_;
    QPointer<zelyrachess::ui::DatabaseManagerDialog> databaseManagerDialog_;
    QPointer<zelyrachess::ui::PlayerEncyclopediaDialog> playerEncyclopediaDialog_;
    QPointer<zelyrachess::ui::DuplicateCleanupDialog> duplicateCleanupDialog_;
    QMenu* onlineMenu_ = nullptr;
    QAction* onlinePlayZelyraAction_ = nullptr;
    QAction* onlinePlayAction_ = nullptr;
    QAction* onlinePlayLichessAction_ = nullptr;
    QAction* exportPdfReportAction_ = nullptr;
    QAction* exportHtmlReportAction_ = nullptr;
    QAction* exportJsonReportAction_ = nullptr;
    QAction* followLivePgnAction_ = nullptr;
    QAction* stopLivePgnAction_ = nullptr;
    QAction* multiBoardBroadcastAction_ = nullptr;
    QAction* electronicBoardAction_ = nullptr;
    QPointer<zelyrachess::ui::MultiBoardBroadcastDialog> multiBoardBroadcastDialog_;
    QPointer<zelyrachess::ui::ElectronicBoardDialog> electronicBoardDialog_;
    QFileSystemWatcher* livePgnWatcher_ = nullptr;
    QTimer* livePgnPollTimer_ = nullptr;
    QString livePgnPath_;
    QPointer<Board> livePgnTargetBoard_;
    QByteArray lastLivePgnBytes_;
    QAction* exportPgnToolbarAction_ = nullptr;
    void refreshToolbarToolTips() {
        if (!toolbar_) return;
        for (auto* action : toolbar_->actions()) {
            if (action->isSeparator() || action->text().isEmpty()) continue;
            QString label = action->text();
            label.remove(QLatin1Char('&'));
            if (label.endsWith(QStringLiteral("…"))) label.chop(1);
            if (action->menu() && action->menu() == gameExportMenu_)
                label = QObject::tr("Export & share");
            const QString shortcut = action->shortcut().toString(QKeySequence::NativeText);
            action->setToolTip(shortcut.isEmpty() ? label : QStringLiteral("%1 (%2)").arg(label, shortcut));
        }
    }
    QAction* sharePgnOnlineAction_ = nullptr;
    QPointer<zelyrachess::ui::XiangqiDialog> xiangqiDialog_;
    QPointer<zelyrachess::ui::ChessVariantsDialog> chessVariantsDialog_;
    QAction* repertoireDrillAction_ = nullptr;
    zelyrachess::ui::GameAccuracySummary lastGameAccuracy_;
    std::size_t criticalNodeCursor_ = 0;
    enum class EngineArrowMode { Off = 0, Both = 1, OpponentOnly = 2 };

    [[nodiscard]] bool shouldShowEngineArrowFor(const zelyrachess::chess::Position& pos) const {
        if (engineArrowMode_ == EngineArrowMode::Off) return false;
        if (engineArrowMode_ == EngineArrowMode::Both) return true;
        // OpponentOnly: show only when the opponent is to move (engine side in vs-engine mode, or top side of board in local mode).
        if (mode_ == Mode::Engine) {
            return pos.sideToMove() != humanSide_;
        }
        const char ownSide = (board_ && board_->isFlipped()) ? 'b' : 'w';
        return pos.sideToMove() != ownSide;
    }

    void setEngineArrowMode(EngineArrowMode mode) {
        engineArrowMode_ = mode;
        if (settings_) {
            settings_->setValue(QStringLiteral("ui/engineArrowMode_v1"), static_cast<int>(mode));
            settings_->setValue(QStringLiteral("ui/showEngineArrow_v1"), mode != EngineArrowMode::Off);
        }
        if (engineArrowOffAction_) engineArrowOffAction_->setChecked(mode == EngineArrowMode::Off);
        if (engineArrowBothAction_) engineArrowBothAction_->setChecked(mode == EngineArrowMode::Both);
        if (engineArrowOpponentAction_) engineArrowOpponentAction_->setChecked(mode == EngineArrowMode::OpponentOnly);
        if (board_ && !shouldShowEngineArrowFor(board_->currentPosition())) {
            board_->clearEngineArrows();
        }
    }

    EngineArrowMode engineArrowMode_ = EngineArrowMode::Both;
    QMenu* boardThemeMenu_ = nullptr;
    QAction* boardThemeSlateAction_ = nullptr;
    QAction* boardThemeWoodAction_ = nullptr;
    QAction* boardThemeGreenAction_ = nullptr;
    QAction* boardThemeBlueAction_ = nullptr;
    QMenu* engineArrowMenu_ = nullptr;
    QAction* engineArrowOffAction_ = nullptr;
    QAction* engineArrowBothAction_ = nullptr;
    QAction* engineArrowOpponentAction_ = nullptr;
    QAction* showEngineArrowAction_ = nullptr;
    void updateMoveNoteEditor() {
        if (!moveNoteEdit_ || !moveNoteLabel_ || !board_) return;
        updatingMoveNote_ = true;
        const std::size_t nodeId = board_->game().currentNodeId();
        const auto san = board_->game().sanAt(nodeId);
        moveNoteLabel_->setText(san
            ? QObject::tr("Move note (%1):").arg(QString::fromStdString(*san))
            : QObject::tr("Move note (Start):"));
        const auto it = nodeMoveNotes_.find(nodeId);
        const QString text = (it != nodeMoveNotes_.end()) ? it->second : QString();
        if (moveNoteEdit_->toPlainText() != text) {
            moveNoteEdit_->setPlainText(text);
        }
        updatingMoveNote_ = false;
    }

    void updateMoveNoteIndicator(std::size_t nodeId) {
        if (!moves_) return;
        const auto noteIt = nodeMoveNotes_.find(nodeId);
        const bool hasNote = noteIt != nodeMoveNotes_.end() && !noteIt->second.trimmed().isEmpty();
        QTreeWidgetItemIterator it(moves_);
        while (*it) {
            QTreeWidgetItem* item = *it;
            for (int col = 1; col < moves_->columnCount(); ++col) {
                if (item->data(col, Qt::UserRole).isValid() &&
                    item->data(col, Qt::UserRole).toULongLong() == static_cast<qulonglong>(nodeId)) {
                    QString txt = item->text(col);
                    const bool currentlyMarked = txt.endsWith(QStringLiteral(" ✎"));
                    if (hasNote && !currentlyMarked) {
                        item->setText(col, txt + QStringLiteral(" ✎"));
                    } else if (!hasNote && currentlyMarked) {
                        item->setText(col, txt.left(txt.size() - 2));
                    }
                    item->setToolTip(col, hasNote ? noteIt->second : QString());
                }
            }
            ++it;
        }
    }

    QLabel* moveNoteLabel_ = nullptr;
    QPlainTextEdit* moveNoteEdit_ = nullptr;
    bool updatingMoveNote_ = false;
    std::unordered_map<std::size_t, QString> nodeMoveNotes_;
    std::unordered_map<std::size_t, zelyrachess::analysis::MoveQuality> nodeMoveQualities_;
    QVBoxLayout* positionLayout_ = nullptr;
    QToolButton* customizeRightPanelButton_ = nullptr;
    QFrame* engineSummaryCard_ = nullptr;
    QWidget* engineControlsCard_ = nullptr;
    QFrame* positionQuickActionsCard_ = nullptr;
    QStringList rightPanelOrder_;
    QStringList rightPanelHidden_;
    bool pendingRestartPositionAnalysis_ = false;
    QLabel* openingTelemetryLabel_ = nullptr;
    QTableWidget* openingContinuationsTable_ = nullptr;
    QLabel* endgameTypeLabel_ = nullptr;
    QLabel* endgamePawnLabel_ = nullptr;
    QLabel* endgameKingLabel_ = nullptr;
    QProgressBar* endgameHalfmoveBar_ = nullptr;
    QLabel* trainingProfileLabel_ = nullptr;
    QProgressBar* trainingGoalBar_ = nullptr;
    QLabel* trainingTacticalLabel_ = nullptr;
    QLabel* trainingHintLabel_ = nullptr;

    QAction* trainingStudioAction_ = nullptr;
    QAction* learningCenterAction_ = nullptr;
    QAction* academyModeAction_ = nullptr;
    QAction* examStudioAction_ = nullptr;
    QAction* exportDefaultLayoutAction_ = nullptr;
    QAction* importDefaultLayoutAction_ = nullptr;
    QPointer<zelyrachess::ui::AcademyDialog> academyDialog_;
    QPointer<zelyrachess::ui::ExamStudioDialog> examStudioDialog_;
    struct EnginePvLineEntry {
        QString scoreText;
        int sign = 0; // +1 white advantage, -1 black advantage, 0 equal
        QString movesText;
    };
    QComboBox* rightPanelMultiPvCombo_ = nullptr;
    int appliedEngineMultiPv_ = -1;
    std::map<int, EnginePvLineEntry> enginePvLines_;
    std::map<int, zelyrachess::chess::Move> enginePvBestMoves_;
    QAction* ownGamesAction_ = nullptr;
    QAction* prepareOpponentAction_ = nullptr;
    QAction* stopEngineMatchAction_ = nullptr;
    QLabel* engineMatchPaceLabel_ = nullptr;
    QComboBox* engineMatchPace_ = nullptr;
    int engineMatchDelayMs_ = 1000;
    QLabel* modeLabel_ = nullptr;
    QLabel* openingLabel_ = nullptr;
    Mode mode_ = Mode::Local;
    char humanSide_ = 'w';
    bool quickEngineMoves_ = false;
    QLabel* engineStatus_;
    QLabel* engineScore_;
    QLabel* engineMetrics_ = nullptr;
    QLabel* analysisEnginesHint_ = nullptr;
    QLabel* gameAnalysisNoEngineHint_ = nullptr;
    QLabel* enginePv_;
    QLabel* tablebaseStatus_ = nullptr;
    QFutureWatcher<std::pair<quint64, zelyrachess::tablebase::Probe>>* tablebaseWatcher_ = nullptr;
    QStringList tablebasePaths_;
    QString tablebaseFen_;
    quint64 tablebaseGeneration_ = 0;
    bool tablebaseProbeRunning_ = false;
    bool tablebaseProbePending_ = false;
    zelyrachess::ui::EvaluationGraph* evaluationGraph_ = nullptr;
    zelyrachess::ui::EvaluationGraph* liveEvaluationGraph_ = nullptr;
    QCheckBox* autoLiveAnalysis_ = nullptr;
    QTimer* liveAnalysisTimer_ = nullptr;
    QPlainTextEdit* engineOutput_;
    QVBoxLayout* engineLogTabLayout_ = nullptr;
    QToolButton* clearEngineLogBtn_ = nullptr;
    QToolButton* detachEngineLogBtn_ = nullptr;
    QLabel* engineLogDetachedHint_ = nullptr;
    bool engineLogDetached_ = false;
    QTreeWidget* analysisTree_ = nullptr;
    QToolButton* addAnalysisEngine_ = nullptr;
    QToolButton* removeAnalysisEngine_ = nullptr;
    QToolButton* analyzeWithEngines_ = nullptr;
    QToolButton* analyzeFullGame_ = nullptr;
    QToolButton* stopAnalyses_ = nullptr;
    QToolButton* resumeFullGame_ = nullptr;
    QSpinBox* analysisMultiPv_ = nullptr;
    std::optional<zelyrachess::chess::Position> engineAnalyzedPosition_;
    std::optional<zelyrachess::chess::Position> activeAnalysisPosition_;
    QString activeAnalysisPositionFen_;
    quint64 activeAnalysisRequest_ = 0;
    std::size_t activeAnalysisNodeId_ = 0;
    std::vector<FullGamePosition> fullGamePositions_;
    std::map<std::pair<quint64, std::size_t>, FullGameSample> fullGameSamples_;
    std::vector<quint64> fullGameEngineIds_;
    std::set<quint64> fullGamePendingEngines_;
    std::size_t fullGameAnalysisIndex_ = 0;
    quint64 activeFullGameRequest_ = 0;
    bool fullGameAnalysisRunning_ = false;
    std::size_t activeEngineNodeId_ = 0;
    Board* graphBoard_ = nullptr;
    quint64 graphSessionGeneration_ = 0;
    std::unordered_map<quint64, std::map<std::size_t, zelyrachess::ui::EvaluationGraphSample>> evaluationSamples_;
    QGroupBox* engineControlGroup_ = nullptr;
    QGroupBox* engineSelectionGroup_ = nullptr;
    QGroupBox* gameAnalysisGroup_ = nullptr;
    QTabWidget* analysisWorkspace_ = nullptr;
    QLabel* openingContext_ = nullptr;
    QLabel* trainingContext_ = nullptr;
    zelyrachess::ui::WorkspaceController* workspaceController_ = nullptr;
    QGridLayout* engineActionsLayout_ = nullptr;
    QGridLayout* analysisEngineActionsLayout_ = nullptr;
    QGridLayout* analysisActionsLayout_ = nullptr;
    bool engineActionsLayoutInitialized_ = false;
    bool engineActionsCompact_ = false;
    QToolButton* chooseEngine_;
    QToolButton* analyzeEngine_;
    QToolButton* stopEngine_;
    QSpinBox* depth_;
    QCheckBox* continuousAnalysis_;
    quint64 activeAnalysisGeneration_ = 0;
    bool recoveryBlocked_ = false;
    bool recoveryLockFailed_ = false;
    bool recoveryErrorReported_ = false;
    bool recoveryChecked_ = false;
    bool recoveryLoading_ = false;
    bool closeWhenLoaded_ = false;
    bool closing_ = false;
    bool closeApproved_ = false;
    QMenu* gameMenu_;
    QMenu* viewMenu_;
    QAction* dualViewAction_ = nullptr;
    QAction* moveHistoryVisibilityAction_ = nullptr;
    QAction* engineVisibilityAction_ = nullptr;
    QAction* engineLogVisibilityAction_ = nullptr;
    QAction* toolbarVisibilityAction_ = nullptr;
    QAction* statusBarVisibilityAction_ = nullptr;
    QMenu* helpMenu_;
    QAction* updateAction_ = nullptr;
    QAction* onlineAction_ = nullptr;
    QAction* feedbackAction_ = nullptr;
    QAction* supportAction_ = nullptr;
    QAction* aboutAction_;
    QNetworkAccessManager* updateNetwork_ = nullptr;
    QAction* shareGame_ = nullptr;
    QAction* sharedGamesAction_ = nullptr;
    QPointer<QNetworkReply> pgnShareReply_;
    QProcess* updateProcess_ = nullptr;
    QDialog* updateProgressDialog_ = nullptr;
    QPlainTextEdit* updateLog_ = nullptr;
    QAction* lichessTokenAction_ = nullptr;
    QAction* exitAction_ = nullptr;
    QAction* installDataPackageAction_ = nullptr;
    QAction* browsePackageCatalogAction_ = nullptr;
    QAction* managePackagesAction_ = nullptr;
    QAction* viewTrustedPackageKeysAction_ = nullptr;
    QAction* trustPackageKeyAction_ = nullptr;
    QAction* revokePackageKeyAction_ = nullptr;
    QFutureWatcher<zelyrachess::packages::PackageStoreReport>* packageInstallWatcher_ = nullptr;
    QFutureWatcher<zelyrachess::packages::CatalogFetchResult>* packageCatalogWatcher_ = nullptr;
    QFutureWatcher<zelyrachess::packages::PackageDownloadResult>* packageDownloadWatcher_ = nullptr;
    QFutureWatcher<zelyrachess::tablebase::package::Result>* optionalTablebaseWatcher_ = nullptr;
    QFutureWatcher<QString>* optionalTablebaseRemovalWatcher_ = nullptr;
    std::shared_ptr<std::atomic_bool> packageInstallCancellation_;
    std::shared_ptr<std::atomic_bool> packageNetworkCancellation_;
    bool closeAfterPackageInstall_ = false;
    bool closeAfterPackageNetwork_ = false;
    QToolBar* toolbar_;
    QAction* newGame_;
    QAction* positionTestsAction_;
    QAction* newChess960Game_;
    QAction* newTab_ = nullptr;
    QAction* closeTab_ = nullptr;
    QAction* editPosition_ = nullptr;
    QAction* copyFen_ = nullptr;
    QAction* pasteFen_ = nullptr;
    QAction* undo_;
    QAction* redo_;
    QAction* claimDraw_;
    QAction* offerDraw_;
    QAction* resign_;
    QAction* timeControlAction_;
    void compareOpenGames() {
        if (!board_ || !tabs_ || tabs_->count() < 2) {
            statusBar()->showMessage(tr("Open at least two game tabs to compare games and variations."), 5000);
            return;
        }
        const int currentIdx = tabs_->currentIndex();
        QStringList labels;
        std::vector<int> indices;
        for (int i = 0; i < tabs_->count(); ++i) {
            if (i == currentIdx) continue;
            labels.push_back(tabs_->tabText(i));
            indices.push_back(i);
        }
        bool ok = false;
        const auto chosen = QInputDialog::getItem(this, tr("Compare games & variations"),
            tr("Select game tab to compare with %1:").arg(tabs_->tabText(currentIdx)), labels, 0, false, &ok);
        if (!ok) return;
        const int picked = labels.indexOf(chosen);
        if (picked < 0 || static_cast<std::size_t>(picked) >= indices.size()) return;
        auto* otherBoard = dynamic_cast<Board*>(tabs_->widget(indices[static_cast<std::size_t>(picked)]));
        if (!otherBoard) return;

        const auto report = zelyrachess::analysis::compareGameHistories(board_->game(), otherBoard->game());
        auto onMerge = [this, report, otherName = chosen]() -> bool {
            if (!report.sameStartPosition || !report.firstDivergencePly || report.mergeableVariationUci.isEmpty()) return false;
            const auto before = board_->game();
            auto merged = before;
            const std::size_t branchPly = report.commonPrefixPlies;
            if (!merged.selectNode(branchPly)) return false;
            for (const auto& uciToken : report.mergeableVariationUci) {
                const auto mv = zelyrachess::notation::parseUci(merged.position(), uciToken.toStdString());
                if (!mv || !merged.play(*mv)) return false;
            }
            changeHistory_.record(tr("Merged variation from %1").arg(otherName), before, merged);
            board_->loadGame(merged);
            board_->refresh();
            statusBar()->showMessage(tr("Merged variation from %1 (reversible via Undo last merge).").arg(otherName), 6000);
            return true;
        };
        auto onUndo = [this]() -> bool {
            const auto restored = changeHistory_.undo();
            if (!restored) return false;
            board_->loadGame(*restored);
            board_->refresh();
            statusBar()->showMessage(tr("Reverted last variation merge."), 5000);
            return true;
        };
        zelyrachess::ui::GameCompareDialog dialog(tabs_->tabText(currentIdx), chosen, report,
            std::move(onMerge), std::move(onUndo), changeHistory_.canUndo(), this);
        dialog.exec();
    }
    void showBookmarksAndNotes() {
        if (!board_) return;
        (void)bookmarkStore_.load();
        zelyrachess::ui::BookmarksNotesDialog dialog(
            bookmarkStore_,
            QString::fromStdString(board_->currentPosition().toFen()),
            board_->game().currentIndex(),
            this);
        dialog.exec();
    }

    QAction* pauseGameAction_;
    QAction* compareGamesAction_ = nullptr;
    QAction* bookmarksNotesAction_ = nullptr;
    QAction* retryRecovery_;
    QAction* flip_;
    zelyrachess::ui::BoardAppearance gameBoardAppearance_, dualBoardAppearance_;
    QAction* darkBoard_;
    QAction* chooseEngineAction_;
    QAction* analyzeEngineAction_;
    QAction* stopEngineAction_;
    QAction* analyzeWithEnginesAction_ = nullptr;
    QAction* analyzeFullGameAction_ = nullptr;
    QAction* configureAnalysisJobAction_ = nullptr;
    QAction* switchAnalysisEngineAction_ = nullptr;
    QAction* pauseAnalysisAction_ = nullptr;
    QAction* resumeFullGameAnalysisAction_ = nullptr;
    QAction* engineOptionsAction_;
    QAction* cancelAnalysisQueueAction_ = nullptr;
    QAction* analyzeDatabaseAction_ = nullptr;
    QAction* pauseDatabaseAnalysisAction_ = nullptr;
    QAction* resumeDatabaseAnalysisAction_ = nullptr;
    QAction* cancelDatabaseAnalysisAction_ = nullptr;
    QAction* engineLimitsAction_;
    QAction* strengthAction_;
    QAction* ponderAction_;
    QString pendingEngineProgram_;
    QStringList engineArguments_;
    QStringList pendingEngineArguments_;
    QString pendingEngineArgumentsText_;
    bool engineShutdownRequested_ = false;
    bool engineShutdownComplete_ = false;
    bool analysisShutdownRequested_ = false;
    bool closeAfterDatabaseAnalysis_ = false;
    bool engineConfigurationInitialized_ = false;
    bool pendingEngineMatchStart_ = false;
    std::optional<zelyrachess::game::Game> pendingEngineMatchGame_;
    std::optional<zelyrachess::game::PremoveIntent> pendingPremove_;
    bool restoredGeometry_ = false;
    zelyrachess::game::TimeControl selectedTimeControl_;
    int selectedTimeControlPreset_ = 0;
    zelyrachess::game::GameClock clock_{selectedTimeControl_};
    QTimer clockTimer_;
    QTimer engineMatchTurnTimer_;
    QWidget* boardClockArea_ = nullptr;
    QGridLayout* boardClockGrid_ = nullptr;
    QWidget* boardColumn_ = nullptr;
    QFrame* boardClockPanel_ = nullptr;
    QBoxLayout* boardClockLayout_ = nullptr;
    QLabel* clockDragGrip_ = nullptr;
    QWidget* statusClockContainer_ = nullptr;
    QHBoxLayout* statusClockLayout_ = nullptr;
    QMenu* clockPlacementMenu_ = nullptr;
    QAction* clockPlacementStatusAction_ = nullptr;
    QAction* clockPlacementRightAction_ = nullptr;
    QAction* clockPlacementLeftAction_ = nullptr;
    QAction* clockPlacementTopAction_ = nullptr;
    QAction* clockPlacementBottomAction_ = nullptr;
    ClockPlacement clockPlacement_ = ClockPlacement::StatusBar;
    bool clockDragCandidate_ = false;
    bool clockDragging_ = false;
    QPoint clockDragStartGlobal_;
    QLabel* whiteClockLabel_ = nullptr;
    QLabel* blackClockLabel_ = nullptr;
    QMenu* gameMatchMenu_ = nullptr;
    QMenu* gamePositionMenu_ = nullptr;
    QMenu* gameExportMenu_ = nullptr;
    QMenu* gameHardwareMenu_ = nullptr;
    QMenu* viewDualMenu_ = nullptr;
    QMenu* viewBoardDisplayMenu_ = nullptr;
    QMenu* viewPanelsMenu_ = nullptr;
    QMenu* viewLayoutsMenu_ = nullptr;
    QMenu* moveListDisplayMenu_ = nullptr;
    QAction* moveListTopToBottomAction_ = nullptr;
    QAction* moveListBottomToTopAction_ = nullptr;
    QAction* moveListFigurinesAction_ = nullptr;
    QAction* moveListClassicAction_ = nullptr;
    QToolButton* moveListOrderBtn_ = nullptr;
    QToolButton* moveListStyleBtn_ = nullptr;
    bool moveListTopToBottom_ = false;
    bool moveListShowFigurines_ = true;
    std::unordered_map<std::size_t, zelyrachess::game::ClockSnapshot> clockHistory_;
    std::unordered_map<Board*, TabClockState> tabClocks_;
    std::size_t clockNodeId_ = 0;
    std::chrono::milliseconds movePlayedAt_{0};
    bool gamePaused_ = false;
    QString clockResult_;
    std::optional<zelyrachess::game::Outcome> clockPgnOutcome_;
    std::optional<std::size_t> clockPgnOutcomeNodeId_;
    ClockSource clockSource_;
};
