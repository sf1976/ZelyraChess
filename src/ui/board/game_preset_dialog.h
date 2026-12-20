#pragma once

#include "core/game/game_preset.h"
#include "ui/board/position_editor_dialog.h"
#include "ui/widgets/dialog_window.h"

#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>

namespace zelyrachess::ui {

struct GamePreset {
    QString fen;
    QString moves;
};

class GamePresetDialog final : public QDialog {
public:
    GamePresetDialog(GamePreset base, const GamePreset& initial, bool chess960,
                     QSettings* settings, QWidget* parent)
        : QDialog(parent), chess960_(chess960), settings_(settings) {
        enableDialogMaximizing(*this);
        setObjectName("gamePresetDialog");
        setWindowTitle(QObject::tr("Game preset"));
        auto* layout = new QVBoxLayout(this);
        auto* form = new QFormLayout;
        auto* builtIn = new QComboBox(this);
        builtIn->setObjectName("gamePresetBuiltIn");
        builtIn->addItem(QObject::tr("Starting position"), base.fen);
        if (!chess960_) {
            builtIn->addItem(QObject::tr("White without queen"),
                             QString::fromUtf8(game::noWhiteQueenFen.data(), game::noWhiteQueenFen.size()));
            builtIn->addItem(QObject::tr("White without queenside rook"),
                             QString::fromUtf8(game::noWhiteQueensideRookFen.data(), game::noWhiteQueensideRookFen.size()));
            builtIn->addItem(QObject::tr("Rook and pawns vs. pawn"), QString::fromLatin1(game::rookAndPawnsFen.data()));
        }
        form->addRow(QObject::tr("Built-in presets"), builtIn);

        fen_ = new QLineEdit(initial.fen, this);
        fen_->setObjectName("gamePresetFen");
        fen_->setMaxLength(static_cast<int>(chess::kMaxFenBytes));
        auto* edit = new QPushButton(QObject::tr("Edit position…"), this);
        auto* fenRow = new QHBoxLayout;
        fenRow->addWidget(fen_, 1);
        fenRow->addWidget(edit);
        form->addRow(QObject::tr("FEN"), fenRow);
        moves_ = new QLineEdit(initial.moves, this);
        moves_->setObjectName("gamePresetMoves");
        moves_->setMaxLength(static_cast<int>(game::gamePresetMaxMoveText));
        moves_->setPlaceholderText(QStringLiteral("e4 e5 Nf3"));
        moves_->setToolTip(QObject::tr("Separate SAN or UCI moves with spaces. Omit move numbers."));
        form->addRow(QObject::tr("Preset moves"), moves_);
        layout->addLayout(form);

        if (settings_) {
            saved_ = new QComboBox(this);
            saved_->setObjectName("gamePresetLibrary");
            auto* library = new QHBoxLayout;
            auto* save = new QPushButton(QObject::tr("Save preset…"), this);
            save->setObjectName("gamePresetSave");
            auto* remove = new QPushButton(QObject::tr("Delete preset"), this);
            remove->setObjectName("gamePresetDelete");
            library->addWidget(saved_, 1);
            library->addWidget(save);
            library->addWidget(remove);
            layout->addLayout(library);
            connect(saved_, &QComboBox::currentIndexChanged, this, [this, remove](int index) {
                remove->setEnabled(index > 0);
                if (index <= 0) return;
                const auto entry = saved_->currentData().toMap();
                fen_->setText(entry.value("fen").toString());
                moves_->setText(entry.value("moves").toString());
                status_->clear();
            });
            connect(save, &QPushButton::clicked, this, [this] { savePreset(); });
            connect(remove, &QPushButton::clicked, this, [this] {
                auto list = libraryEntries();
                const auto index = indexOf(list, saved_->currentText());
                if (index >= 0) list.removeAt(index);
                if (writeLibrary(list)) refreshLibrary();
            });
            remove->setEnabled(false);
            refreshLibrary();
        }

        status_ = new QLabel(this);
        status_->setObjectName("gamePresetStatus");
        status_->setWordWrap(true);
        layout->addWidget(status_);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        buttons->button(QDialogButtonBox::Ok)->setObjectName("gamePresetApply");
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::accepted, this, [this] { if (valid()) accept(); });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(builtIn, &QComboBox::activated, this, [this, builtIn] {
            fen_->setText(builtIn->currentData().toString());
            moves_->clear();
            if (saved_) saved_->setCurrentIndex(0);
            status_->clear();
        });
        connect(edit, &QPushButton::clicked, this, [this] {
            PositionEditorDialog editor(fen_->text().trimmed(), chess960_, this);
            if (editor.exec() == QDialog::Accepted) fen_->setText(editor.fen());
        });
        resize(620, sizeHint().height());
    }

    [[nodiscard]] GamePreset preset() const {
        return {fen_->text().trimmed(), moves_->text().simplified()};
    }

private:
    static constexpr auto settingsKey = "game/start_presets_v1";
    static constexpr qsizetype maxPresets = 32;

    bool valid() {
        const auto value = preset();
        const auto result = game::buildPresetGame(value.fen.toStdString(), chess960_, value.moves.toStdString());
        if (result) return true;
        using Reason = game::GamePresetError::Reason;
        switch (result.error().reason) {
        case Reason::Position: status_->setText(QObject::tr("Enter a valid FEN for the selected chess variant.")); break;
        case Reason::MovesLimit: status_->setText(QObject::tr("A preset can contain at most %1 half-moves.").arg(game::gamePresetMaxPlies)); break;
        case Reason::Move: status_->setText(QObject::tr("Preset move %1 is invalid or illegal.").arg(result.error().ply)); break;
        case Reason::Finished: status_->setText(QObject::tr("The preset must end in a playable position.")); break;
        }
        return false;
    }

    QVariantList libraryEntries() const { return settings_->value(settingsKey).toList().mid(0, maxPresets); }

    qsizetype indexOf(const QVariantList& list, const QString& name) const {
        for (qsizetype i = 0; i < list.size(); ++i) {
            const auto entry = list.at(i).toMap();
            if (entry.value("chess960").toBool() == chess960_ && entry.value("name").toString() == name) return i;
        }
        return -1;
    }

    void refreshLibrary() {
        saved_->clear();
        saved_->addItem(QObject::tr("Saved presets"));
        for (const auto& value : libraryEntries()) {
            const auto entry = value.toMap();
            const auto name = entry.value("name").toString();
            if (entry.value("chess960").toBool() == chess960_ && !name.isEmpty())
                saved_->addItem(name, entry);
        }
    }

    bool writeLibrary(const QVariantList& list) {
        settings_->setValue(settingsKey, list);
        settings_->sync();
        if (settings_->status() == QSettings::NoError) return true;
        status_->setText(QObject::tr("The preset library could not be saved."));
        return false;
    }

    void savePreset() {
        if (!valid()) return;
        bool accepted = false;
        const auto name = QInputDialog::getText(this, QObject::tr("Save preset"), QObject::tr("Preset name:"),
            QLineEdit::Normal, saved_->currentIndex() > 0 ? saved_->currentText() : QString(), &accepted).trimmed();
        if (!accepted) return;
        if (name.isEmpty() || name.size() > 80) {
            status_->setText(QObject::tr("Use a preset name between 1 and 80 characters."));
            return;
        }
        auto list = libraryEntries();
        const auto index = indexOf(list, name);
        if (index < 0 && list.size() >= maxPresets) {
            status_->setText(QObject::tr("The preset library already contains %1 entries.").arg(maxPresets));
            return;
        }
        if (index >= 0 && QMessageBox::question(this, QObject::tr("Replace preset?"),
                QObject::tr("Replace the saved preset “%1”?").arg(name),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        const auto value = preset();
        const QVariantMap entry{{"name", name}, {"fen", value.fen}, {"moves", value.moves}, {"chess960", chess960_}};
        if (index < 0) list.push_back(entry);
        else list[index] = entry;
        if (!writeLibrary(list)) return;
        refreshLibrary();
        saved_->setCurrentIndex(saved_->findText(name, Qt::MatchExactly));
    }

    bool chess960_;
    QSettings* settings_;
    QLineEdit *fen_{}, *moves_{};
    QComboBox* saved_{};
    QLabel* status_{};
};

} // namespace zelyrachess::ui
