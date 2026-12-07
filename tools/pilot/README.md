# Boktai 3 pilot

Tags: #tooling #port #play #coverage

Play a bank checkpoint with one JS generator driving ordinary GBA controls. A
take carries its starting battery, controller movie, active input-poll indices,
measured play, original ROM comparison, port coverage and captioned video.

## Run a segment

From the repository root with the matching build tools and original ROM in place:

```sh
build/venv/bin/python port/build_game.py -j2
build/venv/bin/python port/agent/gametypes.py -j2
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python tools/assets/stages.py json
make -f tools/emu/Makefile build/emu/harness
node --test tools/pilot/test.mjs
node tools/pilot/run.mjs play tools/pilot/segments/hresvelgr-first-gust.mjs
node tools/pilot/run.mjs play tools/pilot/segments/hresvelgr-central-root.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ancient-tree-coffin.mjs
node tools/pilot/run.mjs play tools/pilot/segments/pirate-island-coffin.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-bomber.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-trinity-wall.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-ice-plate.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-frost-lens.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-fireball.mjs
node tools/pilot/run.mjs play tools/pilot/segments/sabata-sunlit-lunge.mjs
node tools/pilot/run.mjs play tools/pilot/segments/sabata-return-to-sun.mjs
node tools/pilot/run.mjs play tools/pilot/segments/sabata-orb-volleys.mjs
node tools/pilot/run.mjs play tools/pilot/segments/sabata-defeat.mjs
node tools/pilot/run.mjs play tools/pilot/segments/sabata-full-battle.mjs
node tools/pilot/run.mjs play tools/pilot/segments/nidhoggr-deck-cannons.mjs
node tools/pilot/run.mjs play tools/pilot/segments/nidhoggr-duel.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ratatosk-first-volley.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ratatosk-orbit-counter.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ratatosk-clone-counter.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ratatosk-sun-orb.mjs
node tools/pilot/run.mjs play tools/pilot/segments/ratatosk-full-battle.mjs
node tools/pilot/run.mjs play tools/pilot/segments/vanargand-first-break.mjs
node tools/pilot/run.mjs play tools/pilot/segments/vanargand-left-claw.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-side-door.mjs
node tools/pilot/run.mjs play tools/pilot/segments/white-forest-ghoul.mjs
node tools/pilot/run.mjs replay build/pilot/hresvelgr-first-gust/movie.json
```

For the Hresvelgr boundary barrage, build with the projectile pool return
repair until it is integrated into the port:

```sh
build/venv/bin/python port/build_game.py -j2 --source-patches tools/pilot/port-fixes
node tools/pilot/run.mjs play tools/pilot/segments/hresvelgr-boundary-pass.mjs
node tools/pilot/run.mjs play tools/pilot/segments/hresvelgr-defeat.mjs
node tools/pilot/run.mjs play tools/pilot/segments/hresvelgr-full-battle.mjs
```

Both pilot commands accept `--wasm GAME.wasm` to select a separate port
image for play, verification and rendering.

The stage index supplies named doors, destinations and script conditions.
`ffmpeg` encodes the video. Use `BOKTAI3_HARNESS` to select a different current
harness. The bank uses an unset sensor baseline. The runner copies that battery
to the output directory with the game's default of 230 and continues it through
the same boot menus on both engines. The RTC is fixed and sensor changes are
recorded alongside the pad.

That edited header makes the ledger file the take as staged. A segment with
`rawBattery: true` loads the bank battery unchanged (ordinary play), but its
baseline stays -2 and the game then sees no sunlight at all; add
`calibrateSensor: true` and `continueSave` first calibrates from the title's
Options, as a player does, which stores 230 (notes/raw-battery_2026-12-06.md).
Segments whose recipes carry hand-written outcomes are re-taken with
`tools/pilot/retake/` (per-poll states, then the recipe with the old outcome's
fields re-measured).

## Pilot a new scene

A recipe exports `{ id, title, save, witnesses, *play(pilot) {...} }`.
`play` returns true when its declared objective is complete. `witnesses` adds
fields to the replay, such as health behind a boss singleton or the position
behind the tether pointer. Specify `{ name, address, size }` for a scalar or
`{ name, address, offset, size }` to follow a RAM pointer first.

An optional `clipRanges` array selects excerpts for the captioned video.
Each pair is a start frame and an exclusive end frame. A single start frame
plays through the end of the take. The excerpts play at normal speed in
movie order. The controller movie contains the full run.

| Interface | Purpose |
|---|---|
| `yield* p.continueSave()`, `p.status()` | Boot the original Continue menu and read player state. |
| `p.observe()` | Player and equipment state, enemies, hazard and projectile colliders, directional force, solar roots, doors, switches, chests, coffin, Pile Driver phase and generator progress, dialogue and HUD state. |
| `p.tasks()`, `p.grid()`, `p.platforms()`, `p.read(symbolOrAddress, 'struct Type')`, `p.u16()`, `p.u32()` | Inspect tasks, terrain, moving-floor stops and passengers, and typed RAM. |
| `p.blocks()`, `yield* p.pushBlock(name, 'west')` | Read movable blocks and push a chosen block from the opposite side. |
| `yield* p.screenshot('frame.png')` | Save a PNG. Headless play previews the next neutral frame, then restores play, inputs, and metrics to the same spot. |
| `yield* p.walkTo(x, z, options)`, `yield* p.navigate('CD23')`, `yield* p.face(target)` | Walk locally, navigate the terrain to a chosen door, or turn toward an `{x,z}` target. |
| `yield* p.strike(target, { combo: 1 })`, `yield* p.chargeAndShoot(target, holdFrames)` | Sword attack with up to three entries of the weapon's combo, or charge and release the currently equipped gun. |
| `yield* p.guard(target, frames)`, `yield* p.dodge(direction, frames, { dash: true })` | Face and hold R to stand in place, or leave a hit's path. Dodge walks by default. The optional dash uses L with the dash ability selected. |
| `yield* p.interact(target)`, `yield* p.drag(direction, frames)`, `yield* p.dragTo('CD23')` | Press A toward a target, or hold A while moving a tether. |
| `yield* p.menuChoice(['start','r','a'])`, `yield* p.useItem(id)`, `yield* p.quickChange({gun:true})`, `yield* p.equipFrame(id)`, `yield* p.equipLens(id)`, `yield* p.selectAbility(id)` | Menu inputs, a consumable inventory item, an owned gun part, or the field's Select shortcuts. |
| `yield* p.hold(keys, frames)`, `yield* p.wait(frames)`, `yield* p.until(test, limit)`, `p.setSun(raw)` | Lower-level pad, wait, sensor and inspection controls. |
| `p.checkpoint(label)`, `p.rewind(label)` | Snap and restore the port at a frame boundary inside the recipe. Rewinding restores the movie, poll indices, captions and play measurements too. |
| `p.beginSegment()`, `p.beginFight(name)`, `p.endFight(completed)`, `p.summary()` | Measure after Continue and bracket each named fight or fight phase. |
| `p.caption(text)` | Place a short English caption on the current movie frame. |

Player actions are generators. Call them with `yield*`. Use the decompiled
actor's state machine to decide where to move and when to attack. Store useful
repeatable timing or positioning in `tactics/`. To retry a fight, checkpoint
before it, try an approach, and rewind before taking another line. Set the
fight objective before playing and give the whole encounter its own window.
The Hresvelgr recipes cover the gusts, an elevated sword opening, the
skylight, the ground slams and the tracking charges. The full skylight
route defeats Hresvelgr and advances to story 83 with Django and Trinity
unharmed. The full-battle score starts at Continue, with the Sun Gauge
adjusted during the opening wait so both engines witness its transition.
The Ancient Tree recipe
crosses scene 3478 on the moving floors with the coffin, then exits through CD23.
On Pirate Island, clear the Slimes while the coffin is safely parked.
Use the east lane around the corner before turning west onto the exit ramp.
The White Forest recipe turns off the fire corridor and brings the Bomber
back through the entrance. The follow-up opens Trinity's wall with one
grenade. The ice plate recipe waits out the Centipede and reaches scene
3955 after three deliberate pushes. The Frost Lens recipe goes through
the north branch, defeats the Hot Dog and Vorn, and collects the lens.
The final White Forest recipe takes that lens back to 3955 and clears
the switch with one shot.
The Sabata recipes sidestep the opening lunge, draw later passes through
the sunlit patch, cross the ice lanes and defeat him at full life. An
alternate recording shows how to evade a second summoned orb volley.
The full-battle take keeps one score across all of Sabata's phases and
includes the dialogue and return to the previous room.
The Nidhoggr recipe defeats the interior form by spacing each sword attack
until its damage collider opens.
The exterior recipes clear both waves between sweeps, then cross the
temporary bridge to finish the weak points and reach the interior.
The full-battle recipe continues from bank 0045 through the interior
dialogue and duel. It records and scores the entire encounter in one movie.
The typed Nidhoggr observation distinguishes the deck and interior forms.
On deck it includes the current behavior, bridge phase, and each living
part or weak point's position, HP and collider state.
The Ratatosk observation shows the hurt-collider position, health phase,
attack sequence and damage opening. The bank 0065 volley take lands two
combos from the flank, then draws the reply south and leaves to the east.
The next take counters both approaches in the orbit attack and retreats
before each set of shots can connect.
The clone take waits for the west-side damage collider to reopen,
then withdraws before the clones approach.
The full battle interrupts the clone relocation, then waits for each
orb placement and lands one strike while the collider is open. It
keeps one score through the dialogue and arrival at story 172.
The Vanargand observation reports the central collider and both claws,
including their health, position and attack phase. The first-break take
forces the descent and steps outside its landing before it hits.
The left-claw take waits for the right claw to commit to its grab,
steps south, and strikes the left claw as it lowers again.
The Pile Driver observation includes active generator count, remaining
darkness, and the purification shadow's position, current state, target
generator, and collider cooldown. A shadow shot counts when it imparts
knockback.

Clips play at normal speed. Most start at the first action caption in the
measured segment and run for up to a minute. Full-battle clips use excerpts
from across the encounter.
The ledger recipes and reviewed endpoints are listed in [Pilot coverage
recipes](coverage.md).

## Take one action at a time

Open the pilot with `render: true` to examine the current frame and typed
state together. Each call to `run` starts from the battery, replays recorded
inputs, and resumes the current checkpoints, captions and measurements.

```js
const host = await openPilot({ save, out, render: true });
const room = host.run(function* (p) {
  yield* p.continueSave();
  p.beginSegment();
  return yield* p.inspect({ filename: 'room.png' });
});
const step = host.run(function* (p) {
  return yield* p.act('walk', { x: 1920, z: 896, frames: 60 });
});
```

`inspect` returns terrain, typed observations and the latest zero-based pad
poll at that frame boundary. A headless session reports that a same-tick
image is unavailable. Absent player or terrain values are null, and
unmapped actor or dialog fields may be empty. The separate `screenshot`
helper can still preview a headless frame.

`directionalForce` reports the current native magnitude, angle and
application threshold. Its `player` and `coffin` fields show the signed
X/Z movement contributions the game applied during the latest completed
frame. A null contribution means no push was applied to that actor.

`act` returns the before and after state, observed keypad samples, elapsed
input polls, outcome, stop reason, and gross damage when measuring. Keypad
samples can be fewer than elapsed video frames. The walk stops at a dialogue,
scripted movement lock, scene change, deadline or 15 frames without position
change. Choose `hold` with `{ keys, frames }`, `release` with `{ frames }`,
`face`, `attack` or `interact` with `{ target }`, `dodge` with
`{ direction, frames, dash }`, or `wait` with
`{ event: p => condition, frames }`. A measured single attack reports hit,
miss, or pending for a shot still in flight. The result reports unknown attack
credit outside a measured window.

## Keep a take

A room and a named fight can each cost at most 12% of maximum life rounded
down, roughly one mistake at typical bank-save life. A later heal does not
offset a loss. At least 75% of thrown attacks must connect when the segment
contains attacks. An evasive or escort segment can have zero attacks. Attack
volumes may overlap Django on at most 8% of frames in each room and each
named fight. The default
permits zero healing items and requires Django to survive and every named
objective to finish.

The monitor counts sword combo entries, gun releases, and Solar Trance
strikes from native attack routines. A buffered Sol Flare counts when it
starts another seek. A
connection is a positive collision response to a tracked attack or a change
in a boulder, solar root, or quest barrier observed in its callback. Grenade
explosions inherit credit from the gun release that produced them. Contact
credit and HP loss are measured separately so an absorbed hit counts.
The attack-area
estimate uses native active collision boxes in three axes at the scheduler's
contact pass. It includes powered attacks and the Lun status contact.
Scripted wind, terrain drains, and specialized
effects outside that pass can still cost life. Health-burst item effects are
counted through their native creation path.

For a passing take the harness replays every input poll in mGBA. During the
segment it checks pad state, scene, story, player position, life, energy,
facing, motion, sun and the recipe's extra witnesses at each poll.
`tools/autopilot/tickdiff.mjs` can examine RAM around a discrepancy.
Coverage is taken on a fresh port replay from power-on through the final
recorded frame, including title and Continue. This excludes all rewound play.
The output directory contains `movie.json`, `harness.txt`, `coverage.json`
and `report.json`. The renderer writes kept videos in `build/pilot/video/`
with port audio when the clip runs at normal speed. The title, frame number
and current action appear below the full game image.
Each trial starts under `build/pilot/attempts/`. A failed play gate saves the
trial for inspection. The last kept movie and clip stay available. Run
`replay` on a trial movie to inspect its ROM behavior independently.
Only code, tactics, and recipes belong in Git.
