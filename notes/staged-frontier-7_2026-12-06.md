# Coverage frontier, seventh staged pass: the entered-without-agreement group, 2026-12-06

Tags: #port #coverage #scripts #audio

Continues [the sixth pass](staged-frontier-6_2026-12-06.md) (that name was taken when this lane
started, so this note is the seventh) on branch `claude/wk-stage8` from `origin/main`
(51022f321e, ledger N of [ledger rebuild 4](ledger-rebuild-4_2026-12-06.md)). Verification as
before: `nice -n 10 build/venv/bin/python tools/portcov/rebuild.py -j3 --entry-only --only
'REGEX'` (both engines, strict `portcov-v3` through the close, the enforced controls, credit),
then `stage_gain.py` against the committed `coverage/ledger.tsv`. All figures measured.

## Result (full rebuild after merging `origin/claude/wk-pilot-d` and `origin/main`)

`nice -n 10 build/venv/bin/python tools/portcov/rebuild.py -j4`: 987 recipes (969 before; 18
new: 17 of this lane, `pilot-vanargand-defeat` from wk-pilot-d). Compared with the committed
ledger N row by row and recipe by recipe: **no function lost agreement, no recipe lost credit**;
the only function no longer entered is `ClearModM` (the port fix, below). `staged/F86E` hangs as
it did before. `tools/testbench/staged_outcomes.json` regenerates unchanged.

| C progress group (of 11,810) | Before (N) | After |
|---|---:|---:|
| Agreed, all kinds | 8,677 | **8,776** (+99) |
| Agreed in ordinary play | 7,461 | 7,501 |
| Agreed, staged on both engines | 1,216 | 1,275 |
| Entered, no agreement | 79 | **41** |
| Not entered: stageable | 101 | **75** |
| Not entered: near a save | 474 | **445** |
| Not entered: needs real play | 1,377 | 1,371 |

New credit by recipe: `pilot-vanargand-defeat` 35 (none entered before); this lane 64
(`staged-bat-flock-commands` 15, `staged-story-character-bd3d` 9, `staged-pop-in-sprite` 7,
`staged-scene-stimulus` 5, the seven `staged-defeat-*` 16, the three `staged-fight-*` 6,
`staged-numeric-overlay` 3, `staged-name-entry-cursor` 2, `staged-peer-panel` 1). Of the 99, 37
were in the entered-without-agreement group. BD3D's 9 `StoryCharacter_*` are all credited.

## The 79 entered without agreement: why, and what was done

| Functions | Why agreement failed | Done |
|---:|---|---|
| 1 | `ClearModM`: **a real port difference** (below). The port's MP2K sequencer called the C `ClearModM` where the ROM's assembly calls its own copy | port fixed, test added; it leaves the class (no shipped path reaches the C body during play) |
| 16 | defeat functions of seven script combat tasks (`staged/01A2 3D38 4CD8 5153 F083 F426 FE92`): the staged scenario closes on the hit (or on existence, for the two whose struct names no `health`), the defeat runs one poll or more later | 7 recipes `staged-defeat-*`, outcome `staged-combat-defeats-v1` (the defeat counters gGameState +0x87C/+0x538 the defeat functions raise): all 16 credited |
| 6 | Screamer (2), Ooze (1), loot deposit (3): existence outcomes closing at the poll after the block | `staged-fight-screamer`, `-ooze`, `-loot-deposit` (`staged-field-combat-v1`): 6 credited |
| 3 | numeric overlay: existence outcome; its update runs from the next poll | `staged-numeric-overlay` (`staged-numeric-overlay-v1`: the clock tiles its update draws into BG0 row 15): 3 credited |
| 9 | BD3D story character: existence at 1690, its callbacks run from 1691 | `staged-story-character-bd3d` (`staged-route-npc-v1`: command state 10 -> 2, animation 10 -> 9 -> 3, callback change): 9 credited |
| 2 | name entry cursor moves: existence outcome, input later | `staged-name-entry-cursor` (`staged-name-entry-v1`: selection 0 -> 5 -> 6 -> 11 -> 12): 2 credited |
| 1 | `Wireless_IsSessionActive`: existence outcome, the panel asks after 16 frames | `staged-peer-panel` (`staged-peer-panel-v1`: state timer): 1 credited |
| 8 | scene particle pool (`LinearMote_*`, `ParticleEffectPool_*`, `SceneMovingParticle_AllocateEntry`): entered only by the testbench's direct C calls | none possible: `LinearMote_Create`'s only callers are `LinearMote_CreateDefaultMode` and `LinearMote_CreateWithMode`, which nothing calls (no `bl`, no pointer word). The group is dead code in the ROM; it belongs with "never called" |
| 15 | link record, score and session panels (30AC, 3960, 33FF): port-only (`linkFixture` injects a link session on the port only) | not attempted (needs a link fixture both engines load) |
| 7 + 1 | Mimic contacts (BEF5) and `SceneActorReaction_ApplyCategoryDamage`: port-only (`actor/*` forced damage) | not credited: a Mimic created beside the player in bank 0063 sits at HP 0 and eight strikes enter none of the seven |
| 2 | C281: `StoryCharacter_StartAnimStep`, `MessageActor_WaitForState5D` run 5 polls after the move sequence is destroyed (its exit procedure 5963) | not attempted |
| 1 | `Ivy_OnUpdateIdle` (DB8D): entered at poll 2359, one poll after the staged Sword outcome's last change (2358) | not attempted |
| 7 | auto recipes whose outcome fails a control or is missing (`bank0000-otenko-tutorial-return` 2, `bike-shop-solar-city-loop` 1: outcome holds after the load alone; `lane9-link-unlock-fresh-save` 2: port short of the recorded polls; `lane9-solar-exposure-timestamp` 2: no reviewed outcome, 198,540 polls) | not attempted |

### The real difference: MP2K modulation reset

`port/game/m4a_seq.c` (the port's C stand-in for the SDK's `m4a_1.s`) called the C
`ClearModM` (`src/lib/m4a/m4a.c`, 082310B0) from `ply_lfos`, `ply_mod`, `ply_note` and
`ply_modt`. The ROM's assembly never calls that body: `ply_lfos` (0822FD8C), `ply_mod`
(0822FDA0) and `ply_note` (0822FC7A) call the assembly's own copy at 0822FD64 (same effect), and
the C body is reached only from `m4aMPlayModDepthSet` and `m4aMPlayLFOSpeedSet`. So every port
recipe entered `ClearModM` from poll 613 and the ROM never did.

`ply_modt` also **behaved** differently. ROM 0822F7DC:

    mov ip, lr; bl ld_r3_tp_adr_i; ldrb r0, [r1, #24]; cmp r0, r3; beq done
    strb r3, [r1, #24]; movs r2, #15; ldrb r3, [r1]; orrs r3, r2; strb r3, [r1]
    done: bx ip

It stores the new type and sets both recalculation flags (volume 0x03 and pitch 0x0C); it does
not clear `modM` or `lfoSpeedC`. The port cleared both and set only one flag. Effect: after a
song's MODT command changes the modulation type mid-vibrato, the port restarted the LFO and the
ROM kept it running. Audio only, invisible to the `portcov-v3` projection, which is why the
ledger never flagged it.

Fix (`port/game/m4a_seq.c`, not `port/core/`): a static `clear_modM` mirroring 0822FD64 for the
three callers, and `ply_modt` as the ROM does it. Test: `port/tests/run_m4a_seq.py` (host build
of `m4a_seq.c` with a `ClearModM` stub that counts calls; six cases; case 1 fails on the old
code). Not a bug of the original game, so nothing in `docs/BUGS.md`.

## Stageable functions

| Recipe | Staged | Outcome | New credit (unentered before) |
|---|---|---|---:|
| `staged-bat-flock-commands` | 286F, the bat flock (E534 NAME), a Roaming Object, then the flock's four commands as kind-10 scene messages from DDD0 (types 0, 1, 11, 2: straight advance, launch, convergence, chase of the Roaming Object's body id) | `staged-bat-flock-v1`: flock active, command timer, palette fade, origin, chased id, first bat state 2 -> 7 -> 8 -> 4 and position | 15 (15) |
| `staged-pop-in-sprite` | F3E4 with procedure 1732's options (hidden), Show (166E), Hide (62EB) | `staged-pop-in-sprite-v1`: flags, scale 38..64 over 8 frames each way, update callback | 7 (7) |
| `staged-scene-stimulus` | the stimulus table (794C), a stimulus (1693), exclusion boxes 42617/42618 (1422), one removed (ADB6), all cleared (79EC) | `staged-scene-stimulus-v1`: slot 0 x/id, exclusion slots 0, 13-15 | 5 (5) |

Earlier lanes judged the flock's commands unreachable for want of a kind-10 sender; DDD0
(`Packet_QueueFromScript`) is one. Shipped play still cannot reach them (`docs/BUGS.md` D1).

## Original-game bug found

* **L3** `SceneStimulus_FindExclusionRegionSlot` (0822B9E4): exclusion box slot 0 is never
  used (`-0` reads as "found at 0"), so the table holds 15 boxes, not 16. Entry in
  `docs/BUGS.md`.

## The Vanargand head and command 0xD826

Checked for the coordinator: no shipped GCL issues 0xD826 (every head is created with `-i 1`;
scripts send the head commands 58, 61, 62 and 63, cutscenes 136-139 send 58 and 62). But the
head's motion modes are not script-only: `CoffinBike_StopWithMessage` (08119F9C) sends command
65 (kind 4) to receiver 0x7c56, and `VanargandHead_DispatchPendingCommands` case 65 calls
`VanargandHead_SetMotionMode(actor, 0)`. The ledger already agrees `SetMotionMode` and
`UpdateMotionPhase` in shipped play (`auto/reachability-coffin-bike-fairy-tail`). So the mode
table `gUnk_08613DA8` is live; its unentered phases (17 near a save) need longer play of the
coffin bike fight, not a dead-code entry. Recorded under "Checked, not bugs" in `docs/BUGS.md`.
Three head functions (`sub_081EEEC0`, `sub_081EF12C`, `VanargandHead_ReturnZero`) were already
in "never called".

## Left, and why (hand-off)

* The 41 entered without agreement: the scene particle pool (8) is dead in the ROM and belongs
  with "never called" (needs a never-called proof entry from the ledger tooling, not a recipe);
  the link panels (15) need a link fixture both engines load; Mimic and category damage (8) are
  port-only forced damage, and a staged Mimic sits at HP 0; C281 (2) runs in scene 6079 after
  the fade, so a staged move sequence in bank 0063 never reaches it (a spec was drafted and
  dropped unmeasured); `Ivy_OnUpdateIdle` (1) needs the Sword outcome to close one poll later;
  seven auto-recipe functions need reviewed outcomes or stronger controls.
* Stageable (75) and near a save (445): not ranked further in this lane. The Vanargand head
  phases are the largest near-a-save family with a known shipped path (above).
