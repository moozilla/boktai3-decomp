# Boss lane: Count, Sabata, Nidhoggr (2026-12-13)

Tags: #readability #bosses #count #sabata #nidhoggr

## Hand-off

* Branch `claude/wk-boss-count-sabata-nidhoggr` (pushed after every step).
* **Done:** Count structure (one `struct Count` over the new `struct BossActor`); Count names
  (`CountMove_*` by move slot, `CountAi_*`/`CountReaction_*`/`CountScript_*` controller steps,
  `Count_*` helpers; enums `CountMove`, `CountControllerMode`, `CountAiStep`,
  `CountReactionStep`, `CountScriptStep` in count.h; unit files renamed, the controller unit is
  `count_controller.c`); `docs/bosses/count.md` (indexed: `tools/docindex.py` now globs
  `docs/bosses/*.md`).
* **Count left:** view casts `(struct StateActor *)count` remain because the shared inlines
  take `struct StateActor *` (see "Needs a change outside my slice"); `(int)&count->animationResource`
  casts follow `SceneActors_StartDirectionalAnimation`'s shared `int` parameter.
* **In progress / next:** Sabata, then Nidhoggr (same recipe: embed `struct BossActor`, name, doc).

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

(filled in as the lane goes)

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

(none yet)
