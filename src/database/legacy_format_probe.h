#pragma once

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QString>

namespace zelyrachess::database {

enum class LegacyChessFormat {
    Unknown,
    OpenPgn,
    OpenEpd,
    OpenSqlite,
    OpenPolyglotBin,
    ProprietaryCbf,
    ProprietaryCbh,
    ProprietaryCtg,
    ScidSi4,
    ScidSi5,
};

struct LegacyFormatProbeResult {
    LegacyChessFormat format = LegacyChessFormat::Unknown;
    QString formatName;
    bool isProprietary = false;
    bool supportedDirectly = false;
    QString legalAndTechnicalSummary;
    QString recommendedMigration;
};

// Safely inspects file extension and up to 64 header bytes (read-only, never crashes)
// to identify legacy/proprietary chess formats and guide users to open-format migration.
[[nodiscard]] inline LegacyFormatProbeResult probeLegacyChessFormat(const QString& path) {
    LegacyFormatProbeResult res;
    const QFileInfo fi(path);
    const QString ext = fi.suffix().toLower();

    QByteArray header;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        header = f.read(64);
    }

    if (header.startsWith("SQLite format 3")) {
        res.format = LegacyChessFormat::OpenSqlite;
        res.formatName = QStringLiteral("SQLite 3 (ZelyraChess Database)");
        res.supportedDirectly = true;
        res.legalAndTechnicalSummary = QStringLiteral("Open SQLite database format supported natively by ZelyraChess.");
        return res;
    }
    if (header.startsWith("Scid.si") || ext == QStringLiteral("si4")) {
        res.format = LegacyChessFormat::ScidSi4;
        res.formatName = QStringLiteral("Scid SI4 Index (.si4)");
        res.isProprietary = false;
        res.supportedDirectly = false;
        res.legalAndTechnicalSummary = QStringLiteral("Open-source Scid vs. PC binary index format (requires paired .sg4/.sn4 files).");
        res.recommendedMigration = QStringLiteral("Export the database as PGN in Scid vs. PC and import via Database → Import PGN.");
        return res;
    }
    if (ext == QStringLiteral("si5")) {
        res.format = LegacyChessFormat::ScidSi5;
        res.formatName = QStringLiteral("Scid SI5 Index (.si5)");
        res.isProprietary = false;
        res.supportedDirectly = false;
        res.legalAndTechnicalSummary = QStringLiteral("Open-source Scid 5 binary database format.");
        res.recommendedMigration = QStringLiteral("Export the database as PGN in Scid 5 and import via Database → Import PGN.");
        return res;
    }
    if (ext == QStringLiteral("cbf")) {
        res.format = LegacyChessFormat::ProprietaryCbf;
        res.formatName = QStringLiteral("ChessBase Legacy Archive (.cbf)");
        res.isProprietary = true;
        res.supportedDirectly = false;
        res.legalAndTechnicalSummary = QStringLiteral(
            "Undocumented proprietary legacy ChessBase format. Direct binary decoding is intentionally not shipped without an open specification.");
        res.recommendedMigration = QStringLiteral("Export games to standard PGN in ChessBase/Fritz and import into ZelyraChess.");
        return res;
    }
    if (ext == QStringLiteral("cbh") || ext == QStringLiteral("cbg") || ext == QStringLiteral("cbp")) {
        res.format = LegacyChessFormat::ProprietaryCbh;
        res.formatName = QStringLiteral("ChessBase Multi-File Database (.cbh/.cbg/.cbp)");
        res.isProprietary = true;
        res.supportedDirectly = false;
        res.legalAndTechnicalSummary = QStringLiteral(
            "Proprietary multi-file ChessBase database format with non-public internal structures.");
        res.recommendedMigration = QStringLiteral("Export games to standard PGN in ChessBase/Fritz and import into ZelyraChess.");
        return res;
    }
    if (ext == QStringLiteral("ctg")) {
        res.format = LegacyChessFormat::ProprietaryCtg;
        res.formatName = QStringLiteral("ChessBase Opening Book (.ctg)");
        res.isProprietary = true;
        res.supportedDirectly = false;
        res.legalAndTechnicalSummary = QStringLiteral(
            "Proprietary ChessBase opening book format. ZelyraChess natively supports open Polyglot (.bin) opening books.");
        res.recommendedMigration = QStringLiteral("Convert or export your opening repertoire to Polyglot (.bin) or PGN and load via Opening Advisor.");
        return res;
    }
    if (ext == QStringLiteral("pgn")) {
        res.format = LegacyChessFormat::OpenPgn;
        res.formatName = QStringLiteral("Portable Game Notation (.pgn)");
        res.supportedDirectly = true;
        res.legalAndTechnicalSummary = QStringLiteral("Open standard PGN supported natively by ZelyraChess.");
        return res;
    }
    if (ext == QStringLiteral("epd")) {
        res.format = LegacyChessFormat::OpenEpd;
        res.formatName = QStringLiteral("Extended Position Description (.epd)");
        res.supportedDirectly = true;
        res.legalAndTechnicalSummary = QStringLiteral("Open standard EPD supported natively by ZelyraChess.");
        return res;
    }
    if (ext == QStringLiteral("bin")) {
        res.format = LegacyChessFormat::OpenPolyglotBin;
        res.formatName = QStringLiteral("Polyglot Opening Book (.bin)");
        res.supportedDirectly = true;
        res.legalAndTechnicalSummary = QStringLiteral("Open Polyglot opening book format supported natively by ZelyraChess.");
        return res;
    }
    res.formatName = QStringLiteral("Unknown format");
    res.legalAndTechnicalSummary = QStringLiteral("Unrecognized file extension or header.");
    res.recommendedMigration = QStringLiteral("Convert to open PGN, EPD, Polyglot (.bin), or SQLite format.");
    return res;
}

} // namespace zelyrachess::database
