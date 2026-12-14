# Boss lane: Count, Sabata, Nidhoggr (2026-12-13)

Tags: #readability #bosses #count #sabata #nidhoggr

## Hand-off

* Branch `claude/wk-boss-count-sabata-nidhoggr` (pushed after every step). All units in the
  slice match; the ROM builds `build/boktai3.gba: OK`.
* **Count: done.** One `struct Count` over the new `struct BossActor`; names (`CountMove_*` by
  move slot, `CountAi_*`/`CountReaction_*`/`CountScript_*` controller steps, `Count_*` helpers;
  enums `CountMove`, `CountControllerMode`, `CountAiStep`, `CountReactionStep`,
  `CountScriptStep`, `COUNT_FORM_*` in count.h); unit files renamed, the controller unit is
  `count_controller.c`; `docs/bosses/count.md` (indexed: `tools/docindex.py` now globs
  `docs/bosses/*.md`). Left: `(struct StateActor *)count` casts (the shared inlines take
  `struct StateActor *`, outside the slice) and `(int)&count->animationResource` (the shared
  `SceneActors_StartDirectionalAnimation` prototype takes `int`).
* **Sabata: structure started.** `SabataActorState` is now `struct Sabata` = `struct BossActor`
  + tail (0x174-0xC68). The 0x4E2 byte fieldlab flagged is `targetReached` (set when a path
  point is reached in attacks.c, taken by `Sabata_TakeReachedTarget`, cleared/set by the
  reactions); 0x4E0/0x4E3/0x4E4 are `movementMode`, `pathId`, `pointId` (combat_commands.c picks
  `pathId` at random and sets `movementMode` 3).
  **Next:** fold `struct SabataAttackActor` (sabata_attack_state.h, 14 files) into `struct
  Sabata` with the table below, then `SabataActorImpact` (impact.c), `SabataActorStateOwner`
  (a one-member wrapper: replace `owner->actor.X` by `sabata->X`) and
  `SabataAttackPositionSearch`; then names and `docs/bosses/sabata.md`.
  `build/lane/conv_sabata.py` (not committed; worktree-local) shows the per-function rewrite
  recipe: a member map applied to every pointer declared with the old type in that function.
* **Nidhoggr: structure started.** `GridAttackActor` is now `struct NidhoggrDuel` = `struct
  BossActor` + its own 0x174-0x924. Its 0xE1 (`attackRange`) was the base's `healthRatio`.
  **Next:** the duel's tail names, the other Nidhoggr views (nidhoggr_animation.h, the pools),
  function names (`NidhoggrDuel_UpdateAnimationNineState` and friends need the move table like
  Count's), `docs/bosses/nidhoggr.md`.
* `DepartureActor` (named in the brief) belongs to Vanargand (`include/bosses/vanargand/`), not
  this slice.

### SabataAttackActor -> struct Sabata (offsets checked with tools/struct_views.py)

| Old | New | | Old | New |
|---|---|---|---|---|
| `direction` 0x51 | `base.body.direction` | | `position[4]` 0x54 | `base.body.position` (x y z) |
| `velocity[4]` 0x5C | `base.body.motion` | | `flags` | `base.actionFlags` |
| `phase` 0xA2 | `base.reactionPhase` | | `timer` 0xA4 | `base.reactionTimer` |
| `direction4/8` | `base.animationFacing4/8` | | `state` 0xAA | `base.actionAnimation` |
| `action`, `subaction`, `choice` | `base.actionMode`, `actionIndex`, `actionPhase` | | `pending`, `queued`, `restart` | `base.actionFinished`, `actionEnter`, `actionChanged` |
| `finished`, `special` | `base.animationFinished`, `base.locked` | | `actionTimer` | `base.actionTimer` |
| `requestedDirection` | `base.playerBearings[0]` | | `callback` 0x104 | `base.actionTryUpdate` |
| `target` | `base.players[0]` | | `positionSource` | `base.playerPositions[0]` |
| `alternateDirection` | `base.savedFacing` | | `receiver` (PileDriverReceiver) 0x118 | `base.messages.queue` (types differ: PileDriverCommand vs SceneEventCommand) |
| `collider` 0x178 | `attackCollider` | | `destination` s16[4] | `destination` (ContactPosition) |
| `animationState[0x20]` 0x2AC | `animationResource` | | `animation` 0x2CC | `graphics` |
| `effect[0x138]` 0x32C | `effect`, `shadow`, ... | | `activityTimer` 0x46A | `lastDamage` (decide) |
| `impactDirection`, `speed` | `direction`, `hitParameter` (decide) | | `projectileParameters` 0x488 | new member over `unknown488` |
| `transition`, `previousChoice`, `decisionMode`, `decisionIndex` 0x4E8 | `request`, `requestedVariant`, `requestMode`, `requestPhase` (decide) | | `activity` 0x4F0 | `hitstun` (decide) |
| `projectilePower` 0x4F8 | new member | | `parameter` 0x4FC | `hazardParameter` |
| `sequenceTimer/Mode/Shift` 0x504 | `paletteTimer/Mode/Shift` | | `sequenceLength` 0x508 | new member |
| `sequenceBuffer[0x600]` | `effectPalettes[3][256]` | | `palette[16]` 0xC00 | `paletteData` |
| `pathPosition[8]` 0xC20 | `movementTarget` | | `scripts[1]` 0xC60 | `summons` (decide; indexed by `decisionMode`) |

## The boss base

`include/bosses/boss_actor.h` (new): `struct BossActor`, the first 0x174 bytes of every boss
that registers in `SceneActors_Register` (slots 0 Count, 1 Hresvelgr, 2 Sabata, 3 Nidhoggr's
duel actor, 4 Ratatosk, 5 Vanargand). Evidence: the shared code in `src/scene/actor/scene_actors.c`
writes only offsets 0x48-0x174; Ratatosk, Vanargand, Hresvelgr and Count all place their own
members from 0x174 (Count's player count, Vanargand's `coordinates`, Hresvelgr's animation
resource). Up to 0x174 the names are `struct StateActor`'s, so a boss can read its base
through either type.

## SceneGraphicsActor vs StateActor: which is true

| Offset | Old views | Settled | Evidence |
|---|---|---|---|
| 0x00 | StateActor: NPC state bytes | `struct Task` | `Count_Create`: `Task_Create(8, 0xA10)` |
| 0x48 | flat body fields / `SceneActorBody` | `struct SceneActorBody body` | `SceneActors_Initialize` calls `SceneBody_Init(SceneActors_Body(actor))` at 0x48 |
| 0xBC, 0xC0 | `unkBC` / reward, reaction flags | `hitStatRewardFlags`, `hitReactionFlags` | `SceneActorGraphics_OnDamageContact` copies the source collider's `statRewardFlags`, `reactionFlags`; Nidhoggr and Sabata do the same |
| 0xC8, 0xCC | `unkC8`, `requestedAngle` / `playerDistances[]`, `playerBearings[]` | one entry of each | `Count_UpdateFrame` writes them per player; the next member starts at 0xCD/0xD0, so only one player fits |
| 0x10C, 0x110 | `players[1]`, `playerPositions[1]` / `players[1]`, `playerPositions[4]` | one of each | `Count_InitFromScript` stores the player at 0x10C+4i and its position one word later, so a second player would overwrite the first one's position; `savedFacing` (0x114) and the receiver (0x118) follow |
| 0x118 | `receiver2[0x10]` + `unk128[0x24]` | `struct SceneMessageReceiver messages` (0x34) | `SceneMessages_RegisterReceiver(receiver2, id, 4)`; Count reads it as a `SceneEventReceiver`; 0x118+0x34 = 0x14C, the next named member |
| 0x174 | `unk174` / `playerCount` | Count's own `playerCount` | script `P` |
| 0x178, 0x1CC | `bodyDrawable`, `StateActorOverlay` / colliders | `attackCollider`, `hitCollider` (`ContactCollider`) | `SceneActorGraphics_InitializeBody`/`_InitializeOverlay` call `Collider_Init` on them |
| 0x220, 0x240 | `worldPosition` at 0x260 / resource and `AnimSprite` | `animationResource`, `animation` | `worldPosition` is `animation.position` |
| 0x30C-0x33C | `approachMotion[0x20]` + `retreatTarget` / `motion[0x46]` | `struct PolarInterp motion` | `PolarInterpolation_*` on it; `Math_SetMotionPosition` sets its center (script `r`), which the dying Count slides back to |
| 0x38C-0x394 | `effectScale/Mode/Duration`, `resourceId` / `CountPaletteBlend` | `struct CountPaletteBlend blend` | `Count_UpdatePresentation` steps the blend; the "effect" setter starts it |

StateActor's members past 0x174 belong to two other objects (the story characters and an older
reading of the Count); see "Needs a change outside my slice".

## Could not name

* Boss base: `unknown18` (0x18-0x48, no reader), `unkA1` (cleared each frame by the controllers),
  `unknownCD`, `unknownE3`, `unknown115`, `unknown157`, `unknown164`.
* Count: `unknown175`, `unknown382`, `unknown386`, `unknown3BB`, `COUNT_FORM_T` (script `-T`, no
  reader), `patternRow` (read, never written: only the first 8 steps of each pattern run).
* Count moves named from their code only: `CountMove_RestPose`, `_ReleasePose`, `_SpecialPose`,
  `_Anchored`, `_Unmirrored`, `_Blink`, `_FlashAlternating2`, `_ImpactHazard`, `_HazardAttack`.

## Needs a change outside my slice

* `include/npc/story_character/state_actor.h`: StateActor merges three objects. Its boss part
  (0x48-0x174) should become `struct BossActor` (or embed it), and the framework in
  `scene_actors.c` should take `struct BossActor *`; then the Count's
  `(struct Count *)p` downcasts are the only casts left. Names StateActor lacks:
  `hitStatRewardFlags` (0xBC), `hitReactionFlags` (0xC0), `playerDistances` (0xC8),
  `contactHundredths` (0xE2), `messages` (0x118, a `SceneMessageReceiver`).
* `include/bosses/ratatosk/ratatosk.h`, Vanargand and Hresvelgr headers re-describe the same base;
  they can embed `struct BossActor`. Ratatosk's `RatatoskInit_SetDamageHandler`/`SetStateHandler`
  are `BossActor_SetDamageHook`/`SetRequestHook`.
* `include/objects/coffin/tether_presentation.h` includes `bosses/count/count_graphics.h` but uses
  nothing of the Count.

## For the Fable list

* StateActor should stop describing the boss base (and its old Count tail); the framework
  (`scene_actors.c`, `state_actor_action_entry.h`) should take `struct BossActor *`. That touches
  every boss lane at once, so it needs one owner.
* BossActor 0xB6/0xB7: the framework calls them `animationOffset`/`animationMirrored`; the
  Nidhoggr duel passes them to `Anim_SetSequence` as mode and speed. Both may be true (offset
  into the sequence table, mirrored flag); kept the framework's names.
