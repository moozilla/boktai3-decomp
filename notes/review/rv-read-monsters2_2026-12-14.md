# Review rv-read-monsters2, 2026-12-14

Independent review of lane read-monsters2 (`claude/wk-read-monsters2`, note
`notes/read-monsters2_2026-12-14.md`, document `docs/subsystems/monsters.md` sections Crow,
Mimic, Ghoul, Bat, Bee, Sword). Branch `claude/wk-rv-read-monsters2`, cut from the worker's
branch; no PR.

## 1. Merge with main (batch 164)

Four conflicts (`bee.c`, `crow.c`, `mimic.c`, `octopus.c`), all where the worker's names met
main's `gPlayers[n]->position` -> `gPlayers[n]->body.position` and `SceneVec` ->
`ContactPosition`. Resolved by keeping the worker's side and applying main's renames; the
`Crow_Dive` copy lost its `(struct ContactPosition *)` view, as on main. `make`:
`build/boktai3.gba: OK`; `tools/test_all.py` passed. Pushed as 484d00aca8.

## 2. File and unit moves

| Item | Verdict | Evidence |
|---|---|---|
| `bat_restore.c` -> `ghoul_reactions.c`, `Bat_*` -> `Ghoul_*` | KEEP | Statically, the seven functions are referenced only from `Ghoul_Init`, `Ghoul_RiseAfterHiding` and `Ghoul_UpdateProbeApproach`; `Bat_Init` installs `Bat_UpdateStagger` / `Bat_UpdateDefeatBlink` instead. Measured (probes on all seven entry points plus `Ghoul_Update` and `Bat_OnUpdate`): `staged-registry-ghoul` ran `Ghoul_Revive` (80 calls) and `Ghoul_UpdateDefeat` (59), `pilot-white-forest-ghoul` ran `Ghoul_UpdateDefeat` (44), always with r0 = the Ghoul; `staged-registry-bat` ran 1,582 Bat updates and none of the seven. A Bat hit was not reached in any recipe, so the "never for a Bat" half rests on the install tables. |
| Sword tail of `ivy.c` -> `sword/sword_task.c` | KEEP | `tools/unit_files.py`: `ivy.c` ends at `Ivy_Create`, `sword_task.c` is the contiguous run 080F1C08..080F2700 that follows; its functions are referenced only from `src/monsters/sword/`. |
| 17 files + `phase_object.h` -> `src/monsters/sword/`, 69 `Sword_*` renames | KEEP | `reorg.py --check`: 0 paths; `judged.py --check`: exit 0; no removed name is still used by a tool (`demake/pack.py`, `cutscene_steps.py`, pilot segments: scanned every tracked file for the 146 removed names; the hits are PROGRESS.json, rename logs and comments). One pre-existing filename mismatch left alone: `Sword_HandleUnusedComponentState.c` defines `Sword_UpdateInactiveComponent` (the old name is a key in coverage/notes tables). |
| `tools/subsystems.py --regroup` | clean for monsters | The only rows it rewrites are Player rows from batch 164's renames (committed here). |

## 3. Names re-measured

(in progress)

## 4. Nothing hidden

* Linter, whole tree, worker base c7db374ab3 vs worker tip: 4,685 -> 4,684 warnings in this
  count (the worker's 5,006 -> 5,005 counts the same delta). Every other change is the same
  warning respelled by a rename. The one that went: `crow.c` had two identical one-use flag
  tests, `Crow_TestAnimationFlags(state, 4)` and `Crow_TestFlagsValue(body->flags, mask)`
  (two `single-use-predicate` warnings); the worker merged them into one
  `Crow_TestFlags(struct Crow *, mask)` used at both sites, which draws one `literal-param`
  instead. Both test `Crow.flags`; a real dedupe, not a hidden concession.
* `Dog_UpdateGetUp` clean -> minor: dog.c had to include the Mimic enums because the first
  five Mimic actions (`Mimic_WaitClosed` .. `Mimic_Land`, 080E6848..080E6E08) sat at the end
  of `dog.c`, reading `struct Mimic` through views (`struct Dog *`, `struct MimicHomeView`).
  Not a truthful dependency: the Dog code never uses a Mimic value, and the five functions are
  contiguous with `mimic.c`. Fixed: they moved to the head of `mimic.c` (a unit is a
  contiguous run, so both units stay legal), now take `struct ChaseActor *` and read `struct
  Mimic` (the `struct Dog *` parameter and `MimicHomeView` are gone), and `mimic_states.h`
  is folded back into `mimic.h`. `dog.c` and `mimic.c` match; `Dog_UpdateGetUp` is clean
  again. Linter on dog.c + mimic.c + mimic.h: 164 -> 164, none new.
  Census dog + mimic: 44/23/42 -> 45/21/43 (clean/minor/hard). The extra hard is
  `Mimic_RecoverFromHit`: including `scene_actor_chase.h` (for `Chase_TakeArrived`) lets the
  census see the padded `SceneActorChaseTarget` view inside the shared
  `SceneActorChase_TrackPlayer` helper. The code is unchanged; the steering was already there.
  One view remains in `Mimic_Land`: `((struct ChaseFlags40 *)flags)->bits &= ~bit` (the s16
  bitfield store is what matches).

## 5. Document test

(in progress)
