#pragma once
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QVector>
#include <algorithm>
#include <array>
#include <set>

namespace zelyrachess::engine {
struct EngineProfile {
    QString name;
    QString program;
    QStringList arguments;
    bool autoDetected = false;
    bool operator==(const EngineProfile&) const = default;
};

enum class EngineNetwork { None, Optional, Maia };

struct EngineCatalogEntry {
    const char* name;
    const char* binary;
    const char* license;
    const char* projectUrl;
    const char* aptPackage;
    const char* description;
    EngineNetwork network = EngineNetwork::None;
};

inline constexpr std::array engineCatalog{
    EngineCatalogEntry{"Stockfish", "stockfish", "GPL-3.0", "https://github.com/official-stockfish/Stockfish/releases", "stockfish",
        "Classical chess and Chess960. Runs locally on a CPU."},
    EngineCatalogEntry{"Fairy-Stockfish", "fairy-stockfish", "GPL-3.0", "https://github.com/fairy-stockfish/Fairy-Stockfish/releases", "fairy-stockfish",
        "Variant engine for local analysis. ZelyraChess uses the supported chess rules."},
    EngineCatalogEntry{"Ethereal", "ethereal-chess", "GPL-3.0", "https://github.com/AndyGrant/Ethereal", "ethereal-chess",
        "Strong classical UCI chess engine included via Debian APT."},
    EngineCatalogEntry{"GNU Chess", "gnuchess", "GPL-3.0-or-later", "https://www.gnu.org/software/chess/", "gnuchess",
        "Classical chess via its UCI mode. Runs locally on a CPU."},
    EngineCatalogEntry{"Toga II", "toga2", "GPL-2.0-or-later", "https://www.fruitchess.com/", "toga2",
        "Classic tactical UCI engine derived from Fruit, included via Debian APT."},
    EngineCatalogEntry{"Glaurung", "glaurung", "GPL-3.0", "https://github.com/official-stockfish/Stockfish", "glaurung",
        "Historic open-source UCI engine (predecessor of Stockfish), included via Debian APT."},
    EngineCatalogEntry{"Leela Chess Zero", "lc0", "GPL-3.0", "https://github.com/LeelaChessZero/lc0/releases", "",
        "Neural-network chess engine. Requires a compatible network file and a CPU or GPU backend.", EngineNetwork::Optional},
    EngineCatalogEntry{"Maia Chess", "lc0", "GPL-3.0", "https://github.com/CSSLab/maia-chess#how-to-run-maia", "",
        "Human-like play. Use Lc0 0.32 or newer and a Maia network file.", EngineNetwork::Maia},
    EngineCatalogEntry{"Berserk", "berserk", "GPL-3.0", "https://github.com/jhonnold/berserk/releases", "",
        "Select the build for your CPU from the official releases."},
    EngineCatalogEntry{"PlentyChess", "plentychess", "GPL-3.0", "https://github.com/Yoshie2000/PlentyChess/releases", "",
        "Select the build for your CPU from the official releases."},
    EngineCatalogEntry{"RubiChess", "rubichess", "GPL-3.0", "https://github.com/Matthies/RubiChess/releases", "",
        "Select the build for your CPU from the official releases."}
};

struct ResourceLimits {
    int maxThreads = 1;
    int maxHashMb = 256;
    int multiPv = 1;

    [[nodiscard]] static int hardwareThreads() {
        return std::clamp(QThread::idealThreadCount(), 1, 512);
    }

    [[nodiscard]] static ResourceLimits defaults() {
        const int hw = hardwareThreads();
        return {std::max(1, std::min(4, hw)), 256, 1};
    }

    [[nodiscard]] static ResourceLimits load(const QSettings& settings) {
        const auto def = defaults();
        ResourceLimits limits;
        limits.maxThreads = std::clamp(settings.value("engine/limits/max_threads_v1", def.maxThreads).toInt(), 1, hardwareThreads());
        limits.maxHashMb = std::clamp(settings.value("engine/limits/max_hash_mb_v1", def.maxHashMb).toInt(), 1, 16384);
        limits.multiPv = std::clamp(settings.value("engine/limits/multipv_v1", def.multiPv).toInt(), 1, 8);
        return limits;
    }

    void save(QSettings& settings) const {
        settings.setValue("engine/limits/max_threads_v1", std::clamp(maxThreads, 1, hardwareThreads()));
        settings.setValue("engine/limits/max_hash_mb_v1", std::clamp(maxHashMb, 1, 16384));
        settings.setValue("engine/limits/multipv_v1", std::clamp(multiPv, 1, 8));
    }
};

inline QVector<EngineProfile> detectInstalledEngines(const QStringList& extraSearchPaths = {}) {
    struct Candidate { const char* displayName; const char* binary; QStringList args; };
    const QVector<Candidate> candidates = {
        {"Stockfish", "stockfish", {}},
        {"Fairy-Stockfish", "fairy-stockfish", {}},
        {"Ethereal", "ethereal-chess", {}},
        {"Ethereal", "ethereal", {}},
        {"GNU Chess (UCI)", "gnuchess", {QStringLiteral("--uci")}},
        {"Toga II", "toga2", {}},
        {"Glaurung", "glaurung", {}},
        {"Leela Chess Zero", "lc0", {}},
        {"Berserk", "berserk", {}},
        {"PlentyChess", "plentychess", {}},
        {"Koivisto", "koivisto", {}},
        {"RubiChess", "rubichess", {}},
        {"Weiss", "weiss", {}},
        {"Fruit", "fruit", {}},
    };
    QStringList searchPaths = extraSearchPaths;
    const QString envPath = qEnvironmentVariable("PATH");
    if (!envPath.isEmpty()) searchPaths.append(envPath.split(QDir::listSeparator(), Qt::SkipEmptyParts));
    for (const auto* dir : {"/usr/games", "/usr/local/games", "/usr/bin", "/usr/local/bin"}) {
        if (!searchPaths.contains(QString::fromLatin1(dir))) searchPaths.append(QString::fromLatin1(dir));
    }

    QVector<EngineProfile> detected;
    std::set<QString> seenCanonical;
    for (const auto& candidate : candidates) {
        const QString found = QStandardPaths::findExecutable(QString::fromLatin1(candidate.binary), searchPaths);
        if (found.isEmpty()) continue;
        const QFileInfo info(found);
        const QString canonical = info.canonicalFilePath().isEmpty() ? info.absoluteFilePath() : info.canonicalFilePath();
        if (!seenCanonical.insert(canonical).second) continue;
        detected.push_back({QString::fromLatin1(candidate.displayName), canonical, candidate.args, true});
    }
    return detected;
}

inline QVector<EngineProfile> loadSavedProfiles(const QSettings& settings) {
    QVector<EngineProfile> profiles;
    const int count = std::clamp(settings.value("engine/profiles_v1/count", 0).toInt(), 0, 64);
    for (int i = 0; i < count; ++i) {
        const QString prefix = QStringLiteral("engine/profiles_v1/%1/").arg(i);
        const QString name = settings.value(prefix + "name").toString().trimmed();
        const QString program = settings.value(prefix + "program").toString().trimmed();
        auto args = settings.value(prefix + "arguments").toStringList();
        if (name.isEmpty() || name.size() > 128 || program.isEmpty() || program.size() > 4096 || args.size() > 64) continue;
        bool validArgs = true;
        for (const auto& arg : args) if (arg.size() > 4096 || arg.contains(QChar::Null)) { validArgs = false; break; }
        if (!validArgs) continue;
        profiles.push_back({name, program, args, false});
    }
    return profiles;
}

inline void saveProfiles(QSettings& settings, const QVector<EngineProfile>& profiles) {
    settings.remove("engine/profiles_v1");
    const int count = std::min<int>(static_cast<int>(profiles.size()), 64);
    settings.setValue("engine/profiles_v1/count", count);
    for (int i = 0; i < count; ++i) {
        const QString prefix = QStringLiteral("engine/profiles_v1/%1/").arg(i);
        settings.setValue(prefix + "name", profiles[i].name.left(128));
        settings.setValue(prefix + "program", profiles[i].program.left(4096));
        QStringList args;
        for (const auto& arg : profiles[i].arguments.mid(0,64)) args.push_back(arg.left(4096));
        settings.setValue(prefix + "arguments", args);
    }
}
}
