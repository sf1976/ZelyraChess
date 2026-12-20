#pragma once

#include <QColor>
#include <QSettings>
#include <array>
#include <cctype>

namespace zelyrachess::ui {

enum class BoardProfile { Game, Dual, Training, Opening, Editor };
enum class PieceSet { ZelyraChess, Burnett, Merida };

inline constexpr std::array boardProfiles{
    BoardProfile::Game, BoardProfile::Dual, BoardProfile::Training, BoardProfile::Opening, BoardProfile::Editor
};

inline QString profileKey(BoardProfile profile) {
    constexpr std::array keys{"game", "dual", "training", "opening", "editor"};
    return QStringLiteral("appearance/boards_v1/%1/").arg(QLatin1String(keys.at(static_cast<unsigned>(profile))));
}

struct BoardAppearance {
    PieceSet pieces = PieceSet::ZelyraChess;
    QColor light;
    QColor dark;
    bool shaded = false;

    [[nodiscard]] QColor lightSquare() const {
        return light.isValid() ? light : QColor(shaded ? "#c2cbbf" : "#f3e8d1");
    }
    [[nodiscard]] QColor darkSquare() const {
        return dark.isValid() ? dark : QColor(shaded ? "#456f5e" : "#73947a");
    }
    bool operator==(const BoardAppearance&) const = default;
};

inline QString pieceResource(PieceSet set, char piece) {
    const auto letter = static_cast<unsigned char>(piece);
    QString folder;
    if (set == PieceSet::Burnett) folder = QStringLiteral("cburnett/");
    if (set == PieceSet::Merida) folder = QStringLiteral("merida/");
    return QStringLiteral(":/zelyrachess/pieces/%1%2%3.svg")
        .arg(folder, std::isupper(letter) ? QStringLiteral("w") : QStringLiteral("b"),
             QChar::fromLatin1(static_cast<char>(std::toupper(letter))));
}

inline BoardAppearance readBoardAppearance(const QSettings* settings, BoardProfile profile) {
    if (!settings) return {};
    const auto key = profileKey(profile);
    const auto set = settings->value(key + QStringLiteral("pieces")).toString();
    const auto pieces = set == QStringLiteral("cburnett") ? PieceSet::Burnett :
        set == QStringLiteral("merida") ? PieceSet::Merida : PieceSet::ZelyraChess;
    const bool legacyDark = profile == BoardProfile::Game &&
        settings->value(QStringLiteral("appearance/dark_board_v1")).toBool();
    return {pieces, QColor(settings->value(key + QStringLiteral("light")).toString()),
            QColor(settings->value(key + QStringLiteral("dark")).toString()),
            settings->value(key + QStringLiteral("shaded"), legacyDark).toBool()};
}

inline void writeBoardAppearance(QSettings& settings, BoardProfile profile, const BoardAppearance& appearance) {
    const auto key = profileKey(profile);
    constexpr std::array names{"zelyrachess", "cburnett", "merida"};
    settings.setValue(key + QStringLiteral("pieces"), QLatin1String(names.at(static_cast<unsigned>(appearance.pieces))));
    settings.setValue(key + QStringLiteral("light"), appearance.light.isValid() ? appearance.light.name() : QString());
    settings.setValue(key + QStringLiteral("dark"), appearance.dark.isValid() ? appearance.dark.name() : QString());
    settings.setValue(key + QStringLiteral("shaded"), appearance.shaded);
}

} // namespace zelyrachess::ui
