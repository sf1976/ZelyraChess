#pragma once

#include "ui/board/board.h"
#include "ui/themes/theme_controller.h"
#include "ui/widgets/dialog_window.h"

#include <QColorDialog>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace zelyrachess::ui {

class AppearanceDialog final : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(AppearanceDialog)

public:
    AppearanceDialog(QSettings& settings, ThemeController& theme, QWidget* parent = nullptr,
                     bool gameAudioAvailable = false)
        : QDialog(parent), settings_(settings), theme_(theme) {
        enableDialogMaximizing(*this);
        setObjectName(QStringLiteral("appearanceSettings"));
        setWindowTitle(tr("Settings"));
        resize(820, 540);
        for (const auto profile : boardProfiles)
            profiles_[static_cast<unsigned>(profile)] = readBoardAppearance(&settings_, profile);

        auto* layout = new QVBoxLayout(this);
        auto* general = new QFormLayout;
        themeChoice_ = new QComboBox(this);
        themeChoice_->setObjectName(QStringLiteral("applicationThemeChoice"));
        themeChoice_->addItems({tr("System"), tr("Light"), tr("Dark")});
        themeChoice_->setCurrentIndex(static_cast<int>(theme_.theme()));
        general->addRow(tr("Application theme"), themeChoice_);
        if (gameAudioAvailable) {
            sounds_ = new QCheckBox(tr("Play move, check and checkmate sounds"), this);
            sounds_->setObjectName(QStringLiteral("gameSoundsChoice"));
            sounds_->setChecked(settings_.value(QStringLiteral("game/sounds_v1"), false).toBool());
            general->addRow(sounds_);
        }
        layout->addLayout(general);

        auto* content = new QHBoxLayout;
        auto* fields = new QFormLayout;
        profileChoice_ = new QComboBox(this);
        profileChoice_->setObjectName(QStringLiteral("boardProfileChoice"));
        profileChoice_->addItems({tr("Main game"), tr("Dual view"), tr("Training studio"),
                                  tr("Opening advisor"), tr("Position editor")});
        fields->addRow(tr("Board"), profileChoice_);

        pieces_ = new QComboBox(this);
        pieces_->setObjectName(QStringLiteral("boardPieceSetChoice"));
        pieces_->addItem(QStringLiteral("ZelyraChess"), static_cast<int>(PieceSet::ZelyraChess));
        pieces_->addItem(QStringLiteral("Cburnett"), static_cast<int>(PieceSet::Burnett));
        pieces_->addItem(QStringLiteral("Merida"), static_cast<int>(PieceSet::Merida));
        fields->addRow(tr("Piece set"), pieces_);

        light_ = new QPushButton(this);
        dark_ = new QPushButton(this);
        light_->setObjectName(QStringLiteral("lightSquareColor"));
        dark_->setObjectName(QStringLiteral("darkSquareColor"));
        light_->setAccessibleName(tr("Light squares"));
        dark_->setAccessibleName(tr("Dark squares"));
        fields->addRow(tr("Light squares"), light_);
        fields->addRow(tr("Dark squares"), dark_);
        auto* reset = new QPushButton(tr("Restore board defaults"), this);
        reset->setObjectName(QStringLiteral("resetBoardAppearance"));
        fields->addRow(reset);
        content->addLayout(fields);

        preview_ = new Board(this);
        preview_->setObjectName(QStringLiteral("appearanceBoardPreview"));
        preview_->setHumanInputAllowed(false);
        preview_->setFocusPolicy(Qt::NoFocus);
        content->addWidget(preview_, 1);
        layout->addLayout(content, 1);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] {
            for (const auto profile : boardProfiles) {
                const auto& appearance = profiles_[static_cast<unsigned>(profile)];
                if (appearance != readBoardAppearance(&settings_, profile))
                    writeBoardAppearance(settings_, profile, appearance);
            }
            const auto selectedTheme = static_cast<ThemeController::Theme>(themeChoice_->currentIndex());
            if (selectedTheme != theme_.theme()) theme_.apply(selectedTheme);
            if (sounds_) settings_.setValue(QStringLiteral("game/sounds_v1"), sounds_->isChecked());
            accept();
        });
        connect(profileChoice_, &QComboBox::currentIndexChanged, this, [this] { updatePreview(); });
        connect(pieces_, &QComboBox::currentIndexChanged, this, [this] {
            current().pieces = static_cast<PieceSet>(pieces_->currentData().toInt());
            updatePreview();
        });
        connect(light_, &QPushButton::clicked, this, [this] {
            chooseColor(current().light, current().lightSquare(), tr("Light squares"));
        });
        connect(dark_, &QPushButton::clicked, this, [this] {
            chooseColor(current().dark, current().darkSquare(), tr("Dark squares"));
        });
        connect(reset, &QPushButton::clicked, this, [this] {
            current() = {};
            updatePreview();
        });
        updatePreview();
    }

private:
    BoardAppearance& current() { return profiles_[static_cast<unsigned>(profileChoice_->currentIndex())]; }

    void chooseColor(QColor& color, const QColor& initial, const QString& title) {
        const QColor chosen = QColorDialog::getColor(initial, this, title);
        if (!chosen.isValid()) return;
        color = chosen;
        updatePreview();
    }

    static void showColor(QPushButton& button, const QColor& color) {
        button.setText(color.name().toUpper());
        const QColor ink = color.lightness() > 137 ? Qt::black : Qt::white;
        button.setStyleSheet(QStringLiteral("QPushButton { background: %1; color: %2; }")
                             .arg(color.name(), ink.name()));
    }

    void updatePreview() {
        const auto& appearance = current();
        const QSignalBlocker blocker(pieces_);
        pieces_->setCurrentIndex(pieces_->findData(static_cast<int>(appearance.pieces)));
        showColor(*light_, appearance.lightSquare());
        showColor(*dark_, appearance.darkSquare());
        preview_->setBoardAppearance(appearance);
    }

    QSettings& settings_;
    ThemeController& theme_;
    std::array<BoardAppearance, boardProfiles.size()> profiles_;
    QComboBox *themeChoice_{}, *profileChoice_{}, *pieces_{};
    QCheckBox* sounds_{};
    QPushButton *light_{}, *dark_{};
    Board* preview_{};
};

} // namespace zelyrachess::ui
