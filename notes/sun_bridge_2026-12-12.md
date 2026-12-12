# A one-frame fall on the Ancient Tree sun bridge

Tags: GCL, 1074, 1075, 1076, 1465, 3510, 08DE14F4, 0806F7B0, 081DBB4C, 0822C198, Solar, Calibration, Studio

If the sunlight reaches a bridge tile on the same frame Django steps onto
it, the tile can stay hidden and he falls. The optional correction changes
one operator at 08DE14F4, from B6 (assignment) to AB (equality). The
original decompiled source and normal build retain the assignment.

On 2026-12-12, I reproduced this in mGBA on retail U33J. I staged the
starting room in a **copy of the battery**, then used only the title
menu, movement and the emulated cartridge light sensor. The same
battery and controls with only the one-byte script change kept Django
alive with 98 HP.

## What runs

Stage 100 (st02_25, scene 3510) loads HP 0266. The cell at box B7C4
begins at X 3072, Z 2304 with height 256. Setup 3512 calls 1074 with
length one. It creates the display track, terrain modifier and trigger,
then watches sunlight levels 1 through 8 inclusive. The trigger tests

```gcl
if ($sun_bridge_active = 1) {
```

Contact therefore sets the flag even when the tile is absent. It also
plays 547 and moves the hidden track down by 32. The watch runs 1075
on entering range. A true flag tells 1075 to skip showing the track
and changing the terrain. Replacing `=` with `==` lets that same callback
enable the tile. The test for player state four in 1075 still applies.
Leaving range runs 1076, which hides the tracks, restores terrain
flags 64 and requests actor reactions.

## Repeat the retail test

Use a local copy of save 0004 and the repository's mGBA harness. The
fixture uses scene 3510 and its normal entrance 7. The room entry is
staged, so this does not claim a complete dungeon traversal. Calibration
writes the **active** EEPROM header, so make a fresh copy per run.
The clock is fixed to 2025-01-01 12:00:00 UTC. Input counts in the script
are polls of 08219B24. The numbers in the results table are mGBA frame
counters.

```sh
mkdir -p build/sun-bridge
build/venv/bin/python tools/assets/saves.py set build/saves/0004.sav build/sun-bridge/start.sav scene=3510 entrance=7
build/venv/bin/python - <<'PY'
from pathlib import Path
from tools.gclsubset import project, sunbridge
root = Path("build/sun-bridge")
(root / "bridge.ips").write_bytes(sunbridge.ips())
image = project.rebuild(sunbridge.edits(), layout="overlay")[0]
(root / "fixed.gba").write_bytes(image)
for n in (-1, 0, 1):
    (root / f"input{n}.txt").write_text(sunbridge.sensor_trace(offset=n))
PY
for version in stock fixed; do
  cart=baserom.gba
  if test "$version" = fixed; then cart=build/sun-bridge/fixed.gba; fi
  for n in -1 0 1; do
    out="build/sun-bridge/$version-$n"
    mkdir -p "$out"
    cp build/sun-bridge/start.sav "$out/play.sav"
    BOKTAI3_NO_COVERAGE=1 BOKTAI3_SAV="$out/play.sav" tools/emu/harness "$cart" "build/sun-bridge/input$n.txt" "$out"
  done
done
```

The exact central input is below. `lux` is the raw threshold, with lower
values indicating more light. The first 2,335 polls open OPTIONS, calibrate
in darkness, return to the title and continue the save. The next 30 polls
put Django just short of the tile before the threshold changes. Vary the
18 by one poll, adjust the 12 in the opposite direction and the 54 in
the same direction as the 18. This fixes the light transition at 2,365
polls and the walk length at 66.

```text
trace off
rtc 1735732800
lux 232
fasttick 08219B24
holdt NONE 950
holdt A 6
holdt NONE 144
holdt RIGHT 4
holdt NONE 45
holdt A 6
holdt NONE 130
holdt A 5
holdt NONE 140
holdt A 4
holdt NONE 199
holdt B 4
holdt NONE 130
holdt LEFT 4
holdt NONE 45
holdt START 6
holdt NONE 144
holdt A 6
holdt NONE 363
shot field
holdt NONE 18
holdt DOWN+LEFT 12
lux 210
holdt DOWN+LEFT 54
shot moved
holdt NONE 120
shot result
```

The tested 0004 battery had a signed solar baseline of -2. Raw sensor
thresholds 20, 80, 180 and 232 gave corresponding measurements at
03006A48 but effective intensity zero. `Solar_GetIntensity` checks the
measurement against that stored baseline. The OPTIONS solar setup
(1443 → 1465 → 1444) ran `Solar_CaptureBaseline` at 0822C198 and
`Save_WriteHeader` at 0822BB7C on frame 1508, storing 230 at session+4.
Other batteries or emulator timing may differ. See
[the sensor notes](../docs/SOLAR_SENSOR.md) for hardware details.

| Contact timing | Contact frame | Light reaches range | Stock HP | Corrected HP |
| --- | ---: | ---: | ---: | ---: |
| One poll early | 2583 | 2584 | 0 | 0 |
| Same frame | 2584 | 2584 | 0 | 98 |
| One poll late | 2585 | 2584 | 98 | 98 |

I also ran with these probes before the first `holdt`.

```text
probe call 0821AD08
probe base 0822C198
probe write 0822BB7C
probe sound 0822AE7C
probe set 08054BD4
probe hide 08054C64
probe show 08054C7C
probe mod 080061CC
probe adjust 0822C2B0
```

Frame 2147 enters 3510. Frame 2156 installs 1074 and hides the tile.
Frame 2543 sets threshold 210. On 2584 the modifier receives intensity
20, and the trap calls 972 to export the box. The stock trace then plays
547, calls 08054BD4 and enters 1075. The corrected trace enters 1075,
plays 681 and calls 08054C7C and 080061CC. At frame 2597 the stock
position is (3200, 256, 2306) and the corrected position is
(3200, 256, 2450). By 2717 HP is 0 versus 98. The trace never writes
RAM. Only the calibration menu writes the local battery. A second set
of six runs with all probes removed matched every pixel in the field,
contact and final screenshots.

## Studio shortcuts

Both projects use a temporary copy of 0004 with its original entrance
57. They stage arrival through 2799 and 3511. Each accepts `fixed=True`
to add the optional correction. Neither setup is in `sunbridge.ips()`.

- `sunbridge.sensor_trial()` performs real OPTIONS calibration and sends
  per-step solar thresholds. It changes from 232 to 210 after 2,335
  polls, waits 23, walks down-left for 31, then waits 120. In mGBA
  contact coincides with the watch on frame 2556. Offset -1 steps too
  soon and +1 waits until the tile is already there.
- `sunbridge.trial()` uses a timed script to set `$rainnot_active`,
  the weather flag for item 27. It reproduces the minimum sunlight
  level of two, without requiring sensor calibration. It does not use
  up an item. Delay 376 lines up on frame 1801. Offset -1 gives earlier
  light and +1 later light. This control is useful when comparing engines
  that sample the sensor at different instants.
