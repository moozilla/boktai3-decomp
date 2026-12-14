# Review rv-boss-count-sabata-nidhoggr: the boss base, the Count, 2026-12-13

Tags: #review #readability #bosses #count #sabata #nidhoggr #structs

Independent review of `claude/wk-boss-count-sabata-nidhoggr`
(notes/boss-count-sabata-nidhoggr_2026-12-13.md). Fixes are on
`claude/wk-rv-boss-count-sabata-nidhoggr`, made from that branch. Every unit of
`src/bosses/{count,sabata,nidhoggr}` matches after the fixes (183 units, `tools/check.py`).

## Verdicts

| Item | Verdict | Notes |
|---|---|---|
| `struct BossActor` (include/bosses/boss_actor.h), offsets and sizes | KEEP AND FIX | every offset agrees with the shared code and with the other three bosses; three members fixed (below) |
| BossActor ends at 0x174 (not 0x178) | KEEP | see "0x174 or 0x178" |
| BossActor is a new structure, not RoomActor | KEEP | see "Is it the existing actor base?" |
| `struct Count` replacing the padded `SceneGraphicsActor` | KEEP | SceneGraphicsActor was the true view past 0x174; StateActor's tail there is not the Count |
| `enum CountMove`, `CountControllerMode`, `CountAiStep`, `CountReactionStep`, `CountScriptStep` | KEEP AND FIX | indexes agree with the tables and with a replay; move 5 renamed |
| `patternRow` never written | KEEP, measured | now docs/BUGS.md L58 |
| Sabata `targetReached` (0x4E2) | KEEP | set within 50 units of `destination` (reactions.c) or 5 (attacks.c), taken once by `Sabata_TakeReachedTarget` |
| Nidhoggr duel 0xE1 `attackRange` -> `base.healthRatio` | KEEP AND FIX | true; the two delays it selects were misnamed by distance |
| `tools/docindex.py` glob for `docs/bosses/*.md` | KEEP | the index lists the Count doc; the other boss lanes' docs land there too |
| `docs/bosses/count.md` | KEEP AND FIX | four wrong claims, several gaps; document test 7.5 -> 8 of 8 |
| Count renames (`CountMove_*`, `CountAi_*`, `CountReaction_*`, `CountScript_*`, `Count_*`) | KEEP, three renamed | names below |

## The boss base

### Offsets against all six boss directories

Compared member by member with the shared code (`src/scene/actor/scene_actors.c`, which
writes 0x48-0x174 through `struct StateActor`) and with the other lanes' headers:
`struct Ratatosk` (origin/claude/wk-boss-ratatosk-hresvelgr), `struct HresvelgrTravelActor`
(same branch) and `struct VanargandPairAttack` (origin/claude/wk-boss-vanargand). Every offset
and width agrees. Where the names disagree, BossActor's are the better reading except where
fixed here:

* **0x15C-0x170: fixed.** `SceneActors_SetDamageCallback` passes `&base->damageEffect` to
  `TargetRegistry_RegisterSceneActor` as a `struct MotionTarget *` (0x10 bytes) and stores its
  "kind" argument at 0x16C, which is the collider it registers (Nidhoggr passes
  `&p->damageCollider`). `u32 damageEffect[2]; u8 unknown164[8]; void *damageKind;` became
  `struct MotionTarget damageTarget; struct ContactCollider *damageCollider;`. Ratatosk's
  `damageRegistration[0x10]` already had the size right.
* **0xE1: comment fixed.** `healthRatio` is `health << 7 / maxHealth` (out of 128), not out of
  255; 63 or less is below half health. Ratatosk's and Vanargand's headers say 128 correctly.
* **0xB3 `locked`: comment fixed.** It is script keyword `i` in Count, Nidhoggr's duel actor and
  Ratatosk: a cutscene instance (the Count starts in his script controller; moves keep
  `savedFacing`; Nidhoggr and Ratatosk drop the camera request; `SceneActors_FindAvailable`
  skips it). "Keep savedFacing instead of turning" was one consequence, not the meaning. The
  name stays because it is StateActor's; rename both at once (For the Fable list).
* **0x118 `messages`.** A `SceneMessageReceiver` (0x34 bytes, ends at 0x14C, the next member):
  agrees with Ratatosk and Vanargand.
* **0xE4 `effectTimer`.** Hresvelgr reads its low byte as `swayAngle` (a sine index) and
  Ratatosk counts the word up every frame as `presentationFrames`; most likely the same frame
  counter in both (Hresvelgr's writer not checked).
* **0xF0 `eventArguments`.** Hresvelgr's header calls these four words `eventScripts`; they are
  the arguments `SceneActors_RunEventScript` passes after the position (script keyword `A`),
  the scripts are at 0xE8 (`SceneActors_SetEventScripts`).
* **Seventh user.** `VanargandHead_InitFromScript` also calls `SceneActors_Register` (slot from
  its script; `VanargandHead_Create` looks up slot 7) and `SceneActors_Initialize`, so
  `struct DepartureActor` has the same base. Added to the comment.

### 0x174 or 0x178

The two accounts describe the same layout; the other worker's "0x48-0x178" is a padding
boundary, not a measurement. The shared code's last member is `damageCallback` at 0x170
(ends 0x174), and three bosses place a member of their own at 0x174: the Count's
`playerCount` (script `P`), Hresvelgr's animation resource (after `pad115[0x5F]`) and
Vanargand's `backdrop`. Ratatosk's `unknown174[8]` has no reader, so it says nothing either way.
The base is 0x174 bytes.

### Is it the existing actor base?

No. `struct RoomActor` (include/link/session/room_actor.h) is the heap-allocated registry actor of
the room's monsters: no task header, `receiver` at 0x0C, its body at 0x50, health at 0x9C. The
boss base is a task (`Task_Create(8, size)`), body at 0x48. The only other description of the
boss base is the middle of `struct StateActor`, which also describes the story characters'
state table (0x00-0x48, a different object: Kuro and Otenko read `state` at 0x04, which in a
boss is the task's `next` link) and an old reading of the Count past 0x174 (its `variant` at
0x343 is the Count's `floating`, measured below). No NPC reads StateActor between 0x90 and
0x174 except through boss pointers (`WirelessGameMenu_UpdateActiveRound` reads slot 0's
health). So BossActor is the true base, extracted; the truthful end state is StateActor (or a
`BossActor`-typed framework) using it, not BossActor embedding StateActor.

### What the other two boss branches must change to adopt it

`origin/claude/wk-boss-ratatosk-hresvelgr`, `struct Ratatosk`: replace 0x00-0x174 with
`struct BossActor base;`. Member map: `flags` -> `base.actionFlags`; `behaviorFlag` ->
`base.unkA1`; `facing`/`facing8` -> `base.animationFacing4/8`; `unknownB2` ->
`base.animationFinished` (SceneActors_UpdateAnimation writes it); `contactAttack`/`contactFlags`
-> `base.hitStatRewardFlags`/`hitReactionFlags`; `playerDistance` -> `base.playerDistances[0]`;
`requestedAngle` -> `base.playerBearings[0]`; `presentationFrames` -> `base.effectTimer`;
`player`/`playerPosition` -> `base.players[0]`/`playerPositions[0]`; `savedAngle` ->
`base.savedFacing`; `receiver` -> `base.messages`; `attachment` -> `base.attachmentEffect`;
`attachmentParams[2]` -> `base.effectParameter`/`effectDuration`; `unknown154[4]` ->
`ambientParticle`, `intermittentEffect`, `continuousEffect`, `unknown157`;
`damageRegistration` -> `base.damageTarget`; `damageKind` -> `base.damageCollider`. The header
comment's "0x48-0x178" becomes 0x174 and `unknown174[8]` is Ratatosk's own.
`RatatoskInit_SetDamageHandler`/`SetStateHandler` are `BossActor_SetDamageHook`/`SetRequestHook`.
`struct RatatoskMotion` (0x3AC, 0x30 bytes, point at +0x20) is `struct PolarInterp`
(include/link/serial/polar_interpolation.h), as the Count's `motion` is.

Same branch, `struct HresvelgrTravelActor`: `tick` -> `callbackFrame`; `behaviorFlags` (0xA1)
-> `unkA1`; `phase`/`phaseFrame` -> `reactionPhase`/`reactionTimer`; `facing4`/`facing8`;
`requestedAnimation`/`currentAnimation` -> `actionAnimation`/`actionState`; `finished`,
`actionEnter`, `changed` -> `actionFinished`, `actionEnter`, `actionChanged`; `pulse` (0xB2) ->
`animationFinished`; `contactFlags`/`contactAttributes` -> `hitStatRewardFlags`/
`hitReactionFlags`; `targetDistance`/`targetHeading` (0xC8/0xCC) -> `playerDistances[0]`/
`playerBearings[0]`; `swayAngle` (0xE4, u8) -> the low byte of `effectTimer` (a match may need
the byte read kept visible); `eventScripts[4]` (0xF0) -> `eventArguments` (misnamed); `callback`
-> `actionTryUpdate`; `actionRequestCallback` -> `actionReset`; `player`/`origin` ->
`players[0]`/`playerPositions[0]`; `savedHeading` -> `savedFacing`. Its own members begin at
0x174 already.

`origin/claude/wk-boss-vanargand`, `struct VanargandPairAttack`: the names are already
StateActor's; replace 0x00-0x174 with the base. `flags` -> `actionFlags`; `modeInterrupted` ->
`unkA1`; `phase`/`timer` -> `reactionPhase`/`reactionTimer`; `requestedState`/`state` ->
`actionAnimation`/`actionState`; `finished`/`entered`/`stateEntered` -> `actionFinished`/
`actionEnter`/`actionChanged`; `unknownBC[8]` -> the two hit flag words; `targetDistances`/
`targetBearings` -> `playerDistances`/`playerBearings`; `stateCallback`/`callback`/
`modeCallback` -> `actionCallback`/`actionTryUpdate`/`actionReset`; `playerPositions` is
`struct ContactPosition *` there; `receiver` -> `messages`; `damageEffect`, `unknown164`,
`damageReceiver` -> `damageTarget`; `damageKind` -> `damageCollider`. `struct DepartureActor`
(Vanargand's head) should embed the base as well: its scattered names (`stateTimer` 0x90,
`actorFlags` 0x9C, `state, substate, statePhase` 0xAC, `messages` 0x118) are the same members.

## The Count measured

Replay: bank 0013, the movie of `tools/portcov/recipes/pilot-lifeless-town-count.json` turned
into a harness script (each recipe poll a `holdt`), probes on `Count_UpdateController`
(mode, index, phase, requested and running move, health, pattern step, position, `floating`,
flags) and `Count_StepPattern`, a `watch` on +0x3B0. Run 1: the whole movie (the pilot wins, 9
health steps from 503 to 0, defeat 717 frames). Run 2: the movie to poll 5750, then 15,000
frames idle with the player's life frozen.

* Every step requested the move its table says, in modes 0 (AI) and 2 (script): AI wait ->
  1/2, glide -> 3 then 4, bat shot -> 3 then 12, draw back -> 5, dash -> 6, charge slide -> 8,
  impact hazard -> 3 then 13, vanish -> 14, hidden -> 15, reappear -> 16, defeat -> 25 in
  reaction phase 3; script steps 1, 4, 11, 12, 21 -> moves 1, 27, 32, 33, 39.
* Names checked against the body: RISE_OR_LAND toggles `floating` with y +81 / -66 (TRUE);
  GLIDE moves about 1,000 units in 67 frames at constant height (TRUE); DASH about 40 units a
  frame for up to 58 frames until a wall (TRUE); CHARGE_SLIDE a decelerating 200 units after
  each dash (TRUE); VANISH 35 frames, then HIDDEN 656-686 frames, REAPPEAR 9 (TRUE); DEFEAT
  (TRUE); WAIT 90 frames after a bat shot and 150 after the impact hazard (as
  `Count_StartRecovery` says). **LUNGE: RENAME.** In 10 of 10 runs move 5 moved the Count 175-250
  units opposite to the dash that followed: `CountMove_DrawBack` (negative speed along the
  facing for 64 frames). The doc and both enums follow.
* Pattern: 48 steps, row 0 every time, columns 0-7, values 0 0 2 2 1 0 1 4; the watch saw only
  the BIOS clear of the new task block. BUGS L58 (measured).
* Ordinary hits never put him in reaction mode: health fell in nine steps with the controller
  in mode 0 throughout (doc corrected).

## Names changed

| Old | New | Evidence |
|---|---|---|
| `CountMove_Lunge`, `COUNT_MOVE_LUNGE`, `CountAi_Lunge`, `COUNT_AI_LUNGE` | `CountMove_DrawBack`, `COUNT_MOVE_DRAW_BACK`, `CountAi_DrawBack`, `COUNT_AI_DRAW_BACK` | replay (above) and the negative speed |
| `Count_TryQueueCommand` | `Count_TryRequestFlash` | sets `flashRequest` 1 and `queuedFlashFrames`; called by a wireless-game item |
| `Count_QueueDefaultCommand` | `Count_ScriptRequestFlash` | script command D968; keywords `s`/`h` pick request 3/1/2 |
| Count `unknown382` | `windupTremble` | `CountMove_FlashWindup` shakes him while set; no writer |
| Nidhoggr duel `nearAttackDelay`, `farAttackDelay` | `attackRecovery`, `lowHealthAttackRecovery` | `NidhoggrDuel_UpdateAttackAction` picks by `healthRatio < 64` |
| BossActor `damageEffect[2]`, `unknown164`, `damageKind` | `damageTarget` (MotionTarget), `damageCollider` | `SceneActors_SetDamageCallback` |

## Nothing hidden

`tools/concessions.py` over `src/bosses/{count,sabata,nidhoggr}` and their headers: 0 errors,
306 warnings on origin/main and 306 after (same per kind). The per-line diff is renames only
(`overlayCollider` -> `hitCollider`, `actor->` -> `count->`, a helper renamed): no warning
disappeared.

`tools/readability.py --list`, before -> after: Count clean 42 -> 77, minor 63 -> 87, hard 70 ->
11 (59 hard -> minor, 35 minor -> clean); Sabata 12/67/28 -> 42/41/24; Nidhoggr 75/172/45 ->
111/143/38. The worker's Count numbers hold. Read to clean: `Count_UpdateHover`,
`Count_GetSunlight`, `Count_QueueHeal`, `Count_FindPlayerInBox`, `Count_SpawnGrabParticles`,
`CountScript_Absent`, `CountReaction_Shrink`, `Count_DecrementBarrierCount`, `Count_Destroy`,
`Count_TryRequestFlash` (renamed here: "TryQueueCommand" hid what it does). All read cleanly
to a person; most moved because the padded `SceneGraphicsActor` or a numbered name went away,
which is a real change, not a shed token. `Count_OnHit` is clean by the census but keeps two
aliases of one pointer (`count`, `victim`), steering the census does not see.

## Document test

Eight questions, answers verified from the code and the replay: (1) what moves him from the AI
to a reaction; (2) where the dash speed and length live; (3) what picks the next attack;
(4) the kind-0 order and whether it changes; (5) the health-ratio threshold and scale;
(6) sunlight damage; (7) the grab; (8) the defeat in order.

* **Before** (haiku, doc as the worker left it): 7.5 of 8. Q1 half: it could not tell what
  calls `Count_OnDamage` or with which kinds, and took it for the hit collider's callback. Every
  other answer was right but came from the code, not the doc, and it found the doc wrong on the
  guard break (no hit needed), on fight kind 1 (the player's hits do nothing, not his touch),
  silent on the ratio's scale, the grab's heal and the defeat's second script.
* **After** (fresh haiku): 8 of 8, all high confidence. Its remaining errata were fixed too
  (impact-hazard recovery 150; 63/128 is below half; the flash's damage path
  `BackgroundFlash_EmitEffect`; the dash's measured speed; `unknown382`).

## What remains unreadable

* Count, 11 hard: `CountMove_Defeat` (a one-byte `DeathState` struct written through a cast to
  `reactionPhase`, `sub_08027214_Scale`), `CountMove_Grab`, `CountMove_ImpactHazard`,
  `Count_ApplyPendingDamage` (pointer aliases `hp`/`h`, `damagePtr`), `Count_UpdatePresentation`,
  `Count_InitFromScript` (placeholders `v`, `a`, `b`), and the bat and contact-pool functions.
* The `(struct StateActor *)count` casts remain everywhere: the shared inlines take StateActor.
* Sabata still has a second view, `struct SabataAttackActor` (31 uses); the worker's note has the
  member table to fold it.
* `CountReaction_Shrink` / `CountMove_HitShrink` have no exit (from the code only; not reached
  in the replays).

## For the Fable list

* One owner should move `scene_actors.c` and the shared inlines to `struct BossActor *`, cut
  StateActor's 0x48-0x174 (and its wrong Count tail), and rename `locked` (it means "cutscene
  instance") in both at once. Then the three other boss branches adopt the base by the maps
  above.
* L58: what row the Count's pattern was meant to switch to is not in the code; the fix is a
  design guess.
