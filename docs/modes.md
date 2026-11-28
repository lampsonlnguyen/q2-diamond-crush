# Mode implementation (M5)

Classic has no timer, gains bonus from removed gems, advances on a full bar, and ends on a dead board. Action starts full, drains by elapsed milliseconds at a level-dependent rate, and gains bonus on matches. Dead Action boards are regenerated without losing score. Pause stops the timer. Hints are optional and appear after five seconds without a swap attempt.

The 10,000-unit bar, 220 units per gem, drain rate, level cap, Action refill level-up behavior and dead-board regeneration are provisional design choices, not verified original constants. Menus and help are initial native UI; original audio, brightness, high scores, persistence, and per-cascade animations are pending. Placeholder gems remain intentional.

Run make check and make app for host validation; physical Q2 and target toolchain verification are separate.
