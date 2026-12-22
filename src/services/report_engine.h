#pragma once

#include "database/database_maintenance.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace zelyrachess::services {

struct ReportProvenance {
    QString reportKind; // e.g. "database_summary", "learning_analysis"
    QString sourceDescription;
    std::size_t sampleSize = 0;
    QString engineName;
    QString engineVersion;
    QString uncertaintyNote;
    QString generatedAtUtc;
    QString appVersion;
};

struct ReportTableRow {
    QStringList cells;
};

struct ReportSection {
    QString heading;
    QString summary;
    QStringList headers;
    std::vector<ReportTableRow> rows;
};

struct ReportRecommendation {
    QString topic;
    QString recommendation;
    QString justification; // Mandatory concrete justification per Roadmap 2.8.2
    int priority = 1;      // 1 = highest
};

struct UnifiedReport {
    QString title;
    ReportProvenance provenance;
    std::vector<ReportSection> sections;
    std::vector<ReportRecommendation> recommendations;
};

struct LearningTopicStat {
    QString topicName;
    int gamesSampled = 0;
    int mistakes = 0;
    int blunders = 0;
    double puzzleSuccessPercent = 100.0;
};

struct LearningAnalysisInput {
    QString learnerName;
    QString sourceDescription;
    std::size_t analyzedGamesCount = 0;
    QString engineName;
    QString engineVersion;
    int searchDepth = 16;
    double openingAcpl = 0.0;
    double middlegameAcpl = 0.0;
    double endgameAcpl = 0.0;
    std::vector<LearningTopicStat> topics;
};

[[nodiscard]] inline QString escapeCsvField(const QString& raw) {
    const bool needsQuotes = raw.contains(QLatin1Char(',')) ||
                             raw.contains(QLatin1Char('"')) ||
                             raw.contains(QLatin1Char('\n')) ||
                             raw.contains(QLatin1Char('\r'));
    if (!needsQuotes) return raw;
    QString escaped = raw;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

class ReportEngine final {
public:
    static constexpr const char* kSchemaVersion = "zelyra-report/v1";

    [[nodiscard]] static UnifiedReport buildDatabaseSummaryReport(
        const database::DatabaseStatistics& stats,
        const QString& sourcePath) {
        UnifiedReport rep;
        rep.title = QObject::tr("ZelyraChess — Database Summary Report");
        rep.provenance.reportKind = QStringLiteral("database_summary");
        rep.provenance.sourceDescription = sourcePath;
        rep.provenance.sampleSize = static_cast<std::size_t>(std::max<std::int64_t>(0, stats.activeGames));
        rep.provenance.generatedAtUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        rep.provenance.appVersion = QCoreApplication::applicationVersion().isEmpty()
            ? QStringLiteral("2.8.0")
            : QCoreApplication::applicationVersion();
        rep.provenance.uncertaintyNote = (stats.activeGames < 20)
            ? QObject::tr("Small sample size (%1 active games): percentage statistics have high variance.").arg(stats.activeGames)
            : QObject::tr("Computed directly from %1 active database records without sampling.").arg(stats.activeGames);

        ReportSection overview;
        overview.heading = QObject::tr("Database Overview");
        overview.headers = {QObject::tr("Metric"), QObject::tr("Value")};
        overview.rows.push_back({{QObject::tr("Active games"), QString::number(stats.activeGames)}});
        overview.rows.push_back({{QObject::tr("Deleted games (Trash)"), QString::number(stats.deletedGames)}});
        overview.rows.push_back({{QObject::tr("Distinct players"), QString::number(stats.playerCount)}});
        overview.rows.push_back({{QObject::tr("Distinct events"), QString::number(stats.eventCount)}});
        overview.rows.push_back({{QObject::tr("White wins (1-0)"), QString::number(stats.whiteWins)}});
        overview.rows.push_back({{QObject::tr("Black wins (0-1)"), QString::number(stats.blackWins)}});
        overview.rows.push_back({{QObject::tr("Draws (1/2-1/2)"), QString::number(stats.draws)}});
        overview.rows.push_back({{QObject::tr("Unfinished (*)"), QString::number(stats.unfinishedGames)}});
        overview.rows.push_back({{QObject::tr("Games with ECO"), QString::number(stats.gamesWithEco)}});
        overview.rows.push_back({{QObject::tr("Indexed position rows"), QString::number(stats.indexedPositionRows)}});
        overview.rows.push_back({{QObject::tr("Pending position index games"), QString::number(stats.pendingPositionIndexGames)}});
        overview.rows.push_back({{QObject::tr("Average Elo"), stats.averageElo ? QString::number(*stats.averageElo, 'f', 1) : QStringLiteral("—")}});
        overview.rows.push_back({{QObject::tr("Date span"),
            (stats.earliestDate && stats.latestDate)
                ? QStringLiteral("%1 – %2").arg(QString::fromStdString(*stats.earliestDate), QString::fromStdString(*stats.latestDate))
                : QStringLiteral("—")}});
        rep.sections.push_back(std::move(overview));

        if (stats.pendingPositionIndexGames > 0) {
            rep.recommendations.push_back({
                QObject::tr("Position Index"),
                QObject::tr("Run 'Backup, Repair & Reindex' in Database Manager."),
                QObject::tr("%1 active game(s) are still pending position indexing.").arg(stats.pendingPositionIndexGames),
                1});
        }
        return rep;
    }

    [[nodiscard]] static UnifiedReport buildLearningAnalysisReport(const LearningAnalysisInput& in) {
        UnifiedReport rep;
        rep.title = QObject::tr("ZelyraChess — Learning & Weakness Analysis (%1)")
                        .arg(in.learnerName.trimmed().isEmpty() ? QObject::tr("Player") : in.learnerName.trimmed());
        rep.provenance.reportKind = QStringLiteral("learning_analysis");
        rep.provenance.sourceDescription = in.sourceDescription;
        rep.provenance.sampleSize = in.analyzedGamesCount;
        rep.provenance.engineName = in.engineName;
        rep.provenance.engineVersion = in.engineVersion;
        rep.provenance.generatedAtUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        rep.provenance.appVersion = QCoreApplication::applicationVersion().isEmpty()
            ? QStringLiteral("2.8.0")
            : QCoreApplication::applicationVersion();
        rep.provenance.uncertaintyNote = QObject::tr(
            "ACPL and blunder metrics are engine-dependent estimates (engine: %1 %2, depth %3, sample: %4 games) "
            "and may vary with deeper search or alternative engines.")
            .arg(in.engineName.isEmpty() ? QStringLiteral("—") : in.engineName,
                 in.engineVersion,
                 QString::number(in.searchDepth))
            .arg(in.analyzedGamesCount);

        ReportSection phases;
        phases.heading = QObject::tr("Average Centipawn Loss (ACPL) by Game Phase");
        phases.headers = {QObject::tr("Phase"), QObject::tr("ACPL")};
        phases.rows.push_back({{QObject::tr("Opening"), QString::number(in.openingAcpl, 'f', 1)}});
        phases.rows.push_back({{QObject::tr("Middlegame"), QString::number(in.middlegameAcpl, 'f', 1)}});
        phases.rows.push_back({{QObject::tr("Endgame"), QString::number(in.endgameAcpl, 'f', 1)}});
        rep.sections.push_back(std::move(phases));

        if (!in.topics.empty()) {
            ReportSection topicsSec;
            topicsSec.heading = QObject::tr("Topic Breakdown");
            topicsSec.headers = {QObject::tr("Topic"), QObject::tr("Games"), QObject::tr("Mistakes"), QObject::tr("Blunders"), QObject::tr("Puzzle Score %")};
            for (const auto& t : in.topics) {
                topicsSec.rows.push_back({{
                    t.topicName,
                    QString::number(t.gamesSampled),
                    QString::number(t.mistakes),
                    QString::number(t.blunders),
                    QString::number(t.puzzleSuccessPercent, 'f', 1) + QLatin1Char('%'),
                }});
            }
            rep.sections.push_back(std::move(topicsSec));
        }

        // Deterministic justified recommendations based on weakest game phase & topics
        int prio = 1;
        if (in.endgameAcpl >= in.middlegameAcpl && in.endgameAcpl >= in.openingAcpl && in.endgameAcpl >= 35.0) {
            rep.recommendations.push_back({
                QObject::tr("Endgame precision"),
                QObject::tr("Practice Rook and Pawn endgames in the Learning Center & Syzygy Endgame Advisor."),
                QObject::tr("Endgame ACPL (%1) is your highest error phase across %2 analyzed games.")
                    .arg(in.endgameAcpl, 0, 'f', 1).arg(in.analyzedGamesCount),
                prio++});
        } else if (in.middlegameAcpl >= in.openingAcpl && in.middlegameAcpl >= 35.0) {
            rep.recommendations.push_back({
                QObject::tr("Middlegame tactics & calculation"),
                QObject::tr("Train tactical motifs (forks, double checks, sacrifices) in Training Studio."),
                QObject::tr("Middlegame ACPL (%1) exceeds Opening (%2) and Endgame (%3).")
                    .arg(in.middlegameAcpl, 0, 'f', 1)
                    .arg(in.openingAcpl, 0, 'f', 1)
                    .arg(in.endgameAcpl, 0, 'f', 1),
                prio++});
        } else if (in.openingAcpl >= 30.0) {
            rep.recommendations.push_back({
                QObject::tr("Opening repertoire review"),
                QObject::tr("Run Repertoire Drill on your main lines and inspect Opening Advisor deviations."),
                QObject::tr("Opening ACPL (%1) indicates recurring early inaccuracies across %2 games.")
                    .arg(in.openingAcpl, 0, 'f', 1).arg(in.analyzedGamesCount),
                prio++});
        }

        for (const auto& t : in.topics) {
            if (t.blunders >= 2 || t.puzzleSuccessPercent < 65.0) {
                rep.recommendations.push_back({
                    t.topicName,
                    QObject::tr("Schedule focused spaced-repetition drills on '%1'.").arg(t.topicName),
                    QObject::tr("Observed %1 blunder(s), %2 mistake(s), and %3% puzzle success over %4 game(s).")
                        .arg(t.blunders).arg(t.mistakes).arg(t.puzzleSuccessPercent, 0, 'f', 1).arg(t.gamesSampled),
                    prio++});
            }
        }
        return rep;
    }

    [[nodiscard]] static bool exportReportHtml(const QString& path, const UnifiedReport& rep) {
        if (path.trimmed().isEmpty()) return false;
        QString html;
        html.reserve(8192);
        html += QStringLiteral(
            "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
            "<title>%1</title>\n"
            "<style>body{font-family:system-ui,sans-serif;max-width:940px;margin:24px auto;padding:0 16px;color:#0f172a;background:#f8fafc}"
            "header{background:#0f172a;color:#fff;padding:18px 22px;border-radius:10px;margin-bottom:18px}"
            "section{background:#fff;border:1px solid #e2e8f0;border-radius:10px;padding:16px 20px;margin-bottom:16px}"
            "h2{margin:0 0 10px;color:#0f766e;font-size:1.1rem}"
            "table{width:100%;border-collapse:collapse}th,td{text-align:left;padding:6px 10px;border-bottom:1px solid #e2e8f0}"
            "th{background:#f1f5f9}.note{color:#475569;font-size:.9rem;font-style:italic}</style>\n</head>\n<body>\n")
            .arg(rep.title.toHtmlEscaped());
        html += QStringLiteral("<header><h1>%1</h1><div>%2 &bull; Sample: %3 &bull; %4</div></header>\n")
                    .arg(rep.title.toHtmlEscaped(),
                         rep.provenance.sourceDescription.toHtmlEscaped())
                    .arg(rep.provenance.sampleSize)
                    .arg(rep.provenance.generatedAtUtc.toHtmlEscaped());
        if (!rep.provenance.uncertaintyNote.isEmpty()) {
            html += QStringLiteral("<section><p class=\"note\">%1</p></section>\n")
                        .arg(rep.provenance.uncertaintyNote.toHtmlEscaped());
        }
        for (const auto& sec : rep.sections) {
            html += QStringLiteral("<section><h2>%1</h2><table><thead><tr>").arg(sec.heading.toHtmlEscaped());
            for (const auto& h : sec.headers) html += QStringLiteral("<th>%1</th>").arg(h.toHtmlEscaped());
            html += QStringLiteral("</tr></thead><tbody>\n");
            for (const auto& row : sec.rows) {
                html += QStringLiteral("<tr>");
                for (const auto& cell : row.cells) html += QStringLiteral("<td>%1</td>").arg(cell.toHtmlEscaped());
                html += QStringLiteral("</tr>\n");
            }
            html += QStringLiteral("</tbody></table></section>\n");
        }
        if (!rep.recommendations.empty()) {
            html += QStringLiteral("<section><h2>%1</h2><ul>\n").arg(QObject::tr("Recommendations").toHtmlEscaped());
            for (const auto& rec : rep.recommendations) {
                html += QStringLiteral("<li><b>%1:</b> %2 <span class=\"note\">(%3)</span></li>\n")
                            .arg(rec.topic.toHtmlEscaped(),
                                 rec.recommendation.toHtmlEscaped(),
                                 rec.justification.toHtmlEscaped());
            }
            html += QStringLiteral("</ul></section>\n");
        }
        html += QStringLiteral("<footer>ZelyraChess %1 &bull; Schema %2</footer>\n</body>\n</html>\n")
                    .arg(rep.provenance.appVersion.toHtmlEscaped(), QString::fromLatin1(kSchemaVersion));

        const QByteArray bytes = html.toUtf8();
        QSaveFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }

    [[nodiscard]] static bool exportReportJson(const QString& path, const UnifiedReport& rep) {
        if (path.trimmed().isEmpty()) return false;
        QJsonObject prov{
            {QStringLiteral("reportKind"), rep.provenance.reportKind},
            {QStringLiteral("source"), rep.provenance.sourceDescription},
            {QStringLiteral("sampleSize"), static_cast<qint64>(rep.provenance.sampleSize)},
            {QStringLiteral("engineName"), rep.provenance.engineName},
            {QStringLiteral("engineVersion"), rep.provenance.engineVersion},
            {QStringLiteral("uncertaintyNote"), rep.provenance.uncertaintyNote},
            {QStringLiteral("generatedAtUtc"), rep.provenance.generatedAtUtc},
            {QStringLiteral("appVersion"), rep.provenance.appVersion},
        };
        QJsonArray sectionsArr;
        for (const auto& sec : rep.sections) {
            QJsonArray hdrs;
            for (const auto& h : sec.headers) hdrs.append(h);
            QJsonArray rowsArr;
            for (const auto& row : sec.rows) {
                QJsonArray r;
                for (const auto& c : row.cells) r.append(c);
                rowsArr.append(r);
            }
            sectionsArr.append(QJsonObject{
                {QStringLiteral("heading"), sec.heading},
                {QStringLiteral("headers"), hdrs},
                {QStringLiteral("rows"), rowsArr},
            });
        }
        QJsonArray recsArr;
        for (const auto& rec : rep.recommendations) {
            recsArr.append(QJsonObject{
                {QStringLiteral("topic"), rec.topic},
                {QStringLiteral("recommendation"), rec.recommendation},
                {QStringLiteral("justification"), rec.justification},
                {QStringLiteral("priority"), rec.priority},
            });
        }
        const QJsonObject root{
            {QStringLiteral("schema"), QString::fromLatin1(kSchemaVersion)},
            {QStringLiteral("title"), rep.title},
            {QStringLiteral("provenance"), prov},
            {QStringLiteral("sections"), sectionsArr},
            {QStringLiteral("recommendations"), recsArr},
        };
        const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
        QSaveFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }

    [[nodiscard]] static bool exportReportCsv(const QString& path, const UnifiedReport& rep) {
        if (path.trimmed().isEmpty()) return false;
        QString out;
        out += QStringLiteral("Section,Column1,Column2,Column3,Column4,Column5\n");
        for (const auto& sec : rep.sections) {
            for (const auto& row : sec.rows) {
                QStringList cols;
                cols.push_back(escapeCsvField(sec.heading));
                for (int i = 0; i < 5; ++i) {
                    cols.push_back(i < row.cells.size() ? escapeCsvField(row.cells[i]) : QString{});
                }
                out += cols.join(QLatin1Char(',')) + QLatin1Char('\n');
            }
        }
        for (const auto& rec : rep.recommendations) {
            out += QStringList{
                escapeCsvField(QStringLiteral("Recommendation")),
                escapeCsvField(rec.topic),
                escapeCsvField(rec.recommendation),
                escapeCsvField(rec.justification),
                QString::number(rec.priority),
                QString{},
            }.join(QLatin1Char(',')) + QLatin1Char('\n');
        }
        const QByteArray bytes = out.toUtf8();
        QSaveFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }
};

} // namespace zelyrachess::services
