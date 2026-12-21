#pragma once

#include "database/game_search.h"

#include <QCoreApplication>
#include <QDialog>
#include <QFutureWatcher>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

#include <memory>
#include <optional>

class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QMenu;
class QPlainTextEdit;
class QPushButton;
class QSettings;
class QSpinBox;
class QTabWidget;
class QTableWidget;

namespace zelyrachess::ui {

class GameSearchDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(GameSearchDialog)
public:
    struct Selection {
        QString path;
        std::int64_t gameId;
    };

    GameSearchDialog(const QStringList& paths, const QString& ownGames, const QString& activeDatabase,
                     QSettings* settings, QWidget* parent);
    ~GameSearchDialog() override;
    [[nodiscard]] QVector<Selection> selectedGames() const;
    void attachPositionSearchTab(QWidget* positionSearchWidget, const QString& label);

private:
    void startSearch();
    void runPage();
    void showResults();
    void startExport(bool selectedOnly);
    void updateActions();
    void addRule(const database::GameSearchRule& rule = {});
    [[nodiscard]] QVariantMap snapshot() const;
    void restoreQuery(const QVariantMap& query);
    void populateSavedMenu(QMenu* menu);
    void populateHistoryMenu(QMenu* menu);
    void saveQuery();
    void rememberQuery(const QVariantMap& query);
    [[nodiscard]] QList<QLineEdit*> textFilters() const;
    [[nodiscard]] QList<QSpinBox*> numericFilters() const;
    [[nodiscard]] QList<QComboBox*> choiceFilters() const;

    QListWidget* sources_;
    QLineEdit* player_;
    QLineEdit* event_;
    QLineEdit* site_;
    QLineEdit* round_;
    QLineEdit* dateFrom_;
    QLineEdit* dateTo_;
    QLineEdit* eco_;
    QLineEdit* tagName_;
    QLineEdit* tagValue_;
    QSpinBox* minimumElo_;
    QSpinBox* maximumElo_;
    QSpinBox* minimumPlies_;
    QSpinBox* maximumPlies_;
    QComboBox* result_;
    QComboBox* comments_;
    QComboBox* variations_;
    QLabel* status_;
    QPlainTextEdit* errors_;
    QTableWidget* results_;
    QPushButton* search_;
    QPushButton* cancelSearch_;
    QPushButton* load_;
    QAction* exportSelected_;
    QAction* exportFiltered_;
    QPushButton* previous_;
    QPushButton* next_;
    QPushButton* removeRule_;
    QTableWidget* rules_;
    QSettings* settings_;
    QTabWidget* searchTabs_ = nullptr;
    QVariantList savedQueries_;
    QVariantList history_;
    std::optional<QVariantMap> pendingHistory_;
    database::GameSearchOptions options_;
    QStringList queryPaths_;
    QStringList queryNames_;
    QStringList searchedPaths_;
    QStringList searchedNames_;
    std::int64_t totalMatches_ = 0;
    bool hasResult_ = false;
    QVector<Selection> selections_;
    std::shared_ptr<std::atomic_bool> stop_;
    QFutureWatcher<database::MultiDatabaseGameSearchReport> watcher_;
    QFutureWatcher<database::PgnExportReport> exportWatcher_;
};

} // namespace zelyrachess::ui
