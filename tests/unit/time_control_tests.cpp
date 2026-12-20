#include "core/game/time_control.h"
#include <iostream>

using namespace zelyrachess::game;
using namespace std::chrono_literals;

int main() {
    TimeControl fischer{ClockRule::Fischer, 10min, 3s};
    if (!fischer.valid()) return 1;
    GameClock rapid(fischer);
    rapid.reset('w', 0ms);
    if (rapid.remaining('w', 5s) != 595s || rapid.remaining('b', 5s) != 10min) return 2;
    if (!rapid.completeMove('w', 5s) || rapid.snapshot().white != 598s || rapid.snapshot().activeSide != 'b') return 3;
    if (rapid.flaggedSide(5s)) return 4;
    rapid.restore(rapid.snapshot(), 100s);
    if (rapid.remaining('b', 100s) != 10min || rapid.remaining('b', 101s) != 599s) return 5;
    rapid.stop(103s);
    const auto paused = rapid.snapshot();
    rapid.resume(500s);
    if (!rapid.snapshot().running || rapid.remaining('b', 500s) != paused.black || rapid.remaining('b', 501s) != paused.black - 1s) return 19;
    rapid.reset('w', 0ms);
    if (rapid.flaggedSide(599999ms) || rapid.flaggedSide(600000ms) != std::optional<char>('w')) return 17;
    if (rapid.completeMove('w', 600000ms) || rapid.snapshot().activeSide != 'w') return 18;

    TimeControl bronstein{ClockRule::Bronstein, 10s, 0ms, 2s};
    if (!bronstein.valid()) return 6;
    GameClock delay(bronstein);
    delay.reset('w', 0ms);
    if (delay.remaining('w', 2s) != 10s || delay.remaining('w', 7s) != 5s || delay.flaggedSide(11s)) return 7;
    if (!delay.completeMove('w', 7s) || delay.snapshot().white != 5s) return 8;
    if (delay.flaggedSide(19s) != std::optional<char>('b')) return 9;
    delay.stop(19s);
    if (!delay.snapshot().flagged || delay.snapshot().running) return 10;
    delay.reset('w', 0ms);
    delay.stop(1500ms);
    if (delay.remainingDelay(200s) != 500ms) return 20;
    delay.restore(delay.snapshot(), 200s);
    delay.resume(210s);
    if (delay.remaining('w', 211s) != 9500ms) return 21;
    delay.stop(211s);
    delay.resume(300s);
    if (delay.remainingDelay(300s) != 0ms || delay.flaggedSide(309499ms) ||
        delay.flaggedSide(309500ms) != std::optional<char>('w')) return 22;
    if (!delay.completeMove('w', 301s) || delay.snapshot().white != 8500ms ||
        delay.remainingDelay(301s) != 2s) return 23;

    TimeControl classical{ClockRule::Classical, 60s, 0ms, 0ms, 2, 30s};
    if (!classical.valid()) return 11;
    GameClock tournament(classical);
    tournament.reset('w', 0ms);
    if (!tournament.completeMove('w', 10s) || tournament.snapshot().white != 50s) return 12;
    if (!tournament.completeMove('b', 15s) || tournament.snapshot().black != 55s) return 13;
    if (!tournament.completeMove('w', 20s) || tournament.snapshot().white != 75s || tournament.snapshot().whiteMovesInPeriod != 0) return 14;

    GameClock noClock(TimeControl{});
    noClock.reset('b', 0ms);
    if (noClock.snapshot().running || noClock.remaining('b', 24h) != 0ms) return 15;
    if (TimeControl{ClockRule::Bronstein, 5min, 1s, 2s}.valid() ||
        TimeControl{ClockRule::Classical, 5min, 0ms, 0ms, 40, 0ms}.valid() ||
        TimeControl{ClockRule::Classical, 5min, 0ms, 1s}.valid()) return 16;
    std::cout << "Time control deterministic checks passed\n";
    return 0;
}
