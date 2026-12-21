#pragma once

#include "core/game/game.h"
#include "core/notation/uci.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace zelyrachess::analysis {

struct PlyDiffEntry {
    std::size_t ply = 0;
    QString leftSan;
    QString rightSan;
    QString leftUci;
    QString rightUci;
    bool identical = true;
};

struct GameComparisonReport {
    bool sameStartPosition = false;
    std::size_t commonPrefixPlies = 0;
    std::optional<std::size_t> firstDivergencePly;
    std::vector<PlyDiffEntry> diffs;
    QStringList mergeableVariationUci; // moves from right starting at divergence
    QStringList mergeableVariationSan;
};

inline GameComparisonReport compareGameHistories(const game::Game& left, const game::Game& right) {
    GameComparisonReport report;
    report.sameStartPosition = (left.initialPosition().toFen() == right.initialPosition().toFen());
    if (!report.sameStartPosition) return report;

    const auto leftMoves = left.allMoves();
    const auto rightMoves = right.allMoves();
    auto leftPos = left.initialPosition();
    auto rightPos = right.initialPosition();

    const std::size_t maxPlies = std::max(leftMoves.size(), rightMoves.size());
    bool diverged = false;
    for (std::size_t i = 0; i < maxPlies; ++i) {
        PlyDiffEntry entry;
        entry.ply = i + 1;
        if (i < leftMoves.size()) {
            entry.leftUci = QString::fromStdString(notation::formatUci(leftPos, leftMoves[i]).value_or(""));
            if (const auto san = left.sanAt(i + 1); san) entry.leftSan = QString::fromStdString(*san);
            else entry.leftSan = entry.leftUci;
            if (const auto next = leftPos.played(leftMoves[i])) leftPos = *next;
        }
        if (i < rightMoves.size()) {
            entry.rightUci = QString::fromStdString(notation::formatUci(rightPos, rightMoves[i]).value_or(""));
            if (const auto san = right.sanAt(i + 1); san) entry.rightSan = QString::fromStdString(*san);
            else entry.rightSan = entry.rightUci;
            if (const auto next = rightPos.played(rightMoves[i])) rightPos = *next;
        }
        entry.identical = (!diverged && !entry.leftUci.isEmpty() && entry.leftUci == entry.rightUci);
        if (entry.identical) {
            ++report.commonPrefixPlies;
        } else {
            if (!diverged) {
                diverged = true;
                report.firstDivergencePly = i + 1;
            }
            if (!entry.rightUci.isEmpty()) {
                report.mergeableVariationUci.push_back(entry.rightUci);
                report.mergeableVariationSan.push_back(entry.rightSan);
            }
        }
        report.diffs.push_back(std::move(entry));
    }
    return report;
}

// 1.4.9: Local reversible change history for variation merges / edits.
struct ChangeHistoryEntry {
    QString description;
    QString recordedUtc;
    game::Game beforeSnapshot;
    game::Game afterSnapshot;
};

class LocalChangeHistory final {
public:
    static constexpr std::size_t kMaxEntries = 64;

    void record(QString description, const game::Game& before, const game::Game& after) {
        if (cursor_ < entries_.size()) {
            entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(cursor_), entries_.end());
        }
        if (entries_.size() >= kMaxEntries) {
            entries_.erase(entries_.begin());
        }
        entries_.push_back(ChangeHistoryEntry{
            std::move(description),
            QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs),
            before,
            after,
        });
        cursor_ = entries_.size();
    }

    [[nodiscard]] bool canUndo() const { return cursor_ > 0; }
    [[nodiscard]] bool canRedo() const { return cursor_ < entries_.size(); }
    [[nodiscard]] std::size_t size() const { return entries_.size(); }

    std::optional<game::Game> undo() {
        if (!canUndo()) return std::nullopt;
        --cursor_;
        return entries_[cursor_].beforeSnapshot;
    }

    std::optional<game::Game> redo() {
        if (!canRedo()) return std::nullopt;
        const auto snapshot = entries_[cursor_].afterSnapshot;
        ++cursor_;
        return snapshot;
    }

    [[nodiscard]] const std::vector<ChangeHistoryEntry>& entries() const { return entries_; }

private:
    std::vector<ChangeHistoryEntry> entries_;
    std::size_t cursor_ = 0;
};

// 1.4.5: Position bookmarks & reusable note templates.
struct PositionBookmark {
    QString fen;
    std::size_t ply = 0;
    QString label;
    QString note;
    QString createdUtc;
};

struct NoteTemplate {
    QString title;
    QString body;
};

class BookmarkAndNoteStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit BookmarkAndNoteStore(QString filePath) : filePath_(std::move(filePath)) {
        ensureDefaultTemplates();
    }

    bool load() {
        bookmarks_.clear();
        templates_.clear();
        QFile file(filePath_);
        if (!file.exists()) {
            ensureDefaultTemplates();
            return true;
        }
        if (!file.open(QIODevice::ReadOnly) || file.size() > 8 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;
        for (const auto& item : root.value(QStringLiteral("bookmarks")).toArray()) {
            const auto obj = item.toObject();
            PositionBookmark bm;
            bm.fen = obj.value(QStringLiteral("fen")).toString();
            bm.ply = static_cast<std::size_t>(std::max(0, obj.value(QStringLiteral("ply")).toInt(0)));
            bm.label = obj.value(QStringLiteral("label")).toString();
            bm.note = obj.value(QStringLiteral("note")).toString();
            bm.createdUtc = obj.value(QStringLiteral("createdUtc")).toString();
            if (!bm.fen.isEmpty() && !bm.label.isEmpty()) bookmarks_.push_back(std::move(bm));
        }
        for (const auto& item : root.value(QStringLiteral("templates")).toArray()) {
            const auto obj = item.toObject();
            NoteTemplate tmpl;
            tmpl.title = obj.value(QStringLiteral("title")).toString();
            tmpl.body = obj.value(QStringLiteral("body")).toString();
            if (!tmpl.title.isEmpty() && !tmpl.body.isEmpty()) templates_.push_back(std::move(tmpl));
        }
        if (templates_.empty()) ensureDefaultTemplates();
        return true;
    }

    bool addBookmark(PositionBookmark bm) {
        if (bm.fen.trimmed().isEmpty() || bm.label.trimmed().isEmpty()) return false;
        if (bm.createdUtc.isEmpty()) bm.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        bookmarks_.push_back(std::move(bm));
        return persist();
    }

    bool removeBookmark(std::size_t index) {
        if (index >= bookmarks_.size()) return false;
        bookmarks_.erase(bookmarks_.begin() + static_cast<std::ptrdiff_t>(index));
        return persist();
    }

    bool addTemplate(NoteTemplate tmpl) {
        if (tmpl.title.trimmed().isEmpty() || tmpl.body.trimmed().isEmpty()) return false;
        templates_.push_back(std::move(tmpl));
        return persist();
    }

    [[nodiscard]] const std::vector<PositionBookmark>& bookmarks() const { return bookmarks_; }
    [[nodiscard]] const std::vector<NoteTemplate>& templates() const { return templates_; }

private:
    void ensureDefaultTemplates() {
        if (!templates_.empty()) return;
        templates_ = {
            {QStringLiteral("Tactical motif"), QStringLiteral("Tactical motif: check forcing captures, checks, and pins.")},
            {QStringLiteral("Opening novelty"), QStringLiteral("Opening deviation: verify against repertoire and database.")},
            {QStringLiteral("Endgame plan"), QStringLiteral("Endgame plan: activate king and create a passed pawn.")},
        };
    }

    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;
        QJsonArray bmArr;
        for (const auto& bm : bookmarks_) {
            bmArr.append(QJsonObject{
                {QStringLiteral("fen"), bm.fen},
                {QStringLiteral("ply"), static_cast<int>(bm.ply)},
                {QStringLiteral("label"), bm.label},
                {QStringLiteral("note"), bm.note},
                {QStringLiteral("createdUtc"), bm.createdUtc},
            });
        }
        QJsonArray tmplArr;
        for (const auto& t : templates_) {
            tmplArr.append(QJsonObject{{QStringLiteral("title"), t.title}, {QStringLiteral("body"), t.body}});
        }
        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("bookmarks"), bmArr},
            {QStringLiteral("templates"), tmplArr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile file(filePath_);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            file.cancelWriting();
            return false;
        }
        return file.commit();
    }

    QString filePath_;
    std::vector<PositionBookmark> bookmarks_;
    std::vector<NoteTemplate> templates_;
};

} // namespace zelyrachess::analysis
