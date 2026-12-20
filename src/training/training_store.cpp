#include "training/training_store.h"

#include "core/notation/uci.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>

#include <algorithm>
#include <set>

namespace zelyrachess::training {
namespace {
constexpr qint64 maxFile = 4 * 1024 * 1024;
constexpr std::size_t maxHistory = 8192;
constexpr qint64 maxTimestamp = 4102444800;

QJsonObject encodeExercise(const Exercise& e) {
    QJsonArray moves;
    for (const auto& m : e.answers)
        if (const auto text = notation::formatUci(e.position, m)) moves.append(QString::fromStdString(*text));
    return {{"id", QString::fromStdString(e.id)}, {"topic", static_cast<int>(e.topic)},
            {"phase", static_cast<int>(e.phase)}, {"difficulty", static_cast<int>(e.difficulty)},
            {"fen", QString::fromStdString(e.position.toFen())}, {"moves", moves},
            {"mate", static_cast<int>(e.mateMoves)}, {"title", QString::fromStdString(e.title)},
            {"source", QString::fromStdString(e.source)}};
}

std::optional<Exercise> decodeExercise(const QJsonObject& j) {
    const auto position = chess::Position::fromValidatedFen(j.value("fen").toString().toStdString());
    const auto topic = j.value("topic").toInt(-1);
    const auto phase = j.value("phase").toInt(-1);
    const auto difficulty = j.value("difficulty").toInt(-1);
    const auto mate = j.value("mate").toInt(-1);
    const auto moves = j.value("moves");
    if (!position || topic < 0 || topic > static_cast<int>(Topic::Review) || phase < 0 || phase > 2
        || difficulty < 1 || difficulty > 5 || mate < 0 || mate > 2 || !moves.isArray()
        || moves.toArray().size() > 64) return std::nullopt;
    Exercise e{j.value("id").toString().toStdString(), static_cast<Topic>(topic), static_cast<Phase>(phase),
               static_cast<unsigned>(difficulty), *position, {}, static_cast<unsigned>(mate),
               j.value("title").toString().toStdString(), j.value("source").toString().toStdString()};
    for (const auto token : moves.toArray()) {
        const auto move = notation::parseUci(*position, token.toString().toStdString());
        if (!move) return std::nullopt;
        e.answers.push_back(*move);
    }
    if (!validExercise(e) || e.id != exerciseId(e)) return std::nullopt;
    return e;
}

bool validAttempt(const Attempt& a) {
    return !a.exerciseId.empty() && a.exerciseId.size() <= 80
        && a.topic >= Topic::Tactics && a.topic <= Topic::Practice
        && a.phase >= Phase::Opening && a.phase <= Phase::Endgame
        && a.completedUtc > 0 && a.completedUtc <= maxTimestamp && a.durationMs <= 3600000;
}

bool validProfile(const Profile& profile) {
    if (profile.name.trimmed().isEmpty() || profile.name.size() > 80 || profile.dailyGoal < 1
        || profile.dailyGoal > 50 || profile.targetSeconds < 5 || profile.targetSeconds > 600
        || profile.library.size() > trainingLibraryLimit || profile.history.size() > maxHistory) return false;
    std::set<std::string> ids;
    for (const auto& e : profile.library)
        if (!validExercise(e) || e.id != exerciseId(e) || !ids.insert(e.id).second) return false;
    return std::ranges::all_of(profile.history, validAttempt);
}
} // namespace

std::string exerciseId(const Exercise& e) {
    auto root = encodeExercise(e);
    root.remove(QStringLiteral("id"));
    root.remove(QStringLiteral("source"));
    QStringList moves;
    for (const auto& move : root.value("moves").toArray()) moves.push_back(move.toString());
    moves.sort();
    root.insert(QStringLiteral("moves"), QJsonArray::fromStringList(moves));
    return QCryptographicHash::hash(QJsonDocument(root).toJson(QJsonDocument::Compact),
                                    QCryptographicHash::Sha256).toHex().toStdString();
}

std::expected<Profile, QString> loadProfile(const QString& path) {
    QFile f(path);
    if (!f.exists()) return Profile{.name = QStringLiteral("Local player"), .library = {}, .history = {}};
    if (!f.open(QIODevice::ReadOnly)) return std::unexpected(f.errorString());
    const auto data = f.read(maxFile + 1);
    if (!f.atEnd() || data.size() > maxFile) return std::unexpected(QStringLiteral("Training file exceeds 4 MiB"));
    const auto root = QJsonDocument::fromJson(data).object();
    const auto revision = root.value("revision").toInt(-1);
    const auto library = root.value("library");
    const auto history = root.value("history");
    if (root.value("version").toInt() != 1 || revision < 1 || !library.isArray() || !history.isArray()
        || library.toArray().size() > static_cast<qsizetype>(trainingLibraryLimit)
        || history.toArray().size() > static_cast<qsizetype>(maxHistory))
        return std::unexpected(QStringLiteral("Unsupported or damaged training profile"));
    Profile profile;
    profile.name = root.value("name").toString();
    profile.dailyGoal = static_cast<unsigned>(root.value("goal").toInt(-1));
    profile.targetSeconds = static_cast<unsigned>(root.value("seconds").toInt(-1));
    profile.revision = static_cast<unsigned>(revision);
    for (const auto entry : library.toArray()) {
        auto exercise = decodeExercise(entry.toObject());
        if (!exercise) return std::unexpected(QStringLiteral("Invalid exercise in training profile"));
        profile.library.push_back(std::move(*exercise));
    }
    for (const auto entry : history.toArray()) {
        const auto o = entry.toObject();
        if (!o.value("correct").isBool() || !o.value("hint").isBool() || !o.value("overtime").isBool())
            return std::unexpected(QStringLiteral("Invalid training profile values"));
        profile.history.push_back({o.value("id").toString().toStdString(),
            static_cast<Topic>(o.value("topic").toInt(-1)), static_cast<Phase>(o.value("phase").toInt(-1)),
            o.value("correct").toBool(), o.value("hint").toBool(), o.value("overtime").toBool(),
            o.value("utc").toInteger(-1), static_cast<unsigned>(o.value("ms").toInt(-1))});
    }
    if (!validProfile(profile)) return std::unexpected(QStringLiteral("Invalid training profile values"));
    return profile;
}

std::expected<Profile, QString> saveProfile(const QString& path, Profile profile) {
    if (profile.history.size() > maxHistory)
        profile.history.erase(profile.history.begin(), profile.history.end() - maxHistory);
    if (!validProfile(profile) || profile.revision >= 10000000)
        return std::unexpected(QStringLiteral("Invalid training profile"));
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return std::unexpected(QStringLiteral("Cannot create training directory"));
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) return std::unexpected(QStringLiteral("Training profile is locked"));
    const auto current = loadProfile(path);
    if (!current) return std::unexpected(current.error());
    if (current->revision != profile.revision)
        return std::unexpected(QStringLiteral("Training profile changed in another window"));
    QJsonArray library, history;
    for (const auto& entry : profile.library) library.append(encodeExercise(entry));
    for (const auto& a : profile.history)
        history.append(QJsonObject{{"id", QString::fromStdString(a.exerciseId)}, {"topic", static_cast<int>(a.topic)},
            {"phase", static_cast<int>(a.phase)}, {"correct", a.correct}, {"hint", a.usedHint}, {"overtime", a.overtime},
            {"utc", static_cast<qint64>(a.completedUtc)}, {"ms", static_cast<int>(a.durationMs)}});
    ++profile.revision;
    const auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"revision", static_cast<int>(profile.revision)},
        {"name", profile.name}, {"goal", static_cast<int>(profile.dailyGoal)},
        {"seconds", static_cast<int>(profile.targetSeconds)}, {"library", library}, {"history", history}})
        .toJson(QJsonDocument::Compact);
    if (bytes.size() > maxFile) return std::unexpected(QStringLiteral("Training file exceeds 4 MiB"));
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly) || !f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)
        || f.write(bytes) != bytes.size() || !f.commit()) return std::unexpected(f.errorString());
    return profile;
}

std::expected<notation::PgnGame, QString> loadTrainingPgn(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return std::unexpected(f.errorString());
    auto data = f.read(1024 * 1024 + 1);
    if (!f.atEnd() || data.size() > 1024 * 1024) return std::unexpected(QStringLiteral("PGN exceeds 1 MiB"));
    if (data.startsWith("\xef\xbb\xbf")) data.remove(0, 3);
    auto parsed = notation::parsePgn({data.constData(), static_cast<std::size_t>(data.size())});
    if (!parsed) return std::unexpected(QString::fromStdString(parsed.error->message));
    if (parsed.game->initialPosition.isChess960())
        return std::unexpected(QStringLiteral("This training workflow uses standard chess only"));
    return std::move(*parsed.game);
}

} // namespace zelyrachess::training
