#pragma once

#include <chrono>
#include <optional>

namespace zelyrachess::game {

enum class ClockRule { Fischer, Bronstein, Classical };

struct TimeControl {
    ClockRule rule = ClockRule::Fischer;
    std::chrono::milliseconds initial{0};
    std::chrono::milliseconds increment{0};
    std::chrono::milliseconds delay{0};
    unsigned movesPerPeriod = 0;
    std::chrono::milliseconds periodBonus{0};

    [[nodiscard]] bool valid() const;
    [[nodiscard]] bool enabled() const { return initial.count() > 0; }
};

struct ClockSnapshot {
    std::chrono::milliseconds white{0};
    std::chrono::milliseconds black{0};
    unsigned whiteMovesInPeriod = 0;
    unsigned blackMovesInPeriod = 0;
    char activeSide = 'w';
    bool running = false;
    bool flagged = false;
    std::chrono::milliseconds delayLeft{0};
};

// Deterministic chess clock. Callers provide monotonic milliseconds so time behavior
// can be tested without sleeping and GUI timers never become part of the rules layer.
class GameClock {
public:
    explicit GameClock(TimeControl control);
    [[nodiscard]] const TimeControl& control() const { return control_; }
    [[nodiscard]] ClockSnapshot snapshot() const { return state_; }
    void reset(char firstSide, std::chrono::milliseconds now);
    void restore(ClockSnapshot snapshot, std::chrono::milliseconds now);
    [[nodiscard]] std::chrono::milliseconds remaining(char side, std::chrono::milliseconds now) const;
    [[nodiscard]] std::chrono::milliseconds remainingDelay(std::chrono::milliseconds now) const;
    [[nodiscard]] std::optional<char> flaggedSide(std::chrono::milliseconds now) const;
    bool completeMove(char mover, std::chrono::milliseconds now);
    void resume(std::chrono::milliseconds now);
    void stop(std::chrono::milliseconds now);

private:
    std::chrono::milliseconds elapsed(std::chrono::milliseconds now) const;
    std::chrono::milliseconds settled(char side, std::chrono::milliseconds elapsed) const;
    TimeControl control_;
    ClockSnapshot state_;
    std::chrono::milliseconds turnStartedAt_{0};
};

} // namespace zelyrachess::game
