Warning: truncated output (original token count: 83954)
Total output lines: 5684

#pragma once
#include "ui/board/board.h"
#include "ui/board/evaluation_graph.h"
#include "ui/board/position_editor_dialog.h"
#include "ui/board/session_store.h"
#include "ui/board/update_prompt.h"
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
#include "analysis/move_quality.h"
#include "analysis/opponent_preparation.h"
#include "core/notation/uci.h"
#include "core/notation/game_pgn.h"
#include "services/pgn_share_protocol.h"
#include "database/shared_games_store.h"
#include "core/game/time_control.h"
#include "packages/package_store.h"
#include "packages/package_trust_store.h"
#include "packages/package_download.h"
#include "opening/opening_catalog.h"
#include "opening/repertoire.h"
#include "tablebase/syzygy.h"

#include "ui/opening/opening_dialog.h"
#include "ui/tablebase/endgame_dialog.h"
#include "ui/tournament/lab_dialog.h"
#include "ui/training/training_dialog.h"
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
        const int iconSide = std::min(22, std::max(14, textRect.height() - 4));
        constexpr int gap = 5;
        const QFontMetrics metrics(option.font);
        const int textWidth = metrics.horizontalAdvance(option.text);
        if (textWidth + gap + iconSide > textRect.width()) {
            QStyledItemDelegate::paint(painter, source, index);
            return;
        }

        QStyleOptionViewItem background(option);
        background.text.clear();
        if (option.widget)
            option.widget->style()->drawControl(QStyle::CE_ItemViewItem, &background, painter, option.widget);
        painter->save();
        painter->setFont(option.font);
        const bool selected = option.state.testFlag(QStyle::State_Selected);
        painter->setPen(option.palette.color(QPalette::Active, selected ? QPalette::HighlightedText : QPalette::Text));
        painter->drawText(QRect(textRect.left(), textRect.top(), textWidth + 2, textRect.height()),
                          Qt::AlignLeft | Qt::AlignVCenter, option.text);
        const QRect iconRect(textRect.left() + textWidth + gap,
                             textRect.center().y() - iconSide / 2, iconSide, iconSide);
        icon->second.paint(painter, iconRect, Qt::AlignCenter, QIcon::Normal, QIcon::Off);
        painter->restore();
    }

private:
    std::map<char, QIcon> icons_;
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
          sessionStore_(std::move(recoveryPath)),
          recoveryLease_(std::make_shared<zelyrachess::ui::RecoveryLease>(sessionStore_.filePath())), clockSource_(std::move(clockSource)) {
        databaseBatchAnalyzer_ = std::make_unique<zelyrachess::engine::DatabaseBatchAnalyzer>(analysisManager_, this);
        if (settings_) {
            databaseCatalog_ = settings_->value(QStringLiteral("database/catalog")).toStringList();
            selectedDatabasePath_ = settings_->value(QStringLiteral("database/selectedPath")).toString();
            engineMatchDelayMs_ = settings_->value(QStringLiteral("game/engine_match_move_delay_ms_v1"), 1000).toInt();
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
        auto* whiteViewLayout = new QVBoxLayout(whiteViewContainer_);
        whiteViewLayout->setContentsMargins(0, 0, 0, 0);
        whiteViewLayout->setSpacing(6);
        whiteViewLabel_ = new QLabel(QObject::tr("White view"), whiteViewContainer_);
        whiteViewLabel_->setObjectName(QStringLiteral("dualViewWhiteLabel"));
        whiteViewLabel_->setAlignment(Qt::AlignCenter);
        whiteViewStatus_ = new QLabel(whiteViewContainer_);
        whiteViewStatus_->setObjectName(QStringLiteral("dualViewWhiteTurnStatus"));
        whiteViewStatus_->setAlignment(Qt::AlignCenter);
        whiteViewLabel_->hide();
        whiteViewStatus_->hide();
        whiteViewLayout->addWidget(whiteViewLabel_);
        tabs_ = new QTabWidget(whiteViewContainer_);
        tabs_->setObjectName("gameTabs");
        tabs_->setTabsClosable(true);
        tabs_->setMovable(true);
        board_->setProperty("zelyraRecoveryId", 1);
        tabs_->addTab(board_, QWidget::tr("Game %1").arg(1));
        whiteViewLayout->addWidget(tabs_, 1);
        whiteViewLayout->addWidget(whiteViewStatus_);
        dualViewContainer_ = new QWidget(centralSplitter_);
        dualViewContainer_->setObjectName(QStringLiteral("dualViewBlackBoardPanel"));
        dualViewContainer_->setMinimumSize(0, 0);
        auto* dualViewLayout = new QVBoxLayout(dualViewContainer_);
        dualViewLayout->setContentsMargins(0, 0, 0, 0);
        dualViewLayout->setSpacing(6);
        dualViewLabel_ = new QLabel(QObject::tr("Black view"), dualViewContainer_);
        dualViewLabel_->setObjectName(QStringLiteral("dualViewBlackLabel"));
        dualViewLabel_->setAlignment(Qt::AlignCenter);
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
        dualViewLayout->addWidget(dualViewLabel_);
        dualViewLayout->addWidget(dualViewBoard_, 1);
        dualViewLayout->addWidget(dualViewStatus_);
        centralSplitter_->addWidget(whiteViewContainer_);
        centralSplitter_->addWidget(dualViewContainer_);
        dualViewContainer_->hide();
        setCentralWidget(centralSplitter_);
        QObject::connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
            if (index < 0) return;
            if (board_) {
                clearPendingPremove();
                pauseClockForTabSwitch(board_);
            }
            board_ = static_cast<Board*>(tabs_->widget(index));
            if (!board_) return;
            if (dualViewActive_) board_->setFlipped(false);
            analysisManager_.stop();
            activeAnalysisRequest_ = 0;
            activeAnalysisPosition_.reset();
            activeAnalysisPositionFen_.clear();
            resetEvaluationGraphForBoard(board_);
            installBoardHandler(board_);
            activateClockForTab(board_);
            updateMoves(); updateActions(); updateModeLabel(); updateOpeningLabel(); probeCurrentPosition();
            syncDualViewFromActiveBoard();
        });
        QObject::connect(tabs_, &QTabWidget::tabCloseRequested, this, [this](int index) {
            if (index < 0 || tabs_->count() < 2) return;
            auto* candidate = static_cast<Board*>(tabs_->widget(index));
            if (!candidate) return;
            if (candidate->property("zelyraRecoveryLoading").toBool()) return;
            if (!candidate->confirmDiscard()) return;
            clearRecoveryFor(candidate);
            tabClocks_.erase(candidate);
            auto* removed = tabs_->widget(index);
            tabs_->removeTab(index);
            removed->deleteLater();
        });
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
        moves_->setStyleSheet(QStringLiteral("QTreeWidget::item:selected { background-color: #247a63; color: #ffffff; border-radius: 4px; }"));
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
            QTimer::singleShot(0, this, [this, nodeId] {
                if (!rebuildingMoves_ && board_) (void)board_->selectGameNode(static_cast<std::size_t>(nodeId));
            });
        });
        moves_->setReorderHandler([this] { applyVariationOrder(); });
        moves_->setNavigationHandler([this](int direction) {
            if (!board_ || mode_ == Mode::EngineMatch || (mode_ == Mode::Engine && engine_.isSearching())) return;
            const auto node = board_->game().currentNodeId();
            if (direction < 0) {
                if (const auto parent = board_->game().parentOf(node)) (void)board_->selectGameNode(*parent);
            } else {
                const auto children = board_->game().childrenOf(node);
                if (!children.empty()) (void)board_->selectGameNode(children.front());
            }
        });
        dock_->setWidget(moves_);
        addDockWidget(Qt::RightDockWidgetArea, dock_);

        engineDock_ = new QDockWidget(QObject::tr("Engine analysis"), this);
        engineDock_->setObjectName("engineAnalysisDock");
        auto* enginePanel = new QWidget(engineDock_);
        enginePanel->setObjectName("enginePanel");
        auto* engineLayout = new QVBoxLayout(enginePanel);
        engineLayout->setContentsMargins(12, 12, 12, 12);
        engineLayout->setSpacing(10);
        engineStatus_ = new QLabel(QObject::tr("No engine selected"), enginePanel);
        engineStatus_->setObjectName("engineStatus");
        engineStatus_->setWordWrap(true);
        engineScore_ = new QLabel(QObject::tr("No analysis yet"), enginePanel);
        engineScore_->setObjectName("engineScore");
        engineScore_->setWordWrap(true);
        engineScore_->setAccessibleName(QObject::tr("Engine evaluation"));
        enginePv_ = new QLabel(enginePanel);
        enginePv_->setObjectName("enginePrincipalVariation");
        enginePv_->setWordWrap(true);
        enginePv_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        tablebaseStatus_ = new QLabel(QObject::tr("Syzygy tablebases are not configured"), enginePanel);
        tablebaseStatus_->setObjectName("tablebaseStatus");
        tablebaseStatus_->setWordWrap(true);
        evaluationGraph_ = new zelyrachess::ui::EvaluationGraph(enginePanel);
        evaluationGraph_->setNodeSelectionHandler([this](std::size_t nodeId) {
            if (board_) (void)board_->selectGameNode(nodeId);
        });
        analysisTree_ = new QTreeWidget(enginePanel);
        analysisTree_->setObjectName("multiEngineAnalysis");
        analysisTree_->setHeaderLabels({QObject::tr("Analysis engine and lines"), QObject::tr("Evaluation")});
        analysisTree_->setRootIsDecorated(true);
        analysisTree_->setAlternatingRowColors(true);
        analysisTree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        analysisTree_->setTextElideMode(Qt::ElideRight);
        analysisTree_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        analysisTree_->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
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
        auto* engineControls = engineControlGroup_ = new QGroupBox(QWidget::tr("Position analysis"), enginePanel);
        engineControls->setObjectName("engineActionGroup");
        engineControls->setTitle(QString{});
        auto* controlsLayout = new QGridLayout(engineControls);
        engineActionsLayout_ = controlsLayout;
        controlsLayout->setObjectName(QStringLiteral("engineActionsLayout"));
        controlsLayout->setContentsMargins(0, 7, 0, 0);
        controlsLayout->setSpacing(7);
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
        continuousAnalysis_ = new QCheckBox(QObject::tr("Continuous"),engineControls);
        continuousAnalysis_->setObjectName("continuousAnalysis");
        controlsLayout->addWidget(chooseEngine_, 0, 0);
        controlsLayout->addWidget(depth_, 0, 1, 1, 2);
        controlsLayout->addWidget(continuousAnalysis_, 1, 0);
        controlsLayout->addWidget(analyzeEngine_, 1, 1);
        controlsLayout->addWidget(stopEngine_, 1, 2);
        auto* analysisControls = gameAnalysisGroup_ = new QGroupBox(QWidget::tr("Game analysis"), enginePanel);
        analysisControls->setObjectName("gameAnalysisGroup");
        analysisControls->setTitle(QString{});
        auto* analysisControlsLayout = new QGridLayout(analysisControls);
        analysisActionsLayout_ = analysisControlsLayout;
        analysisControlsLayout->setObjectName(QStringLiteral("analysisActionsLayout"));
        analysisControlsLayout->setContentsMargins(0, 0, 0, 0);
        analysisControlsLayout->setSpacing(6);
        addAnalysisEngine_ = new QToolButton(analysisControls);
        addAnalysisEngine_->setText(QObject::tr("Add analysis engine…"));
        addAnalysisEngine_->setToolButtonStyle(Qt::ToolButtonTextOnly);
        addAnalysisEngine_->setToolTip(addAnalysisEngine_->text());
        addAnalysisEngine_->setAccessibleName(addAnalysisEngine_->text());
        addAnalysisEngine_->setObjectName("addAnalysisEngineButton");
        removeAnalysisEngine_ = new QToolButton(analysisControls);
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
        analysisMultiPv_ = new QSpinBox(analysisControls);
        analysisMultiPv_->setObjectName("multiEngineMultiPv");
        analysisMultiPv_->setRange(1,8);
        analysisMultiPv_->setPrefix(QObject::tr("Lines "));
        analysisControlsLayout->addWidget(addAnalysisEngine_, 0, 0);
        analysisControlsLayout->addWidget(removeAnalysisEngine_, 0, 1);
        analysisControlsLayout->addWidget(analysisMultiPv_, 0, 2);
        analysisControlsLayout->addWidget(analyzeWithEngines_, 1, 0);
        analysisControlsLayout->addWidget(analyzeFullGame_, 1, 1);
        analysisControlsLayout->addWidget(stopAnalyses_, 1, 2);
        analysisControlsLayout->addWidget(resumeFullGame_, 2, 0);
        for (auto* control : {chooseEngine_, analyzeEngine_, stopEngine_, addAnalysisEngine_, removeAnalysisEngine_,
                              analyzeWithEngines_, analyzeFullGame_, stopAnalyses_, resumeFullGame_}) {
            control->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            control->setMinimumHeight(38);
            control->setToolButtonStyle(Qt::ToolButtonTextOnly);
        }
        engineLayout->addWidget(engineStatus_); engineLayout->addWidget(engineScore_); engineLayout->addWidget(enginePv_);
        engineLayout->addWidget(tablebaseStatus_);
        const auto makeAnalysisHeader = [enginePanel](const QString& name, const QString& title) {
            auto* header = new QToolButton(enginePanel);
            header->setObjectName(name);
            header->setText(title);
            header->setAccessibleName(title);
            header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            header->setArrowType(Qt::DownArrow);
            header->setCheckable(true);
            header->setMinimumHeight(38);
            header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            return header;
        };
        positionAnalysisHeader_ = makeAnalysisHeader(QStringLiteral("positionAnalysisSectionHeader"), QWidget::tr("Position analysis"));
        gameAnalysisHeader_ = makeAnalysisHeader(QStringLiteral("gameAnalysisSectionHeader"), QWidget::tr("Game analysis"));
        engineLayout->addWidget(positionAnalysisHeader_);
        engineLayout->addWidget(engineControls);
        engineLayout->addWidget(gameAnalysisHeader_);
        engineLayout->addWidget(analysisControls);
        engineLayout->addWidget(evaluationGraph_);
        engineLayout->addWidget(analysisTree_);
        const auto configureAnalysisSection = [this](QToolButton* header, QGroupBox* section, bool defaultExpanded, const QString& settingKey) {
            header->setToolTip(QObject::tr("Click to show or hide this group."));
            const bool expanded = settings_ ? settings_->value(settingKey, defaultExpanded).toBool() : defaultExpanded;
            header->setChecked(expanded);
            header->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
            section->setVisible(expanded);
            const auto updateSection = [this, header, section, settingKey](bool visible) {
                header->setArrowType(visible ? Qt::DownArrow : Qt::RightArrow);
                section->setVisible(visible);
                if (settings_) settings_->setValue(settingKey, visible);
                section->updateGeometry();
                QTimer::singleShot(0, this, [this] { reflowEngineActions(); });
            };
            QObject::connect(header, &QToolButton::toggled, this, [updateSection](bool visible) {
                updateSection(visible);
            });
        };
        configureAnalysisSection(positionAnalysisHeader_, engineControls, true, QStringLiteral("ui/engine_position_analysis_expanded_v1"));
        configureAnalysisSection(gameAnalysisHeader_, analysisControls, false, QStringLiteral("ui/engine_game_analysis_expanded_v1"));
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
        fileMenu_ = menuBar()->addMenu(QObject::tr("File"));
        fileMenu_->setObjectName("fileMenu");
        databaseMenu_ = menuBar()->addMenu(QObject::tr("Database"));
        databaseMenu_->setObjectName("databaseMenu");
        updateDatabaseMenu();
        engineMenu_ = menuBar()->addMenu(QObject::tr("Engine"));
        openingBookAction_ = engineMenu_->addAction(QObject::tr("Manage opening book…"), this,
            [this] { showOpeningWorkspace(false); });
        openingBookAction_->setObjectName("actionManageOpeningBook");
        openingAdvisorAction_ = engineMenu_->addAction(QObject::tr("Opening advisor…"), this,
            [this] { showOpeningWorkspace(true); });
        openingAdvisorAction_->setObjectName("actionOpeningAdvisor");
        endgameAction_ = engineMenu_->addAction(QObject::tr("Endgame explorer…"), this,
            [this] { showEndgameExplorer(); });
        endgameAction_->setObjectName("actionEndgameExplorer");
        playEngineAction_ = engineMenu_->addAction(QObject::tr("Play against engine…"), this, [this] { startEngineGame(); });
        playEngineAction_->setObjectName("actionPlayAgainstEngine");
        playEngineAction_->setEnabled(true);
        engineMatchAction_ = engineMenu_->addAction(QObject::tr("Engine vs. engine…"), this, [this] { chooseEngineMatch(); });
        engineMatchAction_->setObjectName("actionEngineMatch");
        tournamentLabAction_ = engineMenu_->addAction(QObject::tr("Engine laboratory…"), this, [this] {
            if (auto* existing = findChild<zelyrachess::ui::LabDialog*>()) {
                existing->showNormal();
                existing->raise();
                existing->activateWindow();
                return;
            }
            auto* dialog = new zelyrachess::ui::LabDialog(availableEngineProfiles(), this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->show();
        });
        tournamentLabAction_->setObjectName("actionEngineLaboratory");
        trainingStudioAction_ = engineMenu_->addAction(QObject::tr("Training studio…"), this, [this] {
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
                existing->showNormal();
                existing->raise();
                existing->activateWindow();
                return;
            }
            auto* dialog = new TrainingDialog(availableEngineProfiles(), selectedMove, board_->isDark(), this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->show();
        });
        trainingStudioAction_->setObjectName("actionTrainingStudio");
        stopEngineMatchAction_ = engineMenu_->addAction(QObject::tr("Stop engine match"), this, [this] { stopEngineMatch(); });
        stopEngineMatchAction_->setObjectName("actionStopEngineMatch");
        stopEngineMatchAction_->setEnabled(false);
        chooseEngineAction_=engineMenu_->addAction(chooseEngine_->text(),this,[this] { chooseEngine(); });
        chooseEngineAction_->setObjectName("actionChooseEngine");
        manageEnginesAction_ = engineMenu_->addAction(QObject::tr("Manage engines…"), this, [this] { showEngineManager(); });
        manageEnginesAction_->setObjectName("actionManageEngines");
        analyzeEngineAction_=engineMenu_->addAction(analyzeEngine_->text(),this,[this] { analyzePosition(); });
        analyzeEngineAction_->setObjectName("actionAnalyzeEngine");
        stopEngineAction_=engineMenu_->addAction(stopEngine_->text(),this,[this] { engine_.stopSearch(); });
        engineOptionsAction_=engineMenu_->addAction(QObject::tr("Engine options…"),this,[this] { showEngineOptions(); });
        engineOptionsAction_->setObjectName("actionEngineOptions");
        engineOptionsAction_->setEnabled(false);
        manageTablebasesAction_ = engineMenu_->addAction(QObject::tr("Manage Syzygy tablebases…"), this,
            [this] { manageSyzygyTablebases(); });
        manageTablebasesAction_->setObjectName("actionManageSyzygyTablebases");
        cancelAnalysisQueueAction_ = engineMenu_->addAction(QObject::tr("Cancel full-game analysis"), this, [this] {
            cancelFullGameAnalysis(tr("Full-game analysis cancelled."));
        });
        cancelAnalysisQueueAction_->setObjectName("actionCancelAnalysisQueue");
        cancelAnalysisQueueAction_->setEnabled(false);
        engineMenu_->addSeparator();
        analyzeDatabaseAction_ = engineMenu_->addAction(QObject::tr("Analyze database…"), this, [this] { analyzeDatabase(); });
        analyzeDatabaseAction_->setObjectName("actionAnalyzeDatabase");
        analyzeDatabaseAction_->setEnabled(analysisManager_.engineCount() > 0);
        pauseDatabaseAnalysisAction_ = engineMenu_->addAction(QObject::tr("Pause database analysis"), this, [this] {
            if (databaseBatchAnalyzer_ && databaseBatchAnalyzer_->pause()) {
                pauseDatabaseAnalysisAction_->setEnabled(false);
                resumeDatabaseAnalysisAction_->setEnabled(true);
            }
        });
        pauseDatabaseAnalysisAction_->setObjectName("actionPauseDatabaseAnalysis");
        pauseDatabaseAnalysisAction_->setEnabled(false);
        resumeDatabaseAnalysisAction_ = engineMenu_->addAction(QObject::tr("Resume database analysis"), this, [this] { resumeDatabaseAnalysis(); });
        resumeDatabaseAnalysisAction_->setObjectName("actionResumeDatabaseAnalysis");
        resumeDatabaseAnalysisAction_->setEnabled(false);
        cancelDatabaseAnalysisAction_ = engineMenu_->addAction(QObject::tr("Cancel database analysis"), this, [this] {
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
        strengthAction_=engineMenu_->addAction(QObject::tr("Playing strength…"),this,[this] { chooseStrengthProfile(); });
        strengthAction_->setObjectName("actionStrengthProfile"); strengthAction_->setEnabled(false);
        ponderAction_=engineMenu_->addAction(QObject::tr("Pondering"));
        ponderAction_->setObjectName("actionPondering"); ponderAction_->setCheckable(true); ponderAction_->setEnabled(false);
        QObject::connect(ponderAction_,&QAction::toggled,this,[this](bool enabled) { setPonderingEnabled(enabled); });
        engineLimitsAction_=engineMenu_->addAction(QObject::tr("Resource limits…"),this,[this] { showResourceLimits(); });
        engineLimitsAction_->setObjectName("actionEngineLimits");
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
        cancelAnalysisQueueAction_->setEnabled(false);
        if (!analysisQueue_.load()) statusBar()->showMessage(QObject::tr("The saved analysis queue is invalid and was left untouched."), 6000);
        else if (analysisQueue_.state() == zelyrachess::engine::AnalysisQueue::State::Paused) {
            resumeFullGame_->setEnabled(true);
            cancelAnalysisQueueAction_->setEnabled(true);
        }
        QObject::connect(analysisTree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
            removeAnalysisEngine_->setEnabled(current != nullptr);
        });
        QObject::connect(&analysisManager_, &zelyrachess::engine::AnalysisManager::engineAdded, this, [this](quint64 id, const QString…63954 tokens truncated…}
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
        engineDock_->show();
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
    void startEngine(const QString& program, const QStringList& arguments, const QString& argumentsText) {
        engineProgram_=program;
        engineArguments_=arguments;
        engineConfigurationInitialized_=false;
        if(settings_) settings_->setValue("engine/uci_program_v1",engineProgram_);
        if(settings_) settings_->setValue("engine/uci_arguments_v1",engineArguments_);
        if(settings_) settings_->setValue("engine/uci_arguments_text_v1",argumentsText.isEmpty()?arguments.join(QLatin1Char(' ')):argumentsText);
        engineOutput_->clear();
        if(!engine_.start(engineProgram_,engineArguments_)) engineOutput_->appendPlainText(tr("Could not start engine."));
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
        const QMap<QString,int> desired{{QStringLiteral("threads"),limits.maxThreads},
                                        {QStringLiteral("hash"),limits.maxHashMb},
                                        {QStringLiteral("multipv"),limits.multiPv}};
        for(auto option=engine_.options().cbegin();option!=engine_.options().cend();++option) {
            const auto key=option.key().toLower();
            const auto desiredValue=desired.constFind(key);
            if(desiredValue==desired.cend() || option->type!=zelyrachess::engine::UciOption::Type::Spin) continue;
            bool minOk=false,maxOk=false;
            const int minimum=option->minimum.toInt(&minOk), maximum=option->maximum.toInt(&maxOk);
            if(!minOk || !maxOk || minimum>maximum) continue;
            const int applied=std::clamp(*desiredValue,minimum,maximum);
            if(engine_.setOption(option.key(),QString::number(applied))) changed=true;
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
        QDialog dialog(this); dialog.setWindowTitle(tr("Engine resource limits"));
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
            engineConfigurationInitialized_=false;
            applySavedEngineOptions();
        }
    }
    void analyzePosition() {
        if(engine_.state()!=zelyrachess::engine::UciProcess::State::Ready) return;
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
        engineScore_->setText(tr("Analyzing…")); enginePv_->clear();
        if(!sendEnginePosition(QString::fromStdString(board_->game().initialPosition().toFen()), moves,
                               board_->game().position().isChess960()) ||
           !(continuousAnalysis_->isChecked()?engine_.goInfinite():engine_.goDepth(depth_->value()))) {
            engineAnalyzedPosition_.reset();
            engineOutput_->appendPlainText(tr("Could not start analysis.")); return;
        }
        activeAnalysisGeneration_=engine_.searchGeneration();
        stopEngine_->setEnabled(true); stopEngineAction_->setEnabled(true);
        engineDock_->show();
    }
    void showEngineOptions() {
        if(engine_.state()!=zelyrachess::engine::UciProcess::State::Ready) return;
        const auto& options=engine_.options();
        if(options.isEmpty()) {
            QMessageBox::information(this,tr("Engine options"),tr("This engine did not advertise any configurable UCI options."));
            return;
        }
        QDialog dialog(this);
        dialog.setObjectName("engineOptionsDialog");
        dialog.setWindowTitle(tr("Engine options"));
        auto* layout=new QVBoxLayout(&dialog);
        auto* form=new QFormLayout;
        QMap<QString,QWidget*> editors;
        for(auto it=options.cbegin();it!=options.cend();++it) {
            const auto& option=it.value();
            if(option.type==zelyrachess::engine::UciOption::Type::Button) continue;
            QWidget* editor=nullptr;
            QString initial=option.defaultValue;
            if(settings_ && settings_->contains(engineOptionSettingKey(option.name))) initial=settings_->value(engineOptionSettingKey(option.name)).toString();
            if(option.type==zelyrachess::engine::UciOption::Type::Check) {
                auto* check=new QCheckBox(&dialog); check->setObjectName(QStringLiteral("uciOption:")+option.name); check->setChecked(initial==QStringLiteral("true")); editor=check;
            } else if(option.type==zelyrachess::engine::UciOption::Type::Combo) {
                auto* combo=new QComboBox(&dialog); combo->setObjectName(QStringLiteral("uciOption:")+option.name); combo->addItems(option.choices);
                const int selected=combo->findText(initial); if(selected>=0) combo->setCurrentIndex(selected); editor=combo;
            } else {
                auto* field=new QLineEdit(&dialog); field->setObjectName(QStringLiteral("uciOption:")+option.name); field->setText(initial==QStringLiteral("<empty>")?QString():initial);
                if(option.type==zelyrachess::engine::UciOption::Type::Spin)
                    field->setPlaceholderText(tr("Range %1–%2").arg(option.minimum,option.maximum));
                editor=field;
            }
            editors.insert(option.name,editor);
            form->addRow(option.name,editor);
        }
        layout->addLayout(form);
        for(auto it=options.cbegin();it!=options.cend();++it) {
            const auto& option=it.value();
            if(option.type!=zelyrachess::engine::UciOption::Type::Button) continue;
            auto* button=new QPushButton(option.name,&dialog);
            QObject::connect(button,&QPushButton::clicked,&dialog,[this,&dialog,name=option.name] {
                if(!engine_.setOption(name,QString()) || !engine_.isReady())
                    QMessageBox::warning(&dialog,tr("Engine options"),tr("The engine rejected option %1.").arg(name));
            });
            form->addRow(QString(),button);
        }
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);
        QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[this,&dialog,&editors,&options] {
            QMap<QString,QString> values;
            for(auto it=editors.cbegin();it!=editors.cend();++it) {
                if(auto* check=qobject_cast<QCheckBox*>(it.value())) values.insert(it.key(),check->isChecked()?QStringLiteral("true"):QStringLiteral("false"));
                else if(auto* combo=qobject_cast<QComboBox*>(it.value())) values.insert(it.key(),combo->currentText());
                else if(auto* field=qobject_cast<QLineEdit*>(it.value())) values.insert(it.key(),field->text());
            }
            for(auto it=values.cbegin();it!=values.cend();++it) {
                const auto& option=options.value(it.key());
                if(option.type!=zelyrachess::engine::UciOption::Type::Spin) continue;
                bool valueOk=false,minOk=false,maxOk=false;
                const auto value=it.value().toLongLong(&valueOk), minimum=option.minimum.toLongLong(&minOk), maximum=option.maximum.toLongLong(&maxOk);
                if(!valueOk || !minOk || !maxOk || value<minimum || value>maximum) {
                    QMessageBox::warning(&dialog,tr("Engine options"),tr("Option %1 must be between %2 and %3.").arg(it.key(),option.minimum,option.maximum));
                    return;
                }
            }
            for(auto it=values.cbegin();it!=values.cend();++it) {
                if(!engine_.setOption(it.key(),it.value())) {
                    QMessageBox::warning(&dialog,tr("Engine options"),tr("The engine rejected option %1. Check its value and try again.").arg(it.key()));
                    return;
                }
            }
            if(!values.isEmpty() && !engine_.isReady()) {
                QMessageBox::warning(&dialog,tr("Engine options"),tr("The engine did not accept the updated options."));
                return;
            }
            if(settings_) for(auto it=values.cbegin();it!=values.cend();++it)
                settings_->setValue(engineOptionSettingKey(it.key()),it.value());
            dialog.accept();
        });
        QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        layout->addWidget(buttons);
        dialog.exec();
    }

    void updateMoves() {
        rebuildingMoves_ = true;
        const QSignalBlocker blocker(moves_);
        moves_->clear();
        moves_->setColumnCount(3);
        moves_->header()->setSectionResizeMode(0, QHeaderView::Fixed);
        moves_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
        moves_->header()->setSectionResizeMode(2, QHeaderView::Stretch);
        moves_->setColumnWidth(0, 42);
        auto* root = new QTreeWidgetItem(moves_, {tr("Start"), {}, {}});
        root->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(0));
        for (int column = 0; column < moves_->columnCount(); ++column) root->setSizeHint(column, QSize(0, 40));
        auto rootFont = moves_->font();
        rootFont.setBold(true);
        root->setFont(0, rootFont);
        const auto currentNode = board_->game().currentNodeId();
        const auto displaySan = [](const std::string& san) {
            auto result = QString::fromStdString(san);
            if (QLocale().language() != QLocale::German) return result;
            const auto germanPiece = [](QChar symbol) -> char {
                switch (symbol.unicode()) {
                case 'Q': return 'D';
                case 'R': return 'T';
                case 'B': return 'L';
                case 'N': return 'S';
                default: return '\0';
                }
            };
            if (!result.isEmpty()) {
                const auto translated = germanPiece(result.front());
                if (translated != '\0') result[0] = QLatin1Char(translated);
            }
            const auto promotion = result.indexOf(QLatin1Char('='));
            if (promotion >= 0 && promotion + 1 < result.size()) {
                const auto translated = germanPiece(result.at(promotion + 1));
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
            item->setText(column, label);
            item->setData(column, Qt::UserRole, QVariant::fromValue<qulonglong>(nodeId));
            if (const auto parentNode = board_->game().parentOf(nodeId)) {
                const auto before = board_->game().positionAt(*parentNode);
                const auto move = board_->game().moveAt(nodeId);
                if (before && move)
                    item->setData(column, MoveFigurineDelegate::FigurineRole,
                                  static_cast<int>(before->at(move->from % 8, move->from / 8)));
            }
            if (variation) {
                auto variationFont = moves_->font();
                variationFont.setItalic(true);
                item->setFont(column, variationFont);
                item->setToolTip(column, tr("Alternative move line"));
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
                    moves_->insertTopLevelItem(0, row);
                    mainLineAnchor = row;
                } else if (mainLine && mainLineAnchor) {
                    mainLineAnchor->addChild(row);
                } else if (parentItem) {
                    parentItem->addChild(row);
                } else {
                    moves_->addTopLevelItem(row);
                }
                for (int column = 0; column < moves_->columnCount(); ++column) row->setSizeHint(column, QSize(0, 38));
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
                                alternativeRow->setSizeHint(column, QSize(0, 38));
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
        const int startMarkerHeight = currentNode == 0
            ? 40 : std::max(240, moves_->viewport()->height());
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
        if (currentNode == 0) {
            moves_->setCurrentItem(root);
            moves_->scrollToItem(root, QAbstractItemView::PositionAtTop);
        }
        else if (auto* selected = findTopLevelNode(currentNode)) {
            int column = 1;
            if (!selected->data(column, Qt::UserRole).isValid() || selected->data(column, Qt::UserRole).toULongLong() != currentNode)
                column = 2;
            moves_->setCurrentItem(selected, column);
            moves_->scrollToItem(selected, QAbstractItemView::PositionAtTop);
        }
        root->setExpanded(true);
        moves_->expandAll();
        if (moves_->currentItem()) moves_->scrollToItem(moves_->currentItem(), QAbstractItemView::PositionAtTop);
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
    QWidget* whiteViewContainer_ = nullptr;
    QWidget* dualViewContainer_ = nullptr;
    Board* dualViewBoard_ = nullptr;
    QLabel* whiteViewLabel_ = nullptr;
    QLabel* whiteViewStatus_ = nullptr;
    QLabel* dualViewLabel_ = nullptr;
    QLabel* dualViewStatus_ = nullptr;
    bool dualViewActive_ = false;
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
    QAction* manageTablebasesAction_ = nullptr;
    QAction* openingBookAction_ = nullptr;
    QAction* openingAdvisorAction_ = nullptr;
    QAction* endgameAction_ = nullptr;
    QPointer<zelyrachess::ui::OpeningDialog> openingWorkspace_;
    QPointer<zelyrachess::ui::EndgameDialog> endgameExplorer_;
    QMenu* databaseMenu_ = nullptr;
    QStringList databaseCatalog_;
    QString selectedDatabasePath_;
    QAction* playEngineAction_;
    QAction* manageEnginesAction_ = nullptr;
    QAction* engineMatchAction_ = nullptr;
    QAction* tournamentLabAction_ = nullptr;
    QAction* trainingStudioAction_ = nullptr;
    QAction* stopEngineMatchAction_ = nullptr;
    QLabel* engineMatchPaceLabel_ = nullptr;
    QComboBox* engineMatchPace_ = nullptr;
    int engineMatchDelayMs_ = 1000;
    QLabel* modeLabel_ = nullptr;
    QLabel* openingLabel_ = nullptr;
    Mode mode_ = Mode::Local;
    char humanSide_ = 'w';
    QLabel* engineStatus_;
    QLabel* engineScore_;
    QLabel* enginePv_;
    QLabel* tablebaseStatus_ = nullptr;
    QFutureWatcher<std::pair<quint64, zelyrachess::tablebase::Probe>>* tablebaseWatcher_ = nullptr;
    QStringList tablebasePaths_;
    QString tablebaseFen_;
    quint64 tablebaseGeneration_ = 0;
    bool tablebaseProbeRunning_ = false;
    bool tablebaseProbePending_ = false;
    zelyrachess::ui::EvaluationGraph* evaluationGraph_ = nullptr;
    QPlainTextEdit* engineOutput_;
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
    QGroupBox* gameAnalysisGroup_ = nullptr;
    QToolButton* positionAnalysisHeader_ = nullptr;
    QToolButton* gameAnalysisHeader_ = nullptr;
    QGridLayout* engineActionsLayout_ = nullptr;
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
    QAction* supportAction_ = nullptr;
    QAction* aboutAction_;
    QNetworkAccessManager* updateNetwork_ = nullptr;
    QAction* shareGame_ = nullptr;
    QAction* sharedGamesAction_ = nullptr;
    QPointer<QNetworkReply> pgnShareReply_;
    QProcess* updateProcess_ = nullptr;
    QDialog* updateProgressDialog_ = nullptr;
    QPlainTextEdit* updateLog_ = nullptr;
    QAction* exitAction_ = nullptr;
    QAction* installDataPackageAction_ = nullptr;
    QAction* browsePackageCatalogAction_ = nullptr;
    QAction* managePackagesAction_ = nullptr;
    QAction* trustPackageKeyAction_ = nullptr;
    QAction* revokePackageKeyAction_ = nullptr;
    QFutureWatcher<zelyrachess::packages::PackageStoreReport>* packageInstallWatcher_ = nullptr;
    QFutureWatcher<zelyrachess::packages::CatalogFetchResult>* packageCatalogWatcher_ = nullptr;
    QFutureWatcher<zelyrachess::packages::PackageDownloadResult>* packageDownloadWatcher_ = nullptr;
    std::shared_ptr<std::atomic_bool> packageInstallCancellation_;
    std::shared_ptr<std::atomic_bool> packageNetworkCancellation_;
    bool closeAfterPackageInstall_ = false;
    bool closeAfterPackageNetwork_ = false;
    QToolBar* toolbar_;
    QAction* newGame_;
    QAction* newChess960Game_;
    QAction* newTab_ = nullptr;
    QAction* editPosition_ = nullptr;
    QAction* copyFen_ = nullptr;
    QAction* pasteFen_ = nullptr;
    QAction* undo_;
    QAction* redo_;
    QAction* claimDraw_;
    QAction* offerDraw_;
    QAction* resign_;
    QAction* timeControlAction_;
    QAction* retryRecovery_;
    QAction* flip_;
    QAction* darkBoard_;
    QAction* chooseEngineAction_;
    QAction* analyzeEngineAction_;
    QAction* stopEngineAction_;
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
    std::optional<zelyrachess::game::PremoveIntent> pendingPremove_;
    bool restoredGeometry_ = false;
    zelyrachess::game::TimeControl selectedTimeControl_;
    int selectedTimeControlPreset_ = 0;
    zelyrachess::game::GameClock clock_{selectedTimeControl_};
    QTimer clockTimer_;
    QTimer engineMatchTurnTimer_;
    QLabel* whiteClockLabel_ = nullptr;
    QLabel* blackClockLabel_ = nullptr;
    std::unordered_map<std::size_t, zelyrachess::game::ClockSnapshot> clockHistory_;
    std::unordered_map<Board*, TabClockState> tabClocks_;
    std::size_t clockNodeId_ = 0;
    QString clockResult_;
    std::optional<zelyrachess::game::Outcome> clockPgnOutcome_;
    std::optional<std::size_t> clockPgnOutcomeNodeId_;
    ClockSource clockSource_;
};
