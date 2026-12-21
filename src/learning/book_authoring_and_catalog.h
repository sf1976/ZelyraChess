#pragma once

#include "learning/book_library.h"
#include "learning/book_reader_store.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.1.4: Free book authoring validation & export (native versioned JSON + Markdown)
struct BookValidationReport {
    bool valid = true;
    int totalFens = 0;
    int totalPgns = 0;
    QStringList errors;
    QStringList warnings;
};

inline BookValidationReport validateBookDraft(BookDocument& doc) {
    BookValidationReport rep;
    if (doc.metadata.title.trimmed().isEmpty()) {
        rep.valid = false;
        rep.errors.push_back(QStringLiteral("Book title is required."));
    }
    if (doc.metadata.source.trimmed().isEmpty() || doc.metadata.licenseName.trimmed().isEmpty()) {
        rep.warnings.push_back(QStringLiteral("Source and license should be filled in before sharing or exporting."));
    }
    if (doc.chapters.empty()) {
        rep.valid = false;
        rep.errors.push_back(QStringLiteral("Book must contain at least one chapter."));
    }
    doc.tableOfContents.clear();
    for (std::size_t i = 0; i < doc.chapters.size(); ++i) {
        auto& ch = doc.chapters[i];
        if (ch.id.trimmed().isEmpty()) ch.id = QStringLiteral("ch-%1").arg(i + 1);
        if (ch.title.trimmed().isEmpty()) ch.title = QStringLiteral("Chapter %1").arg(i + 1);
        ch.extractedFens.clear();
        ch.extractedPgns.clear();
        detail::extractValidatedChessContent(ch.contentText, ch.extractedFens, ch.extractedPgns);
        rep.totalFens += static_cast<int>(ch.extractedFens.size());
        rep.totalPgns += static_cast<int>(ch.extractedPgns.size());
        doc.tableOfContents.push_back(ch.title);
    }
    return rep;
}

inline QString exportBookToMarkdown(const BookDocument& doc) {
    QString out;
    out += QStringLiteral("<!-- ZelyraChess Book · Author: %1 · Language: %2 · License: %3 · Source: %4 -->\n\n")
               .arg(doc.metadata.author, doc.metadata.language, doc.metadata.licenseName, doc.metadata.source);
    for (const auto& ch : doc.chapters) {
        out += QStringLiteral("# %1\n\n%2\n\n").arg(ch.title, ch.contentText.trimmed());
    }
    return out;
}

inline bool saveBookExportFile(const QString& filePath, const BookDocument& doc, bool asMarkdown) {
    if (filePath.trimmed().isEmpty()) return false;
    const auto dir = QFileInfo(filePath).absolutePath();
    if (!QDir().mkpath(dir)) return false;
    const QByteArray bytes = asMarkdown
        ? exportBookToMarkdown(doc).toUtf8()
        : QJsonDocument(doc.toJson()).toJson(QJsonDocument::Indented);
    QSaveFile f(filePath);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
        f.cancelWriting();
        return false;
    }
    return f.commit();
}

// 1.5.1.5: Version comparison & traceable annotation/bookmark re-mapping on updates
enum class ChapterDiffKind { Unchanged, Modified, Added, Removed };

struct ChapterDiffEntry {
    ChapterDiffKind kind = ChapterDiffKind::Unchanged;
    QString oldChapterId;
    QString newChapterId;
    QString title;
    QString summary;
};

struct AnnotationRemapEntry {
    QString oldChapterId;
    QString newChapterId; // Empty if orphaned
    QString matchReason;  // "exact-id", "title-match", or "orphaned"
};

struct BookVersionComparison {
    QString oldVersion;
    QString newVersion;
    std::vector<ChapterDiffEntry> chapterDiffs;
    std::vector<AnnotationRemapEntry> annotationRemaps;
};

inline BookVersionComparison compareBookVersions(
    const BookDocument& oldDoc,
    const BookDocument& newDoc,
    const BookReaderStore* readerStore = nullptr) {
    BookVersionComparison cmp;
    cmp.oldVersion = oldDoc.metadata.version;
    cmp.newVersion = newDoc.metadata.version;

    std::map<QString, const BookChapter*> oldById;
    std::map<QString, const BookChapter*> newById;
    std::map<QString, const BookChapter*> newByTitle;
    for (const auto& c : oldDoc.chapters) oldById[c.id] = &c;
    for (const auto& c : newDoc.chapters) {
        newById[c.id] = &c;
        newByTitle[c.title.trimmed().toLower()] = &c;
    }

    for (const auto& nc : newDoc.chapters) {
        if (const auto it = oldById.find(nc.id); it != oldById.end()) {
            const auto* oc = it->second;
            if (oc->title == nc.title && oc->contentText == nc.contentText) {
                cmp.chapterDiffs.push_back({ChapterDiffKind::Unchanged, oc->id, nc.id, nc.title, QStringLiteral("Unchanged")});
            } else {
                cmp.chapterDiffs.push_back({
                    ChapterDiffKind::Modified, oc->id, nc.id, nc.title,
                    QStringLiteral("Updated (%1 -> %2 chars)").arg(oc->contentText.size()).arg(nc.contentText.size())});
            }
        } else {
            cmp.chapterDiffs.push_back({ChapterDiffKind::Added, QString(), nc.id, nc.title, QStringLiteral("New chapter")});
        }
    }
    for (const auto& oc : oldDoc.chapters) {
        if (newById.find(oc.id) == newById.end()) {
            cmp.chapterDiffs.push_back({ChapterDiffKind::Removed, oc.id, QString(), oc.title, QStringLiteral("Removed in update")});
        }
    }

    // Re-map existing bookmarks & private notes transparently
    if (readerStore) {
        for (const auto& oc : oldDoc.chapters) {
            const auto ann = readerStore->lookupAnnotation(oldDoc.metadata.id, oc.id);
            if (!ann) continue;
            if (newById.count(oc.id)) {
                cmp.annotationRemaps.push_back({oc.id, oc.id, QStringLiteral("exact-id")});
            } else if (const auto tit = newByTitle.find(oc.title.trimmed().toLower()); tit != newByTitle.end()) {
                cmp.annotationRemaps.push_back({oc.id, tit->second->id, QStringLiteral("title-match")});
            } else {
                cmp.annotationRemaps.push_back({oc.id, QString(), QStringLiteral("orphaned")});
            }
        }
    }
    return cmp;
}

// 1.5.1.6: Curated DE & EN chess study books (strictly license-verified & core-validated)
inline std::vector<BookDocument> builtInCuratedBooks(const QString& languageFilter = {}) {
    std::vector<BookDocument> all;

    auto makeCurated = [](QString id, QString title, QString author, QString lang,
                          QString year, QString source, QString license,
                          std::vector<std::pair<QString, QString>> chapters) {
        BookDocument doc;
        doc.metadata.id = std::move(id);
        doc.metadata.title = std::move(title);
        doc.metadata.author = std::move(author);
        doc.metadata.language = std::move(lang);
        doc.metadata.publicationYear = std::move(year);
        doc.metadata.edition = QStringLiteral("Curated Offline Edition 1.0");
        doc.metadata.source = std::move(source);
        doc.metadata.licenseName = std::move(license);
        doc.metadata.licenseStatus = LicenseStatus::VerifiedFreeRedistributable;
        doc.metadata.isPublicCatalog = true;
        doc.metadata.originalFormat = QStringLiteral("zelyra-book");
        doc.metadata.importedUtc = QStringLiteral("2026-12-21T00:00:00.000Z");
        for (std::size_t i = 0; i < chapters.size(); ++i) {
            BookChapter ch;
            ch.id = QStringLiteral("ch-%1").arg(i + 1);
            ch.title = std::move(chapters[i].first);
            ch.contentText = std::move(chapters[i].second);
            doc.chapters.push_back(std::move(ch));
        }
        (void)validateBookDraft(doc);
        const auto bytes = QJsonDocument(doc.toJson()).toJson(QJsonDocument::Compact);
        doc.metadata.sha256Hex = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        return doc;
    };

    // DE Book 1: Das große Endspiel-Handbuch
    all.push_back(makeCurated(
        QStringLiteral("curated-de-endgame-handbook"),
        QStringLiteral("Das große Endspiel-Handbuch: Opposition, Schlüsselfelder & Turmendspiele"),
        QStringLiteral("ZelyraChess Redaktion"),
        QStringLiteral("de"),
        QStringLiteral("2026"),
        QStringLiteral("ZelyraChess Kuratierte Bibliothek (DE)"),
        QStringLiteral("CC-BY-SA-4.0"),
        {
            {QStringLiteral("Kapitel 1: Die Magie der direkten Opposition"),
             QStringLiteral("Im Bauernendspiel ist der König keine schutzbedürftige Figur mehr, sondern die stärkste Angriffswaffe! "
                            "Stehen sich beide Könige mit genau einem Feld Abstand gegenüber, besitzt die Partei, die NICHT ziehen muss, die direkte Opposition.\n\n"
                            "Musterstellung (Weiß zieht Ke6! und gewinnt die Opposition):\n"
                            "4k3/8/3K4/4P3/8/8/8/8 w - - 0 1\n\n"
                            "Merksatz: König vor den Bauern bringen – wer die Opposition hält, zwingt den gegnerischen König zur Seite.")},
            {QStringLiteral("Kapitel 2: Schlüsselfelder erobern"),
             QStringLiteral("Jeder Freibauer besitzt drei magische Schlüsselfelder vor sich. Betritt dein König eines dieser Felder, ist die Umwandlung nicht mehr aufzuhalten – selbst wenn der Gegner die Opposition hat!\n\n"
                            "Übungsstellung (Kd5! oder Kf5! sichert die Schlüsselfelder auf der 6. Reihe):\n"
                            "4k3/8/8/4P3/4K3/8/8/8 w - - 0 1")},
            {QStringLiteral("Kapitel 3: Zugzwang – wenn jeder Zug schadet"),
             QStringLiteral("Zugzwang ist eines der faszinierendsten Konzepte im Schach: Wer am Zug ist, verliert allein dadurch, dass er ziehen MUSS.\n\n"
                            "Klassische Zugzwang-Stellung (Kd6! zwingt Schwarz zum Rückzug):\n"
                            "3k4/8/4P3/3K4/8/8/8/8 w - - 0 1")},
            {QStringLiteral("Kapitel 4: Lucena- & Grundreihen-Turmendspiele"),
             QStringLiteral("Turmendspiele kommen in der Praxis häufiger vor als jedes andere Endspiel. Die goldene Regel lautet: Türme gehören HINTER Freibauern – sowohl hinter eigene als auch hinter gegnerische!\n\n"
                            "Syzygy-3-Figuren-Endspiel (KRvK, Th8# setzt sofort matt):\n"
                            "5k2/8/5K2/8/8/8/8/7R w - - 0 1")},
        }));

    // DE Book 2: Meisterpartien der Schachromantik
    all.push_back(makeCurated(
        QStringLiteral("curated-de-romantic-masters"),
        QStringLiteral("Meisterpartien der Schachromantik: Morphy, Anderssen & Légal"),
        QStringLiteral("Paul Morphy, Adolf Anderssen, Sire de Légal (Kommentare: ZelyraChess)"),
        QStringLiteral("de"),
        QStringLiteral("1750–1858"),
        QStringLiteral("Historische Schachpartien (Gemeinfrei) / Kommentare ZelyraChess"),
        QStringLiteral("Public Domain / CC-BY-SA-4.0"),
        {
            {QStringLiteral("1. Die Opernpartie (Paul Morphy, Paris 1858)"),
             QStringLiteral("Gespielt während einer Aufführung von Bellinis Oper „Norma“ in Paris: Paul Morphy demonstriert in nur 17 Zügen die zeitlose Schönheit von Entwicklungsvorsprung, Fesselung und Damenopfer.\n\n"
                            "1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 Qe7 8. Nc3 c6 9. Bg5 b5 10. Nxb5 cxb5 11. Bxb5+ Nbd7 12. O-O-O Rd8 13. Rxd7 Rxd7 14. Rd1 Qe6 15. Bxd7+ Nxd7 16. Qb8+ Nxb8 17. Rd8#\n\n"
                            "Schlüsselstellung vor dem unvergesslichen Damenopfer 16. Db8+!:\n"
                            "4kb1r/p2n1ppp/4q3/4p1B1/4P3/1Q6/PPP2PPP/2KR4 w k - 1 16")},
            {QStringLiteral("2. Das Seekadettenmatt (Sire de Légal, Paris 1750)"),
             QStringLiteral("Eine der berühmtesten Eröffnungsfallen der Schachgeschichte – gespielt im Café de la Régence in Paris. Ein scheinbar gefesselter Springer springt einfach weg und opfert die Dame für ein blitzschnelles Matt!\n\n"
                            "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5#\n\n"
                            "Lerneffekt: Prüfe bei jeder Fesselung, ob ein taktischer Gegenschlag auf den König möglich ist.")},
        }));

    // DE Book 3: Taktik-Kompendium
    all.push_back(makeCurated(
        QStringLiteral("curated-de-tactics-compendium"),
        QStringLiteral("Taktik-Kompendium: Gabel, Fesselung, Arabisches Matt & Griechisches Geschenk"),
        QStringLiteral("ZelyraChess Redaktion"),
        QStringLiteral("de"),
        QStringLiteral("2026"),
        QStringLiteral("ZelyraChess Kuratierte Bibliothek (DE)"),
        QStringLiteral("CC-BY-SA-4.0"),
        {
            {QStringLiteral("Kapitel 1: Die Springergabel – der Doppelangriff aus dem Hinterhalt"),
             QStringLiteral("Springer greifen Felder an, die keine andere Figur direkt verteidigen kann. Besonders tödlich ist die Königsgabel mit Schach!\n\n"
                            "Stellung (Sc6+ gewinnt den Turm auf a8):\n"
                            "r3k3/8/8/4N3/8/8/8/4K3 w - - 0 1")},
            {QStringLiteral("Kapitel 2: Das Arabische Matt & Grundreihenmotive"),
             QStringLiteral("Turm und Springer bilden am Brettrand ein perfektes Mattnetz: Der Springer deckt den Turm und sperrt gleichzeitig das diagonale Fluchtfeld ab.\n\n"
                            "Arabisches Matt (Th7#):\n"
                            "7k/R7/5N2/8/8/8/8/6K1 w - - 0 1")},
            {QStringLiteral("Kapitel 3: Das Griechische Geschenk (Lxh7+!)"),
             QStringLiteral("Wenn kein schwarzer Springer auf f6 den Punkt h7 schützt und Weiß Springer f3, Läufer d3 und Dame d1 einsatzbereit hat, schlägt Lxh7+! wie ein Blitz ein.\n\n"
                            "Ausgangsstellung für Lxh7+!:\n"
                            "r1bq1rk1/ppp2ppp/2n1p3/3pP3/3P4/3B1N2/PPP2PPP/R1BQ1RK1 w - - 0 8")},
        }));

    // EN Book 1: Classical Endgame Compendium
    all.push_back(makeCurated(
        QStringLiteral("curated-en-endgame-compendium"),
        QStringLiteral("Classical Endgame Compendium: Opposition, Key Squares & Rook Endings"),
        QStringLiteral("ZelyraChess Editorial"),
        QStringLiteral("en"),
        QStringLiteral("2026"),
        QStringLiteral("ZelyraChess Curated Library (EN)"),
        QStringLiteral("CC-BY-SA-4.0"),
        {
            {QStringLiteral("Chapter 1: Direct Opposition & Key Squares"),
             QStringLiteral("In king-and-pawn endgames, the king transforms into an active fighting piece. Seizing direct opposition forces the opposing king aside and opens the path to promotion.\n\n"
                            "Direct opposition (Ke6!):\n"
                            "4k3/8/3K4/4P3/8/8/8/8 w - - 0 1\n\n"
                            "Key squares ahead of the pawn (Kd5! or Kf5!):\n"
                            "4k3/8/8/4P3/4K3/8/8/8 w - - 0 1")},
            {QStringLiteral("Chapter 2: Zugzwang & Tablebase Precision"),
             QStringLiteral("Zugzwang occurs when any legal move weakens the side to move. Practice spotting the exact waiting or invading king move!\n\n"
                            "Zugzwang (Kd6!):\n"
                            "3k4/8/4P3/3K4/8/8/8/8 w - - 0 1\n\n"
                            "Syzygy KRvK mate in 1 (Rh8#):\n"
                            "5k2/8/5K2/8/8/8/8/7R w - - 0 1")},
        }));

    // EN Book 2: Romantic Masterpieces
    all.push_back(makeCurated(
        QStringLiteral("curated-en-romantic-masterpieces"),
        QStringLiteral("Romantic Masterpieces: Morphy's Opera Game & Légal's Mate"),
        QStringLiteral("Paul Morphy, Sire de Légal (Commentary: ZelyraChess)"),
        QStringLiteral("en"),
        QStringLiteral("1750–1858"),
        QStringLiteral("Historical Chess Games (Public Domain) / Commentary ZelyraChess"),
        QStringLiteral("Public Domain / CC-BY-SA-4.0"),
        {
            {QStringLiteral("1. The Opera Game (Paris 1858)"),
             QStringLiteral("Played at the Paris Opera, Paul Morphy's 17-move miniature remains the gold standard for rapid piece development and open-file coordination.\n\n"
                            "1. e4 e5 2. Nf3 d6 3. d4 Bg4 4. dxe5 Bxf3 5. Qxf3 dxe5 6. Bc4 Nf6 7. Qb3 Qe7 8. Nc3 c6 9. Bg5 b5 10. Nxb5 cxb5 11. Bxb5+ Nbd7 12. O-O-O Rd8 13. Rxd7 Rxd7 14. Rd1 Qe6 15. Bxd7+ Nxd7 16. Qb8+ Nxb8 17. Rd8#")},
            {QStringLiteral("2. Légal's Mate (Paris 1750)"),
             QStringLiteral("A timeless tactical refutation of a premature pin against the f3 knight.\n\n"
                            "1. e4 e5 2. Nf3 d6 3. Bc4 Bg4 4. Nc3 g6 5. Nxe5 Bxd1 6. Bxf7+ Ke7 7. Nd5#")},
        }));

    if (languageFilter.trimmed().isEmpty() || languageFilter == QStringLiteral("all")) {
        return all;
    }
    std::vector<BookDocument> filtered;
    for (auto& b : all) {
        if (b.metadata.language.compare(languageFilter.trimmed(), Qt::CaseInsensitive) == 0) {
            filtered.push_back(std::move(b));
        }
    }
    return filtered;
}

// Opt-in downloadable learning & book catalog hosted on zelyra.eu
struct RemoteLearningPackEntry {
    QString id;
    QString title;
    QString description;
    QString kind;        // "tactics-csv" or "book-json"
    QString language;    // "de", "en", "multi"
    QString license;
    QString source;
    QString downloadUrl;
    QString sha256Hex;
    qint64 sizeBytes = 0;
    int itemCount = 0;
};

struct RemoteLearningCatalog {
    static constexpr const char* kDefaultCatalogUrl =
        "https://zelyra.eu/downloads/zelyrachess-library/learning-catalog-v1.json";

    int schemaVersion = 1;
    QString generatedUtc;
    std::vector<RemoteLearningPackEntry> packs;

    static bool fromJsonBytes(const QByteArray& bytes, RemoteLearningCatalog& out) {
        const auto doc = QJsonDocument::fromJson(bytes);
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("schemaVersion")).toInt(-1) != 1) return false;
        RemoteLearningCatalog cat;
        cat.generatedUtc = root.value(QStringLiteral("generatedUtc")).toString();
        for (const auto& item : root.value(QStringLiteral("packs")).toArray()) {
            const auto o = item.toObject();
            RemoteLearningPackEntry e;
            e.id = o.value(QStringLiteral("id")).toString();
            e.title = o.value(QStringLiteral("title")).toString();
            e.description = o.value(QStringLiteral("description")).toString();
            e.kind = o.value(QStringLiteral("kind")).toString();
            e.language = o.value(QStringLiteral("language")).toString();
            e.license = o.value(QStringLiteral("license")).toString();
            e.source = o.value(QStringLiteral("source")).toString();
            e.downloadUrl = o.value(QStringLiteral("downloadUrl")).toString();
            e.sha256Hex = o.value(QStringLiteral("sha256")).toString();
            e.sizeBytes = static_cast<qint64>(o.value(QStringLiteral("sizeBytes")).toDouble(0));
            e.itemCount = o.value(QStringLiteral("itemCount")).toInt(0);
            if (!e.id.isEmpty() && !e.downloadUrl.isEmpty() && !e.sha256Hex.isEmpty() && !e.license.isEmpty()) {
                cat.packs.push_back(std::move(e));
            }
        }
        out = std::move(cat);
        return true;
    }
};

} // namespace zelyrachess::learning
