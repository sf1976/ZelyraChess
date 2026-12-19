#pragma once

#include "core/chess/position.h"
#include "core/notation/pgn.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zelyrachess::opening {

enum class RepertoireSide { White, Black };

struct RepertoireMove {
    chess::Move move{};
    std::uint64_t sourceLines = 0;
    bool operator==(const RepertoireMove&) const = default;
};

struct RepertoireError { std::string message; };

struct RepertoireGap {
    std::string fen;
    std::string positionKey;
    chess::Move move{};
    std::uint64_t games = 0;
    std::uint64_t wins = 0;
    std::uint64_t draws = 0;
    std::uint64_t losses = 0;
    std::uint64_t unknown = 0;
};

struct OpponentPreparationReport {
    std::string opponent;
    RepertoireSide repertoireSide = RepertoireSide::White;
    std::uint64_t gamesExamined = 0;
    std::uint64_t gamesMatched = 0;
    std::uint64_t gamesSkipped = 0;
    std::vector<RepertoireGap> gaps;
};

// Local, standards-chess repertoire. A node is keyed by the full repetition
// position (including side-to-move and legal en-passant/castling state), so
// transpositions converge without trusting a hash alone.
class Repertoire final {
public:
    explicit Repertoire(std::string name, RepertoireSide side);

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] RepertoireSide side() const noexcept { return side_; }
    [[nodiscard]] std::size_t positionCount() const noexcept { return moves_.size(); }
    [[nodiscard]] std::uint64_t importedLines() const noexcept { return importedLines_; }

    // Import is atomic: invalid or Chess960 PGN leaves the repertoire intact.
    [[nodiscard]] bool addPgn(std::string_view pgn, RepertoireError* error = nullptr);
    [[nodiscard]] std::vector<RepertoireMove> moves(const chess::Position& position) const;
    [[nodiscard]] bool contains(const chess::Position& position, const chess::Move& move) const;

    // Add one game from a local database export/stream. Only games where the
    // named opponent played the color opposite this repertoire are matched.
    // At each repertoire turn following an opponent move, unrecorded actual
    // replies are aggregated as repertoire gaps. No engine quality is inferred.
    [[nodiscard]] bool addOpponentGame(OpponentPreparationReport& report,
        const notation::PgnGame& game, std::string_view opponent,
        RepertoireError* error = nullptr) const;

private:
    struct MoveCount { chess::Move move{}; std::uint64_t lines = 0; };
    using NodeMoves = std::vector<MoveCount>;
    void addLine(const chess::Position& initial, const notation::PgnLine& line);

    std::string name_;
    RepertoireSide side_;
    std::map<std::string, NodeMoves, std::less<>> moves_;
    std::uint64_t importedLines_ = 0;
};

[[nodiscard]] std::string_view sideName(RepertoireSide side) noexcept;

} // namespace zelyrachess::opening
