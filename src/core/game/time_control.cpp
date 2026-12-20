#include "core/game/time_control.h"
#include <algorithm>
#include <limits>

namespace zelyrachess::game {

bool TimeControl::valid() const {
    constexpr auto max = std::chrono::hours(24 * 7);
    if (rule != ClockRule::Fischer && rule != ClockRule::Bronstein && rule != ClockRule::Classical) return false;
    if (initial.count() < 0 || increment.count() < 0 || delay.count() < 0 || periodBonus.count() < 0 ||
        initial > max || increment > max || delay > max || periodBonus > max) return false;
    if (rule == ClockRule::Fischer && delay.count() != 0) return false;
    if (rule == ClockRule::Bronstein && (increment.count() != 0 || movesPerPeriod != 0 || periodBonus.count() != 0)) return false;
    if (rule == ClockRule::Classical && (increment.count() != 0 || delay.count() != 0)) return false;
    if (movesPerPeriod == 0 && periodBonus.count() != 0) return false;
    if (movesPerPeriod > 0 && periodBonus.count() == 0) return false;
    return true;
}

GameClock::GameClock(TimeControl control) : control_(control) {
    if (!control_.valid()) control_ = {};
    state_.white = control_.initial;
    state_.black = control_.initial;
}

void GameClock::reset(char firstSide, std::chrono::milliseconds now) {
    state_ = {control_.initial, control_.initial, 0, 0, firstSide == 'b' ? 'b' : 'w', control_.enabled(), false, control_.delay};
    turnStartedAt_ = now;
}

void GameClock::restore(ClockSnapshot snapshot, std::chrono::milliseconds now) {
    state_ = snapshot;
    state_.white = std::max(state_.white, std::chrono::milliseconds{0});
    state_.black = std::max(state_.black, std::chrono::milliseconds{0});
    state_.delayLeft = std::clamp(state_.delayLeft, std::chrono::milliseconds{0}, control_.delay);
    if (state_.activeSide != 'w' && state_.activeSide != 'b') state_.activeSide = 'w';
    if (state_.flagged) state_.running = false;
    turnStartedAt_ = now;
}

std::chrono::milliseconds GameClock::elapsed(std::chrono::milliseconds now) const {
    if (!state_.running || now <= turnStartedAt_) return std::chrono::milliseconds{0};
    return now - turnStartedAt_;
}

std::chrono::milliseconds GameClock::settled(char side, std::chrono::milliseconds duration) const {
    auto value = side == 'w' ? state_.white : state_.black;
    if (control_.rule == ClockRule::Bronstein) value -= std::max(std::chrono::milliseconds{0}, duration - state_.delayLeft);
    else value -= duration;
    if (control_.rule == ClockRule::Fischer) value += control_.increment;
    auto& moves = side == 'w' ? state_.whiteMovesInPeriod : state_.blackMovesInPeriod;
    if (control_.rule == ClockRule::Classical && control_.movesPerPeriod > 0 && moves + 1 >= control_.movesPerPeriod)
        value += control_.periodBonus;
    return std::max(value, std::chrono::milliseconds{0});
}

std::chrono::milliseconds GameClock::remaining(char side, std::chrono::milliseconds now) const {
    if (side != 'w' && side != 'b') return std::chrono::milliseconds{0};
    const auto base = side == 'w' ? state_.white : state_.black;
    if (!state_.running || state_.activeSide != side) return base;
    const auto duration = elapsed(now);
    if (control_.rule == ClockRule::Bronstein)
        return std::max(std::chrono::milliseconds{0}, base - std::max(std::chrono::milliseconds{0}, duration - state_.delayLeft));
    return std::max(std::chrono::milliseconds{0}, base - duration);
}

std::chrono::milliseconds GameClock::remainingDelay(std::chrono::milliseconds now) const {
    return std::max(std::chrono::milliseconds{0}, state_.delayLeft - elapsed(now));
}

std::optional<char> GameClock::flaggedSide(std::chrono::milliseconds now) const {
    if (!state_.running || state_.flagged) return state_.flagged ? std::optional<char>(state_.activeSide) : std::nullopt;
    const auto duration = elapsed(now);
    const auto limit = (state_.activeSide == 'w' ? state_.white : state_.black) + state_.delayLeft;
    if (duration >= limit) return state_.activeSide;
    return std::nullopt;
}

bool GameClock::completeMove(char mover, std::chrono::milliseconds now) {
    if (!state_.running || state_.flagged || mover != state_.activeSide || flaggedSide(now)) return false;
    const auto duration = elapsed(now);
    auto value = settled(mover, duration);
    if (mover == 'w') {
        state_.white = value;
        if (control_.rule == ClockRule::Classical && control_.movesPerPeriod > 0) {
            state_.whiteMovesInPeriod = state_.whiteMovesInPeriod + 1 >= control_.movesPerPeriod ? 0 : state_.whiteMovesInPeriod + 1;
        }
    } else {
        state_.black = value;
        if (control_.rule == ClockRule::Classical && control_.movesPerPeriod > 0) {
            state_.blackMovesInPeriod = state_.blackMovesInPeriod + 1 >= control_.movesPerPeriod ? 0 : state_.blackMovesInPeriod + 1;
        }
    }
    state_.activeSide = mover == 'w' ? 'b' : 'w';
    state_.delayLeft = control_.delay;
    turnStartedAt_ = now;
    return true;
}

void GameClock::stop(std::chrono::milliseconds now) {
    if (!state_.running) return;
    const auto side = state_.activeSide;
    if (flaggedSide(now)) state_.flagged = true;
    if (side == 'w') state_.white = remaining('w', now);
    else state_.black = remaining('b', now);
    state_.delayLeft = remainingDelay(now);
    state_.running = false;
}

void GameClock::resume(std::chrono::milliseconds now) {
    if (!control_.enabled() || state_.flagged || state_.running ||
        (state_.activeSide == 'w' ? state_.white : state_.black).count() <= 0) return;
    state_.running = true;
    turnStartedAt_ = now;
}

} // namespace zelyrachess::game
