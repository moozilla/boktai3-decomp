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

### Confirming an empty item slot reads one record before the item table

Open the item bag from **San Miguel - First Visit** (checkpoint `0007.sav`),
select Use, and move down three rows in the first column. Down from the
bottom row wraps to the top. Up returns the cursor to the empty bottom slot.
Pressing A at emulator frame 2099 calls the item condition lookup with the
empty item ID, `-1`. The load at `0816CEA6` reads the halfword `282F` from
ROM address `08E61270`, 16 bytes before the item table. The lookup extracts
condition 2, which tests whether life is below maximum. At full life the
test returns zero. The confirm handler also checks the empty ID explicitly
before opening the prompt, so passing the health test would still reject it.
[Cursor wrapping](../src/ui/pause/menu_sequences/Hud_MoveGridDown.c#L7-L22),
[item condition lookup](../src/system/inventory/inventory.c#L69-L79),
[health check](../src/ui/pause/menu/pause_menu_actions.c#L119-L123),
[confirmation guard](../src/ui/pause/display/SceneHud_UpdateActionSelection.c#L29-L44).

The replay saw the rejection branch and zero calls to open a confirmation or
apply or clear an item. The 51 keypad samples of the 16 consumable IDs at
`0203C4A0`, their packed states at `0203C500`, and the player's life pair at
`0200B648` were identical. The before and after screenshots were pixel-identical.
[Empty item replay](../tests/glitch/empty-item-use.txt).

## Rank 1-2 (code-confirmed) — tether "nearby" check qualifies in the bounding-box corners

`TetherRing_IsTetherNearby` (`src/effects/particles/tether_rings/TetherRing_IsTetherNearby.c`)
is meant to test whether the tether is inside a circle of radius ~128 around a proximity emitter:

    dx = abs(tether->x - emitter->x);  dz = abs(tether->z - emitter->z);
    if (dx > 127 || dz > 127) return 0;        // outside the 127x127 box
    if (dx*dx + dz*dz <= 16383) return 1;      // inside the circle
    // tether inside the box but OUTSIDE the circle: falls off the end,
    // returns the leftover r0 = the non-NULL tether pointer -> caller reads "nearby = true"

So in the four corners of the bounding box (both |dx| and |dz| in roughly 91..127, with
dx*dx + dz*dz > 16383), the circle test fails but the function returns a non-zero pointer, and
every caller treats that as "inside the ring." Callers that this gates:
`TetherRing_InitializeFromScript.c:44,56` (ring activates) and `TetherRing_TickActive.c:5,15`
(ring stays active / tether counts as present). The decomp's own UBFIX note records that returning
a clean 0 here desynced the port against the ROM at scene 3148 (t77 tick 263,558), confirming the
stale-pointer path is taken during real play.

Effect rank: the mechanism is confirmed from source and from the port/ROM desync; it is a genuine
logic error (a circular range check that degrades to a square-plus-stale-pointer in the corners).
An on-screen player-reachable demonstration is NOT yet captured: a replay from save 0015, scene
3107 (not committed; there is no `tests/glitch/tether-ring-corner.txt`) lights the coffin from INSIDE the circle (the result probe at `08051BCE`
returns a clean `0x1`, not the fall-off-end pointer), so that replay shows ordinary activation, not
the corner case. To demonstrate the bug on screen, position the tether at a box corner
(|dx|,|dz| ~= 100,100) relative to a ring emitter and show the ring activating; the probe r0 at
`08051BCE` should read a `0200xxxx` pointer rather than `0x00000001`.

Correction (2026-12-06): the commit message's claim that WarpCircle and FloorTrap share the
pattern does not hold. `WarpCircle_IsTetherNearby` and `FloorTrap_IsTetherNearby` return a value
on every path (the floor trap's test is a square by design). The catalog of original-game bugs
is now [docs/BUGS.md](../docs/BUGS.md) (U1, N1, L1 come from this note).
