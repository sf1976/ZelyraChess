#pragma once

#include "ui/opening/opening_sources.h"
#include "core/game/game.h"

#include <QDateTime>
#include <QDeadlineTimer>
#include <QDialog>
#include <QPointer>
#include <QStringList>

#include <functional>
#include <memory>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QProcess;
class QPushButton;
class QSettings;
class QTableWidget;
class QTabWidget;
class Board;

namespace zelyrachess::ui {

class OpeningDialog final : public QDialog {
    Q_OBJECT

public:
    using BoardGame = std::function<const game::Game&()>;
    using SelectedDatabase = std::function<QString()>;
    OpeningDialog(QSettings* settings, BoardGame game, SelectedDatabase database, QWidget* parent = nullptr,
                  const QString& initialBook = {});
    ~OpeningDialog() override;
    void reloadBoardAppearance();
    void updatePosition(const chess::Position& position);
    void showAdvisor(bool advisor);
    void chooseBook(const QString& path);
    void reloadSavedLichessToken();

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
    void refreshAdvisor();
    void refreshBookSelector();
    void updateAdvisorInsights();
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
    void requestOnlineStatistics();
    void editToken(bool query);
    void runKeyring(const QStringList& arguments, QByteArray input,
                    std::function<void(bool, QByteArray)> finished);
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
    std::vector<opening::BookChoice> advisorChoices_;
    std::vector<opening::ObservedMove> observedMoves_;
    quint64 positionGeneration_ = 0;
    QDeadlineTimer nextOnline_{0};
    QNetworkAccessManager* network_;
    QPointer<QNetworkReply> reply_;
    QByteArray onlineToken_;
    QString keyringTool_;
    QProcess* keyringOperation_ = nullptr;
    bool lookedUpToken_ = false;

    QTabWidget* tabs_;
    Board* advisorBoard_ = nullptr;
    QLabel *positionLabel_{}, *bookLabel_{}, *status_{}, *source_{}, *advisorPosition_{};
    QLabel *advisorOpeningBanner_{}, *advisorInsight_{};
    QComboBox *advisorBookCombo_{};
    QCheckBox *autoLocalStats_{};
    QTableWidget *bookMoves_{}, *probabilities_{}, *stats_{};
    QPushButton *new_{}, *open_{}, *merge_{}, *import_{}, *addGame_{}, *optimize_{}, *save_{}, *saveAs_{};
    QPushButton *edit_{}, *remove_{}, *cancel_{}, *local_{}, *online_{};
    QPushButton *advisorBack_{}, *advisorForward_{}, *advisorFlip_{}, *advisorPlayMove_{}, *tokenButton_{};
    bool updatingBookCombo_ = false;
};

} // namespace zelyrachess::ui
