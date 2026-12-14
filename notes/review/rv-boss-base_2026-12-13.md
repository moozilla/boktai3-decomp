# Review: Ratatosk and Hresvelgr on the boss base (rv-boss-base), 2026-12-13

Reviewed `claude/wk-boss-base-ratatosk-hresvelgr` (worker note
`notes/boss-base-ratatosk-hresvelgr_2026-12-13.md`). Fixes are on `claude/wk-rv-boss-base`.
That branch merged origin/main first (batch 158: Sabata and Nidhoggr). The merge had no
textual conflict. No member name of `struct BossActor` changed on main, and the ROM built
`OK` after the merge. Earlier today's review of both bosses
(`rv-boss-ratatosk-hresvelgr_2026-12-13.md`) was not repeated. This review covers only what
the branch changed.

Measurements were made on the ROM in `build/emu/harness`, replaying the recipes'
`keyRuns`. A tick dump covered base 0x90-0xF0, 0x2F0-0x388, `travelSpeed`, `target`, the
body position and the player's 0x2C-0x3C, 0x42 and 0x3A2. Probes were placed on
`Hresvelgr_ApplyContactDamage`, `_OnBodyContact`, `_OnSecondaryContact` and
`Collider_SetAttackProperties`. A store watch covered 0x310-0x327. Five recipes ran from
bank 0023:
* `pilot-hresvelgr-full-battle` (1,019 to 0 HP, 11,951 ticks);
* `pilot-hresvelgr-slam-loop`;
* `pilot-hresvelgr-dark-fang`;
* `pilot-hresvelgr-dark-fang-actions`;
* `hresvelgr-3588-shot-contact` (plus `bank0023-hresvelgr-contact`, which uses tick
  inputs and replayed only the opening).

## Verdicts

| Item | Verdict | Notes |
|---|---|---|
| `struct Ratatosk` embeds `struct BossActor base` | KEEP | Every unit matches. The rewritten names were checked for crossings (below). |
| `struct HresvelgrTravelActor` embeds the base; 18 views folded | KEEP | The folded functions read the same members as before, and the units match. One visible alias remains: `Hresvelgr_SetSideTarget`'s `other = anchor` (the form without it does not match). |
| Hresvelgr own-member names | KEEP AND FIX | Measured below. Two comments were corrected: `renderShake` (a third writer) and `travelSpeed` (the frame count). The hit bookkeeping is marked as read from the code only. |
| `BossActor.unkA1` | RENAME → `stepFlags`, bits named | See (3) below. |
| `Player.unk2D` | RENAME → `facingAngle` | See below. |
| `RATATOSK_SET_FACING` | KEEP, labeled | Its do-while(0) is load-bearing steering that the linter cannot see. See (4) below. |
| Pilot observer, autopilot, test fakes | KEEP | `tools/test_all.py` passes. `tools/portcov/judged.py --check` is clean. |
| `docs/bosses/hresvelgr.md` | KEEP AND FIX | The doc implied that he is hurt by hits. In every recorded fight he is hurt by sunlight or the bite. |
| `docs/bosses/ratatosk.md`, `count.md`, `OBJECT_MODEL.md` | KEEP | `ratatosk.md` and `count.md` now use `stepFlags`. |

## (1) Crossed names

A crossing would be a base member used where the boss's own member was meant. The units
match, so every access reads the same bytes. The question was only whether each old
private name means the same thing as the base name it was mapped to. Each mapped name was
read against its readers:

* `playerBearings[0]`: always "turn to the player" (`_MoveDirectionalAnimation`,
  `_UpdateGroundSlam`, `_UpdateBoundaryBarrage`, ...).
* `playerDistances[0]`: the camera shift and the distance to the player in Ratatosk.
* `actionTryUpdate`: the damage hook (`Hresvelgr_ApplyContactDamage`), installed by
  `SetCallback`.
* `actionReset`: the request hook (`Hresvelgr_ApplyRequestedAction`).
* `hitStatRewardFlags` / `hitReactionFlags`: `a->statRewardFlags` / `a->reactionFlags` in
  both contact callbacks and in Ratatosk's `OnDamageCollision`.
* `effectParameter` / `effectDuration`: the attachment arguments.
* `animationFinished` (Hresvelgr's old `pulse`): the sequence-end tests.

None is crossed. The base names `actionTryUpdate` and `actionReset` are StateActor's and
read oddly for a damage hook and a request hook. That is outside this branch.

## (2) Hresvelgr members, measured (weakest first)

| Member | Verdict | Evidence |
|---|---|---|
| `bodyHitDamage`, `lowerBodyHitDamage`, `bodyHitFlags`, `lowerBodyHitFlags`, `debrisPending`, `sparksPending`, `hitDirection` | NOT MEASURABLE (kept) | In four fights the two contact callbacks never ran (probes at entry). The store watch shows only the clears by `ApplyContactDamage`, `UpdateCollisionPresentation` and the defeat. The names follow the code; the header now says so. |
| `renderShake` | TRUE, comment FIXED | It rises to 8 at the start of FLINCH and FLAGGED_MOTION_BURST (`Hresvelgr_StartMotionBurst`, which the header did not list) and to 6 at each COLLISION_REACTION. It falls 1 per frame in `_UpdateAnimationAndTargets`. The 15 (debris) did not occur. |
| `sunlightCooldown` | TRUE | Set to 60 at each of the 21 health drops of the full battle. Counted down every frame. No two drops were less than 60 frames apart. |
| `attackPower`, `attackKnockback`, `attackInvincibility` | TRUE | The `Collider_SetAttackProperties` probe on the attack collider (+0x1F4) received 5, 40, 0, 0, 60, which are the script's `a` values. |
| `travelSpeed` | TRUE, comment FIXED | When it is set, distance / speed was 40.9-48.6 over 21 travels (moves 2, 24 and 25). The ratio is higher for short travels, where the speed is rounded down. Arrival took 42-45 frames for a straight travel and up to 129 when he must turn first (2 units a frame). |
| `lowerBodyDamageShift`, `bodyDamageShift`, `hitContactHundredths`, `flinchThreshold` | values TRUE | They were 4, 1, 2 and 150 in the fight. A shift of 4 (one sixteenth) and of 1 (half) are plausible. The use as a shift is code-only, since no collider hit occurred. |
| `stepFlags` bits | TRUE | See (3) below. |

Finding: in the recorded fights Hresvelgr never loses health through his colliders.
* In the full battle, all 21 drops of 50 are sunlight hits: `sunLevel` 10 × 5 in
  `ApplyContactDamage`, with `sunlightCooldown` set to 60 at each.
* Dark Fang bites take 100 each through `SceneActors_ApplyDamage` and the damage callback
  (move 36).

Flinches still happen, because sunlight damage counts toward `flinchDamage`. The doc said
"50 per hit", and the before-test model read that as collider hits.

## (3) `unkA1` → `stepFlags`

Every write in the tree was checked (all code is C):
* Count, Sabata, Nidhoggr's duel, Ratatosk, Vanargand and Vanargand's head only clear it,
  before their controller step.
* Hresvelgr sets 1 (`_UpdateRestart`), 2 (the two attack cycles) and 4 (the attack cycles,
  `_MoveCollisionReaction`).
* No other struct in a boss object has a member at 0xA1 (`scope.py fields 0xA1`).

The bits are set by the controller step or by the move it runs, so "step" means "until the
next step". It was renamed in `BossActor` and `StateActor`. Hresvelgr's bits are
`enum HresvelgrStepFlags`:

| Flag | Value | Effect |
|---|---|---|
| SKIP_MOVE | 1 | `_RunStateCallback` marks the restored move finished instead of running it |
| COUNTER | 2 | a hit with stat-reward flags 16 sets 0x04000000 instead of damaging; the cycle answers with the turning charge |
| CENTER_CAMERA | 4 | with flag 0x200000, camera slot 8 goes on the boss instead of between him and the player |

The worker's comment for 4 ("no camera offset") was imprecise.

Measured:
* 2 on 132 ticks in behavior 10 with move TARGET_SEQUENCE.
* 6 on 98 ticks in DIRECTIONAL.
* 4 on 344 ticks of COLLISION_REACTION in the Dark Fang fight.
* 1 did not occur.

`_RunStateCallback` keeps its `u32 one = 1` local. It is a counted const-local warning, and
replacing it with the enum would be a respelling. The readability census moved 6 Hresvelgr
functions and `Ratatosk_UpdateBehavior` back to clean. The only reason they had been flagged
was the placeholder name.

## (4) `RATATOSK_SET_FACING`

The linter sees neither a single-use macro (it has three sites) nor a selector macro. It
does hide steering, measured with `check.py --draft` on `Ratatosk_UpdateTurnToSavedAngle`:

| Form | Result |
|---|---|
| the body in a plain block | MISMATCH |
| the body without the alias | MISMATCH |
| the body inside `do { } while (0)` | MATCH |
| the inline `Ratatosk_SetFacing` in each of the three units | MISMATCH |

Written in the function, that loop is a scored `grouping-loop` error. The macro now carries
a comment saying so. The linter should count a statement macro whose loop is load-bearing.
That needs a compile, like `dead-code`; see the Fable list below.

## `Player.unk2D` → `facingAngle`

* `Player_SaveStateSnapshot` writes it as `((facing + 5) & 7) << 5`.
* In the full battle it took only multiples of 32. It matched the 8-way `facing` at 0x3A4
  by that formula on the 15 ticks sampled.
* It agreed with `atan2(dz, dx)` of the player's step on 2,523 of 2,683 moving ticks.
* Readers: Count, Ratatosk, Sabata and Nidhoggr's hit angles, Kuro and the story NPCs ("is
  the player facing me"), the ghost, and the player's own aiming and projectiles.

The member was renamed in 19 files. All units match.

## Nothing hidden

| Check | Before | After |
|---|---|---|
| `tools/concessions.py`, both boss directories and headers (origin/main → worker) | 0 errors, 191 warnings | 0 errors, 191 warnings, identical per file and kind |
| `tools/concessions.py`, the 36 files this review touched | 0 errors, 292 warnings | 0 errors, 292 warnings |

Readability census, clean/minor/hard (`readability.py --list --class all`):

| Boss | main | worker | after review |
|---|---|---|---|
| Ratatosk | 125/36/11 | 124/37/11 | 126/35/11 |
| Hresvelgr | 152/55/27 | 158/49/27 | 163/45/26 |

The worker's numbers are confirmed. Of the 11 functions the worker moved to clean, these
were read: `_UpdateCameraOffset`, `_IsAngleInModeRange`, `_HasCellOverride`,
`_HasAdjacentOverride`, `_IsNearTarget`, `_SetSideTarget`, `_SelectPlayerAnimation`,
`_InitializeCollider`, `_InitLowerBodyCollider`, `_Update` and `_UpdateAnimationAndTargets`.
They are readable. They moved because a padded private view was replaced by the class, not
because a token was dropped. The exception is `_SetSideTarget`, which keeps a pre-existing
uncounted alias (`other = anchor`). This review's 8 moves to clean are the `stepFlags` and
`facingAngle` names.

## (6) Document test (Hresvelgr; haiku, a fresh agent each time; doc + `src/` + `include/`)

Questions, with the verified answers:

1. **How he loses health in the recorded full battle, how much, and how often.** Sunlight
   in `ApplyContactDamage`: `sunLevel` × 5 (50), at most every 60 frames
   (`sunlightCooldown`), only with no invulnerability or recovery timer running.
2. **Flag 2 of byte 0xA1, and who sets it.** A hit with stat-reward flags exactly 16 is
   countered (0x04000000). It is set by the attack cycles 9 and 10.
3. **Immunity after a flinch.** 60 frames of `recoveryFrames`, colliders off, flicker.
4. **Travel speed.** `Hresvelgr_SetTargetPosition`: distance × 628 / 25600, at least 2.
   About 41 frames.
5. **Sprite shake.** `renderShake`: 15 for debris, 8 from `StartMotionBurst`, 6 from
   COLLISION_REACTION. It counts down in `_UpdateAnimationAndTargets`.
6. **Attack collider values.** Keyword `a`, defaults 50, 80 and 60, handed to the collider
   by `_InitializeCollider` through `Collider_SetAttackProperties`.
7. **Lower body against body.** The cost shifted right by `lowerBodyDamageShift` against
   `bodyDamageShift`. The body's hit is taken first, and only the body throws debris.
8. **The damage callback.** `Hresvelgr_BeginDamageReaction`. Kind 0 goes to phase 3 with
   COLLISION_REACTION, kind 2 to phase 4 with FLAGGED_MOTION_BURST, kind 1 to phase 5 with
   the defeat.

| | Score | Misses |
|---|---|---|
| Before (worker branch) | 7/8 | Q1 answered "collider hits, cost >> shift" and called the 50 uncheckable. The doc's "measured: 50 per hit" misled it. |
| After (this branch) | 8/8 | none |

In the after run, Q2 was read as bit index 2 (value 4, CENTER_CAMERA) and answered
correctly for that reading. The question was ambiguous. The after tester also found that
RANDOM_MOTION_BURST sets the shake to 8, which was missing from the header and the doc;
both now list it. The doc now also explains what `SceneActors_ApplyDamage` does before the
damage callback.

## What remains unreadable or unmeasured

* The collider hit path (`bodyHitDamage` ... `hitDirection`) has never been seen to run. A
  recipe in which the player hits his body with a weapon would settle it.
  `flinchPending` still has no writer.
* `unknown37E`, `unknown380` and `pad624` are unknown.
* The base's `extraHealth` gets Hresvelgr's `lowerBodyDamageShift`, and no reader of
  `extraHealth` exists in the tree. The base name is probably wrong (shared code; not
  renamed).
* `actionTryUpdate` and `actionReset` (StateActor names) read badly for a damage hook and a
  request hook.

## For the Fable list

* The linter should count steering inside statement macros. `RATATOSK_SET_FACING` is a
  measured case: its do-while(0) decides the match in three units. A compile-backed check
  could do this: expand the macro without the loop and see whether the unit still matches.
* Rename the base's hook members (`actionTryUpdate` → `damageHook`, `actionReset` →
  `requestHook`) in `BossActor` and `StateActor` together, in one lane that owns the shared
  code.
