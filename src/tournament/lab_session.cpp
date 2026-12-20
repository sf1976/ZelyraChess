#include "tournament/lab_session.h"

#include "core/notation/pgn.h"
#include "core/notation/uci.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

#include <algorithm>
#include <map>
#include <utility>

namespace zelyrachess::tournament {
namespace {
constexpr unsigned maxOpenings = 512;
constexpr unsigned maxOpeningPlies = 80;
constexpr unsigned maxRecordPgnBytes = 32 * 1024;
constexpr unsigned maxRecords = 20000;
constexpr auto initialFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

QString utf8(std::string_view text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

int number(const QJsonObject& j, const char* name) {
    return j.value(QLatin1String(name)).toInt(-1);
}

bool cleanLine(const QString& text, int limit) {
    return !text.trimmed().isEmpty() && text.size() <= limit
        && std::ranges::none_of(text, [](QChar c) { return c.category() == QChar::Other_Control; });
}

QString resultText(Result result) {
    if (result == Result::WhiteWin) return QStringLiteral("1-0");
    if (result == Result::BlackWin) return QStringLiteral("0-1");
    return QStringLiteral("1/2-1/2");
}

bool validRecord(const LabRecord& record) {
    if (record.result != Result::WhiteWin && record.result != Result::Draw && record.result != Result::BlackWin)
        return false;
    if (record.pgn.size() > maxRecordPgnBytes
        || !cleanLine(record.whiteVersion, 512) || !cleanLine(record.blackVersion, 512)
        || !cleanLine(record.termination, 384)) return false;
    if (record.pgn.isEmpty()) {
        // Results before the first legal ply belong in CSV and standings only.
        return record.termination.startsWith(QStringLiteral("Engine forfeit:"))
            || record.termination == QStringLiteral("Flag fall")
            || record.termination == QStringLiteral("Chess rules");
    }
    const auto parsed = notation::parsePgn({record.pgn.constData(), static_cast<std::size_t>(record.pgn.size())});
    if (!parsed || utf8(parsed.game->result) != resultText(record.result)) return false;
    const auto id = std::ranges::find(parsed.game->tags, "ZelyraGameId", &notation::PgnTag::name);
    return id != parsed.game->tags.end() && id->value == std::to_string(static_cast<unsigned>(record.id));
}

QJsonArray strings(const QStringList& list) {
    QJsonArray array;
    for (const auto& entry : list) array.append(entry);
    return array;
}

std::optional<QStringList> readStrings(const QJsonValue& value, qsizetype limit) {
    if (!value.isArray() || value.toArray().size() > limit) return std::nullopt;
    QStringList list;
    for (const auto entry : value.toArray()) {
        if (!entry.isString()) return std::nullopt;
        list.push_back(entry.toString());
    }
    return list;
}

QJsonObject encode(const LabSettings& s) {
    QJsonArray engines, openings;
    for (const auto& e : s.engines)
        engines.append(QJsonObject{{"label", e.label}, {"program", e.program},
                                  {"args", strings(e.arguments)}, {"protocol", static_cast<int>(e.protocol)}});
    for (const auto& o : s.openings) {
        QJsonArray moves;
        for (const auto& move : o.moves) moves.append(utf8(move));
        openings.append(QJsonObject{{"fen", utf8(o.fen)}, {"moves", moves}});
    }
    return {{"title", s.title}, {"engines", engines}, {"openings", openings},
        {"format", static_cast<int>(s.plan.format)}, {"anchor", static_cast<int>(s.plan.gauntletAnchor.value_or(ParticipantId{}))},
        {"returnGames", s.plan.returnGames}, {"cycles", static_cast<int>(s.plan.cycles)},
        {"swissRounds", static_cast<int>(s.plan.swissRounds)}, {"parallel", static_cast<int>(s.parallelGames)},
        {"cpu", static_cast<int>(s.cpuBudget)}, {"memory", static_cast<int>(s.memoryBudgetMiB)},
        {"perEngine", static_cast<int>(s.memoryPerEngineMiB)}, {"depth", static_cast<int>(s.depth)},
        {"initialMs", static_cast<int>(s.initialMs)}, {"incrementMs", static_cast<int>(s.incrementMs)},
        {"timeout", static_cast<int>(s.moveTimeoutMs)}, {"maxPlies", static_cast<int>(s.maxPlies)},
        {"drawWindow", static_cast<int>(s.drawWindow)}, {"drawCp", static_cast<int>(s.drawMaxCp)},
        {"winWindow", static_cast<int>(s.winWindow)}, {"winCp", static_cast<int>(s.winMinCp)},
        {"failure", static_cast<int>(s.failures)}};
}

std::expected<LabSettings, QString> decode(const QJsonObject& j) {
    const auto failure = [] { return std::unexpected(QStringLiteral("Invalid tournament settings")); };
    LabSettings s;
    s.title = j.value("title").toString();
    const auto engines = j.value("engines").toArray();
    const auto openings = j.value("openings").toArray();
    if (!j.value("engines").isArray() || engines.size() > 64
        || !j.value("openings").isArray() || openings.size() > maxOpenings
        || !j.value("returnGames").isBool()) return failure();
    for (const auto entry : engines) {
        const auto e = entry.toObject();
        auto args = readStrings(e.value("args"), 16);
        const int protocol = number(e, "protocol");
        if (!args || protocol < 0 || protocol > 1) return failure();
        s.engines.push_back({e.value("label").toString(), e.value("program").toString(), *args,
                             static_cast<Protocol>(protocol)});
    }
    for (const auto entry : openings) {
        const auto o = entry.toObject();
        auto moves = readStrings(o.value("moves"), maxOpeningPlies);
        if (!moves) return failure();
        Opening opening{o.value("fen").toString().toStdString(), {}};
        for (const auto& move : *moves) opening.moves.push_back(move.toStdString());
        s.openings.push_back(std::move(opening));
    }
    const int format = number(j, "format");
    const int anchor = number(j, "anchor");
    const int policy = number(j, "failure");
    if (format < 0 || format > 3 || anchor < 0 || anchor > engines.size()
        || policy < 0 || policy > 2) return failure();
    s.plan.format = static_cast<Format>(format);
    if (anchor) s.plan.gauntletAnchor = ParticipantId{static_cast<unsigned>(anchor)};
    s.failures = static_cast<FailurePolicy>(policy);
    s.plan.returnGames = j.value("returnGames").toBool();
    for (const auto& [key, target] : {
             std::pair{"cycles", &s.plan.cycles}, {"swissRounds", &s.plan.swissRounds},
             {"parallel", &s.parallelGames}, {"cpu", &s.cpuBudget},
             {"memory", &s.memoryBudgetMiB}, {"perEngine", &s.memoryPerEngineMiB},
             {"depth", &s.depth}, {"initialMs", &s.initialMs}, {"incrementMs", &s.incrementMs},
             {"timeout", &s.moveTimeoutMs}, {"maxPlies", &s.maxPlies},
             {"drawWindow", &s.drawWindow}, {"drawCp", &s.drawMaxCp},
             {"winWindow", &s.winWindow}, {"winCp", &s.winMinCp}}) {
        const int value = number(j, key);
        if (value < 0) return failure();
        *target = static_cast<unsigned>(value);
    }
    return s;
}

std::expected<void, QString> atomicWrite(const QString& path, const QByteArray& data) {
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)
        || file.write(data) != data.size() || !file.commit()) return std::unexpected(file.errorString());
    return {};
}

QByteArray csvCell(QString value) {
    const auto text = value.trimmed();
    if (!text.isEmpty() && QStringLiteral("=+-@").contains(text.front())) value.prepend(QChar('\''));
    value.replace('"', QStringLiteral("\"\""));
    return "\"" + value.toUtf8() + "\"";
}

bool headerLine(const QByteArray& line) {
    return line.startsWith('[') && line.endsWith(']');
}

std::expected<Opening, QString> pgnOpening(const QByteArray& text, unsigned limit) {
    const auto parsed = notation::parsePgn({text.constData(), static_cast<std::size_t>(text.size())});
    if (!parsed || parsed.game->initialPosition.isChess960())
        return std::unexpected(QStringLiteral("Invalid or non-standard PGN opening"));
    auto position = parsed.game->initialPosition;
    Opening opening{position.toFen(), {}};
    for (const auto& ply : parsed.game->mainline.plies) {
        if (opening.moves.size() == limit) break;
        const auto move = notation::formatUci(position, ply.move);
        const auto next = position.played(ply.move);
        if (!move || !next) return std::unexpected(QStringLiteral("Invalid PGN opening move"));
        position = *next;
        opening.moves.push_back(*move);
    }
    return opening;
}
} // namespace

QString planErrorText(PlanError error) {
    switch (error) {
    case PlanError::InvalidParticipants: return QStringLiteral("Invalid participants");
    case PlanError::InvalidOptions: return QStringLiteral("Invalid pairing settings");
    case PlanError::UnknownGame: return QStringLiteral("Unknown game");
    case PlanError::InvalidResult: return QStringLiteral("Invalid result");
    case PlanError::ResultAlreadyRecorded: return QStringLiteral("Result is already recorded");
    case PlanError::RoundIncomplete: return QStringLiteral("Round is incomplete");
    case PlanError::NoSwissPairing: return QStringLiteral("No Swiss pairing without a repeated opponent or bye");
    case PlanError::SwissSearchLimit: return QStringLiteral("Swiss pairing search budget reached");
    case PlanError::NoMoreRounds: return QStringLiteral("No more rounds");
    }
    return QStringLiteral("Unknown pairing error");
}

LabSession::LabSession(LabSettings settings, TournamentPlan plan)
    : config_(std::move(settings)), plan_(std::move(plan)) {}

std::expected<LabSession, QString> LabSession::create(LabSettings s) {
    if (!cleanLine(s.title, 120) || s.engines.size() < 2 || s.engines.size() > 64)
        return std::unexpected(QStringLiteral("A title and 2–64 engines are required"));
    s.plan.participants.clear();
    QSet<QString> labels;
    for (const auto& e : s.engines) {
        if (!cleanLine(e.label, 120) || labels.contains(e.label) || !cleanLine(e.program, 4096)
            || !QFileInfo(e.program).isAbsolute()
            || e.arguments.size() > 16
            || std::ranges::any_of(e.arguments, [](const auto& a) { return !cleanLine(a, 1024); })
            || (e.protocol != Protocol::Uci && e.protocol != Protocol::Cecp))
            return std::unexpected(QStringLiteral("Invalid engine profile or duplicate label"));
        labels.insert(e.label);
        s.plan.participants.push_back(ParticipantId{static_cast<unsigned>(s.plan.participants.size() + 1)});
    }
    if (s.parallelGames < 1 || s.parallelGames > 16 || s.cpuBudget < 2 || s.cpuBudget > 512
        || s.parallelGames > s.cpuBudget / 2 || s.memoryPerEngineMiB < 128 || s.memoryPerEngineMiB > 16384
        || s.memoryBudgetMiB > 262144 || s.parallelGames > s.memoryBudgetMiB / (2 * s.memoryPerEngineMiB)
        || s.depth < 1 || s.depth > 64 || s.moveTimeoutMs < 250 || s.moveTimeoutMs > 300000
        || s.initialMs > 3600000 || s.incrementMs > 60000 || (s.initialMs == 0 && s.incrementMs != 0)
        || s.initialMs % 1000 != 0 || s.incrementMs % 1000 != 0
        || s.maxPlies < 2 || s.maxPlies > 1500 || s.drawWindow > 80 || s.winWindow > 80
        || s.drawMaxCp > 500 || s.winMinCp < 100 || s.winMinCp > 5000
        || (s.drawWindow && s.winWindow && s.drawMaxCp >= s.winMinCp)
        || (s.failures != FailurePolicy::Pause && s.failures != FailurePolicy::RetryOnce
            && s.failures != FailurePolicy::Forfeit))
        return std::unexpected(QStringLiteral("Invalid search limits, adjudication or overbooked resource budget"));
    if (s.openings.size() > maxOpenings)
        return std::unexpected(QStringLiteral("Too many openings"));
    for (const auto& opening : s.openings)
        if (!openingGame(opening)) return std::unexpected(QStringLiteral("Invalid opening"));
    auto plan = TournamentPlan::create(s.plan);
    if (!plan) return std::unexpected(planErrorText(plan.error()));
    return LabSession(std::move(s), std::move(*plan));
}

std::expected<void, QString> LabSession::save(const QString& path) const {
    QJsonArray history;
    for (const auto& record : records_) {
        history.append(QJsonObject{{"id", static_cast<int>(record.id)}, {"result", static_cast<int>(record.result)},
                                   {"white", record.whiteVersion}, {"black", record.blackVersion}, {"termination", record.termination},
                                   {"pgn", QString::fromUtf8(record.pgn)}});
    }
    const auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"settings", encode(config_)}, {"history", history}})
        .toJson(QJsonDocument::Compact);
    if (bytes.size() > maxFileBytes) return std::unexpected(QStringLiteral("Tournament snapshot exceeds 64 MiB"));
    return atomicWrite(path, bytes);
}

std::expected<LabSession, QString> LabSession::load(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return std::unexpected(file.errorString());
    const auto bytes = file.read(maxFileBytes + 1);
    if (bytes.size() > maxFileBytes || !file.atEnd())
        return std::unexpected(QStringLiteral("Tournament snapshot exceeds 64 MiB"));
    const auto root = QJsonDocument::fromJson(bytes).object();
    const auto history = root.value("history");
    if (number(root, "version") != 1 || !history.isArray() || history.toArray().size() > maxRecords)
        return std::unexpected(QStringLiteral("Unsupported or damaged tournament snapshot"));
    auto config = decode(root.value("settings").toObject());
    if (!config) return std::unexpected(config.error());
    auto session = create(std::move(*config));
    if (!session) return session;
    for (const auto entry : history.toArray()) {
        const auto r = entry.toObject();
        const int id = number(r, "id");
        const int result = number(r, "result");
        if (id < 1 || result < 0 || result > 2 || !r.value("pgn").isString())
            return std::unexpected(QStringLiteral("Invalid result in tournament snapshot"));
        const auto game = GameId{static_cast<unsigned>(id)};
        if (!session->find(game)) {
            if (const auto next = session->advance(); !next)
                return std::unexpected(QStringLiteral("Snapshot game is not in the reconstructed schedule"));
        }
        auto recorded = session->accept({game, static_cast<Result>(result), r.value("white").toString(),
                                         r.value("black").toString(), r.value("termination").toString(),
                                         r.value("pgn").toString().toUtf8()});
        if (!recorded) return std::unexpected(recorded.error());
    }
    return session;
}

const LabEngine& LabSession::engine(ParticipantId id) const {
    return config_.engines.at(static_cast<qsizetype>(id) - 1);
}

Opening LabSession::opening(const ScheduledGame& game) const {
    if (config_.openings.empty()) return {initialFen, {}};
    const auto white = static_cast<unsigned>(game.white);
    const auto black = static_cast<unsigned>(game.black);
    const auto [low, high] = std::minmax(white, black);
    const auto pair = (high - 1) * (high - 2) / 2 + low - 1;
    return config_.openings[pair % config_.openings.size()];
}

std::vector<ScheduledGame> LabSession::pending(unsigned limit) const {
    std::vector<ScheduledGame> result;
    for (const auto& round : plan_.rounds()) {
        for (const auto& game : round.games) {
            if (result.size() == limit) return result;
            if (!game.result) result.push_back(game);
        }
    }
    return result;
}

const ScheduledGame* LabSession::find(GameId id) const {
    for (const auto& round : plan_.rounds()) {
        const auto match = std::ranges::find(round.games, id, &ScheduledGame::id);
        if (match != round.games.end()) return &*match;
    }
    return nullptr;
}

unsigned LabSession::roundOf(GameId id) const {
    unsigned number = 0;
    for (const auto& round : plan_.rounds()) {
        ++number;
        if (std::ranges::find(round.games, id, &ScheduledGame::id) != round.games.end()) return number;
    }
    return 0;
}

MatchCounts LabSession::compare(ParticipantId first, ParticipantId second) const {
    MatchCounts counts;
    for (const auto outcome : comparisonHistory(first, second)) {
        switch (outcome) {
        case MatchOutcome::Win: ++counts.wins; break;
        case MatchOutcome::Draw: ++counts.draws; break;
        case MatchOutcome::Loss: ++counts.losses; break;
        }
    }
    return counts;
}

std::vector<MatchOutcome> LabSession::comparisonHistory(ParticipantId first, ParticipantId second) const {
    std::map<GameId, MatchOutcome> outcomes;
    for (const auto& round : plan_.rounds()) for (const auto& game : round.games) {
        const bool white = game.white == first && game.black == second;
        if (!game.result || (!white && (game.black != first || game.white != second))) continue;
        const auto match = *game.result == Result::Draw ? MatchOutcome::Draw
            : ((*game.result == Result::WhiteWin) == white ? MatchOutcome::Win : MatchOutcome::Loss);
        outcomes.emplace(game.id, match);
    }
    std::vector<MatchOutcome> history;
    history.reserve(outcomes.size());
    for (const auto& record : records_) {
        if (const auto match = outcomes.find(record.id); match != outcomes.end()) history.push_back(match->second);
    }
    return history;
}

std::expected<void, QString> LabSession::accept(LabRecord record) {
    if (records_.size() >= maxRecords || !validRecord(record))
        return std::unexpected(QStringLiteral("Invalid or oversized confirmed game"));
    if (auto result = plan_.recordResult(record.id, record.result); !result)
        return std::unexpected(planErrorText(result.error()));
    records_.push_back(std::move(record));
    return {};
}

std::expected<void, QString> LabSession::advance() {
    if (const auto next = plan_.advanceRound(); !next) return std::unexpected(planErrorText(next.error()));
    return {};
}

std::expected<void, QString> LabSession::report(const QString& path, bool csv) const {
    if (records_.empty()) return std::unexpected(QStringLiteral("No confirmed games to export"));
    QByteArray report;
    if (csv) report = "game,round,white,black,white_version,black_version,result,termination\r\n";
    for (const auto& record : records_) {
        if (!csv) {
            if (!record.pgn.isEmpty()) report += record.pgn.trimmed() + "\n\n";
        } else {
            const auto* game = find(record.id);
            if (!game) return std::unexpected(QStringLiteral("Unknown game in report"));
            report += QByteArray::number(static_cast<unsigned>(record.id)) + ',' + QByteArray::number(roundOf(record.id)) + ','
                + csvCell(engine(game->white).label) + ',' + csvCell(engine(game->black).label) + ','
                + csvCell(record.whiteVersion) + ',' + csvCell(record.blackVersion) + ','
                + csvCell(resultText(record.result)) + ',' + csvCell(record.termination) + "\r\n";
        }
    }
    if (report.isEmpty()) return std::unexpected(QStringLiteral("No games with played moves to export as PGN"));
    return atomicWrite(path, report);
}

std::expected<game::Game, QString> openingGame(const Opening& opening) {
    const auto start = chess::Position::fromValidatedFen(opening.fen);
    if (!start || opening.moves.size() > maxOpeningPlies)
        return std::unexpected(QStringLiteral("Invalid standard-chess opening position"));
    game::Game game(*start);
    for (const auto& text : opening.moves) {
        const auto move = notation::parseUci(game.position(), text);
        if (!move || !game.play(*move)) return std::unexpected(QStringLiteral("Illegal move in opening"));
    }
    return game;
}

std::expected<std::vector<Opening>, QString> readOpenings(const QString& path, unsigned pgnPlies) {
    if (pgnPlies < 1 || pgnPlies > maxOpeningPlies)
        return std::unexpected(QStringLiteral("PGN opening length must be between 1 and 80 plies"));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return std::unexpected(file.errorString());
    constexpr int maxBytes = 2 * 1024 * 1024;
    auto bytes = file.read(maxBytes + 1);
    if (bytes.size() > maxBytes || !file.atEnd()) return std::unexpected(QStringLiteral("Opening file exceeds 2 MiB"));
    if (bytes.startsWith("\xef\xbb\xbf")) bytes.remove(0, 3);

    std::vector<Opening> openings;
    if (QFileInfo(path).suffix().compare(QStringLiteral("pgn"), Qt::CaseInsensitive) != 0) {
        for (const auto& raw : bytes.split('\n')) {
            const auto line = raw.trimmed();
            if (line.isEmpty() || line.startsWith('#')) continue;
            Opening opening{line.toStdString(), {}};
            if (openings.size() == maxOpenings || !openingGame(opening))
                return std::unexpected(QStringLiteral("Invalid or oversized FEN opening list"));
            openings.push_back(std::move(opening));
        }
    } else {
        QByteArray record;
        bool movetext = false, brace = false;
        int variationDepth = 0;
        auto appendRecord = [&]() -> bool {
            if (record.trimmed().isEmpty()) return true;
            auto opening = pgnOpening(record, pgnPlies);
            if (!opening || openings.size() == maxOpenings) return false;
            openings.push_back(std::move(*opening));
            record.clear();
            return true;
        };
        for (const auto& raw : bytes.split('\n')) {
            const auto line = raw.trimmed();
            if (!brace && variationDepth == 0 && headerLine(line)) {
                if (movetext && !appendRecord()) return std::unexpected(QStringLiteral("Invalid PGN opening list"));
                movetext = false;
            } else if (!line.isEmpty() && !line.startsWith('%')) {
                movetext = true;
                for (const char c : line) {
                    if (brace) { if (c == '}') brace = false; continue; }
                    if (c == ';') break;
                    if (c == '{') brace = true;
                    if (c == '(') ++variationDepth;
                    if (c == ')') --variationDepth;
                }
            }
            record += raw + '\n';
        }
        if (!appendRecord()) return std::unexpected(QStringLiteral("Invalid PGN opening list"));
    }
    if (openings.empty()) return std::unexpected(QStringLiteral("Opening file contains no usable positions"));
    return openings;
}

} // namespace zelyrachess::tournament
