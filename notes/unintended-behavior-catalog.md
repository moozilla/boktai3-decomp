# Boktai 3 unintended behavior catalog

Tags: #glitch #verification #clock #08228848 #08228928

Replays use the original Japanese ROM (U33J, SHA-1
`2651c5e6875ac60abff734510d152166d211c87c`). The rank reflects the effect
observed on that ROM. Button inputs are counted at the game's keypad routine
so hardware frames spent loading a room do not shift them.

## Rank 0 — transient and harmless in the tested route

### The clock briefly skips the last day of January

At midnight on January 30, the internal clock increments the day to 31,
compares it with the number of days in January using `>=`, and immediately
carries into February. It also calculates the weekday for February 1. In
ordinary field play, the next clock refresh reads the cartridge RTC and
restores January 31 before the next keypad tick. The January 29 control advances
to January 30 at the same boundary. Neither run showed a visible difference
during the rollover. [Date carry and weekday calculation](../src/system/clock/SunClock_TickFrame.c#L18-L41),
[the refresh call](../src/scene/lifecycle/SceneLifecycle_UpdateTask.c#L108-L110),
[RTC synchronization](../src/system/clock/sun_clock.c#L5-L11).

Reachability is a normal midnight in the field. Set the cartridge clock to
2025-01-30 23:59:46 before boot, then enter Django's home from **San Miguel -
First Visit** (story 30, scene 2553, checkpoint `0007.sav`). The harness uses a
fixed RTC, so the replay explicitly advances it to the real next date just
before the game refreshes it. The only inputs are controller buttons and the
simulated clock and solar sensor.
[January 30 replay](../tests/glitch/calendar-skips-last-day.txt),
[January 29 control](../tests/glitch/calendar-midnight-control.txt).

| Zero-based keypad tick | Packed date at `03005430` | Time at `03005434–03005436` | Weekday at `03005438` (Sunday = 0) |
| --- | --- | --- | --- |
| 1923 | `20250130` | 23:59:59 | 4 (Thursday) |
| 1924 | `20250201` | 00:00:00 | 6 (Saturday) |
| 1925 | `20250131` | 00:00:00 | 5 (Friday) |

The replay also samples `gClockSynced` at `0300546C`. It remains zero over
the measured ticks, permitting the RTC refresh. The dump contains one 13-byte
record per tick, starting at tick 1700. Its first four bytes are the little-endian
packed BCD date. Hours, minutes and seconds are binary bytes.
[Clock struct layout](../include/system/clock/sun_clock_state.h#L18-L23).
