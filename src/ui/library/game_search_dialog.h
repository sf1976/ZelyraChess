#pragma once

#include "database/game_search.h"

#include <QCoreApplication>
#include <QDialog>
#include <QFutureWatcher>
#include <QStringList>
#include <QVector>

#include <memory>
#include <optional>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace zelyrachess::ui {

class GameSearchDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(GameSearchDialog)
public:
    struct Selection {
        QString path;
        std::int64_t gameId;
    };

    GameSearchDialog(const QStringList& paths, const QString& ownGames, const QString& activeDatabase, QWidget* parent);
    ~GameSearchDialog() override;
    [[nodiscard]] std::optional<Selection> selectedGame() const;

private:
    void startSearch();
    void showResults();
    void updateActions();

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
    QStringList searchedPaths_;
    QStringList searchedNames_;
    QVector<Selection> selections_;
    std::shared_ptr<std::atomic_bool> stop_;
    QFutureWatcher<database::MultiDatabaseGameSearchReport> watcher_;
};

} // namespace zelyrachess::ui
