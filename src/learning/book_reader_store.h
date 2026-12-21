#pragma once

#include "learning/book_library.h"
#include "learning/learning_model.h"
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
#include <map>
#include <optional>
#include <vector>

namespace zelyrachess::learning {

// 1.5.1.2, 1.5.1.3 & 1.5.1.7: Separate persistence for book bookmarks, private learner notes,
// reading progress, font scale, full-text search, and explicit transfer of chapter positions to training.

struct BookAnnotation {
    QString bookId;
    QString chapterId;
    bool bookmarked = false;
    QString privateNote;
    QString updatedUtc;
};

struct BookReadingProgress {
    QString bookId;
    int lastChapterIndex = 0;
    QStringList visitedChapterIds;
    int fontPointSize = 13;
    QString lastOpenedUtc;

    [[nodiscard]] int completionPercent(std::size_t totalChapters) const {
        if (totalChapters == 0) return 0;
        const int pct = static_cast<int>(
            (static_cast<double>(visitedChapterIds.size()) / static_cast<double>(totalChapters)) * 100.0 + 0.5);
        return std::clamp(pct, 0, 100);
    }
};

struct BookSearchHit {
    QString bookId;
    QString bookTitle;
    std::size_t chapterIndex = 0;
    QString chapterId;
    QString chapterTitle;
    QString snippet;
};

class BookReaderStore final {
public:
    static constexpr int kFormatVersion = 1;

    explicit BookReaderStore(QString filePath) : filePath_(std::move(filePath)) {}

    bool load() {
        annotations_.clear();
        progress_.clear();
        adoptedTrainingExercises_.clear();
        QFile file(filePath_);
        if (!file.exists()) return true;
        if (!file.open(QIODevice::ReadOnly) || file.size() > 16 * 1024 * 1024) return false;
        const auto doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        if (root.value(QStringLiteral("version")).toInt(-1) != kFormatVersion) return false;

        for (const auto& item : root.value(QStringLiteral("annotations")).toArray()) {
            const auto obj = item.toObject();
            BookAnnotation a;
            a.bookId = obj.value(QStringLiteral("bookId")).toString();
            a.chapterId = obj.value(QStringLiteral("chapterId")).toString();
            a.bookmarked = obj.value(QStringLiteral("bookmarked")).toBool(false);
            a.privateNote = obj.value(QStringLiteral("privateNote")).toString();
            a.updatedUtc = obj.value(QStringLiteral("updatedUtc")).toString();
            if (!a.bookId.isEmpty() && !a.chapterId.isEmpty()) {
                annotations_[std::pair<QString, QString>{a.bookId, a.chapterId}] = std::move(a);
            }
        }
        for (const auto& item : root.value(QStringLiteral("progress")).toArray()) {
            const auto obj = item.toObject();
            BookReadingProgress p;
            p.bookId = obj.value(QStringLiteral("bookId")).toString();
            p.lastChapterIndex = std::max(0, obj.value(QStringLiteral("lastChapterIndex")).toInt(0));
            for (const auto& c : obj.value(QStringLiteral("visitedChapterIds")).toArray()) {
                if (c.isString()) p.visitedChapterIds.push_back(c.toString());
            }
            p.fontPointSize = std::clamp(obj.value(QStringLiteral("fontPointSize")).toInt(13), 9, 28);
            p.lastOpenedUtc = obj.value(QStringLiteral("lastOpenedUtc")).toString();
            if (!p.bookId.isEmpty()) progress_[p.bookId] = std::move(p);
        }
        for (const auto& item : root.value(QStringLiteral("adoptedTraining")).toArray()) {
            LearningExercise ex;
            if (item.isObject() && LearningExercise::fromJson(item.toObject(), ex)) {
                adoptedTrainingExercises_.push_back(std::move(ex));
            }
        }
        return true;
    }

    // Stored strictly separate from source book files
    bool saveAnnotation(const QString& bookId, const QString& chapterId, bool bookmarked, const QString& privateNote) {
        if (bookId.trimmed().isEmpty() || chapterId.trimmed().isEmpty()) return false;
        const auto key = std::pair<QString, QString>{bookId, chapterId};
        if (!bookmarked && privateNote.trimmed().isEmpty()) {
            annotations_.erase(key);
        } else {
            BookAnnotation a;
            a.bookId = bookId;
            a.chapterId = chapterId;
            a.bookmarked = bookmarked;
            a.privateNote = privateNote;
            a.updatedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
            annotations_[key] = std::move(a);
        }
        return persist();
    }

    [[nodiscard]] std::optional<BookAnnotation> lookupAnnotation(const QString& bookId, const QString& chapterId) const {
        const auto it = annotations_.find(std::pair<QString, QString>{bookId, chapterId});
        return it == annotations_.end() ? std::nullopt : std::optional<BookAnnotation>(it->second);
    }

    [[nodiscard]] std::vector<BookAnnotation> bookmarksFor(const QString& bookId) const {
        std::vector<BookAnnotation> out;
        for (const auto& [k, a] : annotations_) {
            if (k.first == bookId && a.bookmarked) out.push_back(a);
        }
        return out;
    }

    bool updateReadingProgress(const QString& bookId, int chapterIndex, const QString& chapterId, int fontPointSize = -1) {
        if (bookId.trimmed().isEmpty()) return false;
        auto& p = progress_[bookId];
        p.bookId = bookId;
        p.lastChapterIndex = std::max(0, chapterIndex);
        if (!chapterId.isEmpty() && !p.visitedChapterIds.contains(chapterId)) {
            p.visitedChapterIds.push_back(chapterId);
        }
        if (fontPointSize >= 9 && fontPointSize <= 28) {
            p.fontPointSize = fontPointSize;
        }
        p.lastOpenedUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        return persist();
    }

    [[nodiscard]] BookReadingProgress readingProgress(const QString& bookId) const {
        const auto it = progress_.find(bookId);
        if (it != progress_.end()) return it->second;
        BookReadingProgress def;
        def.bookId = bookId;
        return def;
    }

    // 1.5.1.3: Explicit adoption of a book chapter position into personal training exercises
    bool adoptPositionToTraining(
        const BookMetadata& meta,
        const QString& chapterTitle,
        const QString& fen,
        const QString& expectedMoveUci,
        QString* errorOut = nullptr) {
        const auto pos = chess::Position::fromFen(fen.toStdString());
        if (!pos) {
            if (errorOut) *errorOut = QStringLiteral("Invalid FEN.");
            return false;
        }
        QString chosenUci = expectedMoveUci.trimmed();
        if (chosenUci.isEmpty()) {
            const auto legal = pos->legalMoves();
            if (legal.empty()) {
                if (errorOut) *errorOut = QStringLiteral("Position has no legal moves.");
                return false;
            }
            const auto uciOpt = notation::formatUci(*pos, legal.front());
            if (!uciOpt) {
                if (errorOut) *errorOut = QStringLiteral("Could not format legal move as UCI.");
                return false;
            }
            chosenUci = QString::fromStdString(*uciOpt);
        }
        LearningExercise ex;
        ex.id = QStringLiteral("book-%1-%2").arg(meta.id).arg(adoptedTrainingExercises_.size() + 1);
        ex.title = QStringLiteral("%1 — %2").arg(meta.title, chapterTitle);
        ex.objective = QStringLiteral("Adopted from book chapter: %1").arg(chapterTitle);
        ex.fen = QString::fromStdString(pos->toFen());
        ex.acceptedMovesUci = {chosenUci};
        ex.exerciseKind = QStringLiteral("move");
        ex.topic = QStringLiteral("book-study");
        ex.difficulty = 2;
        ex.explanation = QStringLiteral("Adopted from %1 (%2).").arg(meta.title, chapterTitle);
        ex.source = meta.source.isEmpty() ? QStringLiteral("Local book: %1").arg(meta.title) : meta.source;
        ex.license = meta.licenseName.isEmpty() ? QStringLiteral("Personal local copy") : meta.licenseName;
        ex.language = meta.language.isEmpty() ? QStringLiteral("de") : meta.language;
        ex.dataVersion = meta.version.isEmpty() ? QStringLiteral("1.0.0") : meta.version;
        if (!ex.validateAgainstCore(errorOut)) return false;
        adoptedTrainingExercises_.push_back(std::move(ex));
        return persist();
    }

    [[nodiscard]] const std::vector<LearningExercise>& adoptedTrainingExercises() const {
        return adoptedTrainingExercises_;
    }

    // 1.5.1.2: Full-text search across chapters of a book
    static std::vector<BookSearchHit> searchFullText(const BookDocument& doc, const QString& query) {
        std::vector<BookSearchHit> hits;
        const auto needle = query.trimmed();
        if (needle.isEmpty()) return hits;
        for (std::size_t i = 0; i < doc.chapters.size(); ++i) {
            const auto& ch = doc.chapters[i];
            const int titlePos = ch.title.indexOf(needle, 0, Qt::CaseInsensitive);
            const int bodyPos = ch.contentText.indexOf(needle, 0, Qt::CaseInsensitive);
            if (titlePos >= 0 || bodyPos >= 0) {
                QString snippet;
                if (bodyPos >= 0) {
                    const int start = std::max(0, bodyPos - 40);
                    snippet = ch.contentText.mid(start, 140).simplified();
                } else {
                    snippet = ch.title;
                }
                hits.push_back(BookSearchHit{doc.metadata.id, doc.metadata.title, i, ch.id, ch.title, snippet});
            }
        }
        return hits;
    }

private:
    bool persist() const {
        if (filePath_.isEmpty()) return false;
        const auto dir = QFileInfo(filePath_).absolutePath();
        if (!QDir().mkpath(dir)) return false;

        QJsonArray annArr;
        for (const auto& [k, a] : annotations_) {
            annArr.append(QJsonObject{
                {QStringLiteral("bookId"), a.bookId},
                {QStringLiteral("chapterId"), a.chapterId},
                {QStringLiteral("bookmarked"), a.bookmarked},
                {QStringLiteral("privateNote"), a.privateNote},
                {QStringLiteral("updatedUtc"), a.updatedUtc},
            });
        }
        QJsonArray progArr;
        for (const auto& [k, p] : progress_) {
            QJsonArray vis;
            for (const auto& c : p.visitedChapterIds) vis.append(c);
            progArr.append(QJsonObject{
                {QStringLiteral("bookId"), p.bookId},
                {QStringLiteral("lastChapterIndex"), p.lastChapterIndex},
                {QStringLiteral("visitedChapterIds"), vis},
                {QStringLiteral("fontPointSize"), p.fontPointSize},
                {QStringLiteral("lastOpenedUtc"), p.lastOpenedUtc},
            });
        }
        QJsonArray trainArr;
        for (const auto& ex : adoptedTrainingExercises_) trainArr.append(ex.toJson());

        const auto bytes = QJsonDocument(QJsonObject{
            {QStringLiteral("version"), kFormatVersion},
            {QStringLiteral("annotations"), annArr},
            {QStringLiteral("progress"), progArr},
            {QStringLiteral("adoptedTraining"), trainArr},
        }).toJson(QJsonDocument::Compact);
        QSaveFile f(filePath_);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
            f.cancelWriting();
            return false;
        }
        return f.commit();
    }

    QString filePath_;
    std::map<std::pair<QString, QString>, BookAnnotation> annotations_;
    std::map<QString, BookReadingProgress> progress_;
    std::vector<LearningExercise> adoptedTrainingExercises_;
};

} // namespace zelyrachess::learning
