#pragma once

#include "ui/opening/opening_sources.h"
#include "core/game/game.h"

#include <QDateTime>
#include <QDeadlineTimer>
#include <QDialog>
#include <QPointer>

#include <functional>
#include <memory>

class QCloseEvent;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QSettings;
class QTableWidget;
class QTabWidget;

namespace zelyrachess::ui {

class OpeningDialog final : public QDialog {
    Q_OBJECT

public:
    using BoardGame = std::function<const game::Game&()>;
    using SelectedDatabase = std::function<QString()>;
    OpeningDialog(QSettings* settings, BoardGame game, SelectedDatabase database, QWidget* parent = nullptr);
    ~OpeningDialog() override;
    void updatePosition(const chess::Position& position);
    void showAdvisor(bool advisor);

public slots:
    void reject() override;

private:
    using Book = std::shared_ptr<const opening::BookEntries>;
    struct Stamp {
        qint64 size = -1;
        QDateTime modified;
        bool operator==(const Stamp&) const = default;
    };
    void makeBookTab();
    void makeAdvisorTab();
    void refresh();
    void refreshButtons();
    void clearStatistics();
    void renderStatistics(const std::vector<opening::ObservedMove>& moves);
    void openBook(const QString& path);
    void mergeBook();
    void importPgn();
    void addCurrentGame();
    void editMove(bool remove);
    void optimizeBook();
    void saveBook(bool exportAs);
    void localStatistics();
    void onlineStatistics();
    void showMessage(const QString& message);
    [[nodiscard]] bool allowDiscard();
    [[nodiscard]] static Stamp stamp(const QString& path);
    [[nodiscard]] static std::expected<opening::BookEntries, QString> readBook(const QString& path);
    void adopt(Book book, const QString& path, Stamp loaded, bool dirty);

    template<class Work, class Receiver>
    void run(const QString& message, Work work, Receiver receiver, bool saving = false);

    QSettings* settings_;
    BoardGame boardGame_;
    SelectedDatabase selectedDatabase_;
    chess::Position position_;
    Book book_;
    QString path_;
    Stamp stamp_;
    bool dirty_ = false, busy_ = false, saving_ = false;
    std::shared_ptr<std::atomic_bool> stop_;
    std::vector<chess::Move> visibleMoves_;
    std::vector<opening::BookChoice> choices_;
    quint64 positionGeneration_ = 0;
    QDeadlineTimer nextOnline_{0};
    QNetworkAccessManager* network_;
    QPointer<QNetworkReply> reply_;
    QByteArray onlineToken_;

    QTabWidget* tabs_;
    QLabel *positionLabel_{}, *bookLabel_{}, *status_{}, *source_{};
    QTableWidget *bookMoves_{}, *probabilities_{}, *stats_{};
    QPushButton *new_{}, *open_{}, *merge_{}, *import_{}, *addGame_{}, *optimize_{}, *save_{}, *saveAs_{};
    QPushButton *edit_{}, *remove_{}, *cancel_{}, *local_{}, *online_{};
};

} // namespace zelyrachess::ui
