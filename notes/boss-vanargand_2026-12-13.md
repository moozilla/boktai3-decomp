# boss-vanargand: structures, names and the fight doc for `src/bosses/vanargand/`

Tags: #bosses #vanargand #structs #naming #cleanup

## Hand-off

Branch `claude/wk-boss-vanargand` (pushed, no PR). Every unit in the slice matches
(`tools/check.py`, 302 units). What is done:

* `struct VanargandPairAttack` (the body, 0xF48) opens with `struct Task` and
  `struct SceneActorBody body` at 0x48. 0x18-0x47 is `unused18`: an emulator store watch
  over the prologue fight saw only the task clear. Members 0x90-0x174 follow
  `struct StateActor`. `receiver` is a `SceneMessageReceiver`.
* Embedded structures recovered: `VanargandBackdrop` (0x174), `VanargandHeadSprite` (0x18C:
  animation, resource, anchor, arc end, backdrop fade, charge sprite; proven by
  `Vanargand_InitAnimatedAttachment`, which reaches all of them from one pointer),
  `PositionedArc` (0x2D0). The views `VanargandPairState`, `VanargandTargets`,
  `PositionedVectorEffect` and `PositionedEffectAnimation` are folded into them.
* `struct DepartureActor` (the head chase actor, 0x630) opens with `Task` and `SceneActorBody`.
* Enums: `VanargandState` (32 states), `VanargandActionMode`, `VanargandFightPhase`,
  `VanargandReactionPhase`, `VanargandScriptPhase`, `VanargandAttack`, `VanargandFlags`.
  They are used at the call sites.
* About 85 function renames (state handlers, phase handlers, dispatchers, attack selection,
  backdrop fade), all in `symbols/functions.csv`. Dispatch tables and the attack-row table
  `sVanargandAttackRows` are named and commented. The script parameters are named from their
  keywords (`bodyAttack`, `phaseThresholds`, `phaseScripts`, `stage`, ...). Half fields:
  `hitBearing`, `damageShift`, `specialDefense`, `burstKind`.
* `docs/bosses/VANARGAND.md` explains the fight.

Next, in order:

1. The rest of the partial types: `PendingCommand`, and `VanargandCameraActor`/`ColliderActor`
   (`Vanargand_UpdateCameraOffset`, `Camera_UpdatePlayerBlendOffset`: no C caller, and no known
   struct has members at 0x418 or 0xC8, so their owner is open). Done: `VanargandSpriteGroup` is
   `PositionedArc`, `SceneBackdrop` is `VanargandBackdrop`, `ScreenLayerPair` and the
   `VanargandHead*` views are `DepartureActor` and `ContactCollider`; `SceneComposite`,
   `VanargandAnimatedPart`, `VanargandPartSpriteSlot` and `VanargandTrailPart` are the body,
   head sprite, arc and half.
2. `vanargand_parts.c` (46 agbcc pointer warnings, many `fieldB0`-era casts) and the
   `VanargandCombat_*` half handlers, which carry most of the remaining hard functions.
3. Placeholder locals (`q`, `v`, `a`, `b`) in the hard list
   (`tools/readability.py --list src/bosses/vanargand`). Most `q = p` aliases and literal
   locals are steering: a brute-force pass (inline each one alone, check the match) kept none
   of them. Leave them visible.

Scratch helpers (not committed, `build/vanwork/`): `checkall.py` (all slice units, 3 jobs),
`rename.py --safe OLD NEW` (member-access renamer; it also edits the slice headers without
the safety check, so watch `part->animation`-style collisions), `fnrename.py` (scope rename
plus `git mv`), `flags.py`. Moving a unit file needs its path updated in
`symbols/c_rodata.csv`, or units with static data stop matching.

## Measurements

| | before | after |
| --- | ---: | ---: |
| clean / minor / hard (373 functions, `tools/readability.py --list`) | 115 / 175 / 83 | 212 / 108 / 53 |
| `tools/concessions.py --summary` | 3 errors, 4,989 warnings | 3 errors, 4,989 warnings |

No steering local was renamed or moved; the census moved because views were folded into
real structures, numbered and placeholder names were replaced, and raw offsets became members.

## Needs a change outside my slice

* The scene-actor core (0x48-0x174) is the same in every boss (Ratatosk, Hresvelgr, Sabata,
  Nidhoggr, the Count all open with an unknown 0x48 prefix). It belongs in one shared struct
  in `include/npc/story_character/state_actor.h` that each boss embeds after `struct Task`.
  The Vanargand body spells it out member by member until then.
* `StateActor.receiver2` should be `struct SceneMessageReceiver`.
* `SceneVec` and `ContactPosition` have the same layout. Player positions are `SceneVec`,
  body positions are `ContactPosition`, so `Vanargand_GetTargetLateralDistance`,
  `Vanargand_TestProjectedHorizontalRange` and `Vanargand_UpdateTargetDash` each keep one
  incompatible-pointer warning. One type would fix it.
* `SceneBody` and `SceneActorBody` duplicate each other.
* `VanargandHead_DispatchPendingCommands` reads `receiver->pending` entries as
  `PendingCommand` (kind at 6, `s16 args[3]` from 8) because the shared `SceneEventCommand`
  splits 0xA-0xB into two bytes; command 58 reads 0xA as one s16. A union or an `s16 args[]`
  tail in `include/scene/actor/scene_event_types.h` would retire the private view.
* `tools/docindex.py` now also indexes `docs/bosses/*.md` (one line, done here because the
  doc needed it).

## For the Fable list

* `VanargandHeadSprite`'s first argument to `AnimSprite_InitLinked`/`Anim_SetKeyframes` is
  still `(u8 *)&head->animation`, because those engine prototypes take `u8 *`. A typed
  engine prototype would remove the casts.
* `Vanargand_ApplyPendingDamage` keeps `mask = 1; p->flags |= mask` and
  `VanargandAction_CheckInterrupts` keeps `u32 two = 2`: both steer and are left visible.

## Could not name

* `unused18` (0x18-0x47), `unknownBC`, `unknownCD[3]`, `unknownE2`, `unknown115[3]`,
  `unknown157`, `unknown164[4]`, the head's `unknown134[0x10]`, `unknown592[6]`.
* `VanargandFlags` bits 0x20 and 0x80 (set in `vanargand_parts.c`; 0x80 is read by the halves).
* `modeCallback` (0x108).
* The collider's `unknown3C` (shared `ContactCollider`), written by
  `Vanargand_SetPairedMotionParameter`.
* Half action flag 0x10, named "grabbing" with low confidence (`VanargandPair_FindGrabbingHalf`).
* The charge sprite's `unknown78` and `unknown88` (zeroed at init, no reader found).
