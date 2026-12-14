# Ratatosk and Hresvelgr adopt the boss base, 2026-12-13

Tags: #bosses #ratatosk #hresvelgr #structs #readability

Lane `boss-base-ratatosk-hresvelgr`, branch `claude/wk-boss-base-ratatosk-hresvelgr` (from
origin/main 8e8b879218).

## Hand-off

Done: `struct Ratatosk` and `struct HresvelgrTravelActor` embed `struct BossActor base`
(include/bosses/boss_actor.h) in place of their spelled-out first 0x174 bytes. Every access was
rewritten from the compiler's "no member named" errors with the member maps of
`notes/review/rv-boss-count-sabata-nidhoggr_2026-12-13.md`, so none was guessed. Hresvelgr's
eighteen private views of the boss are folded into `struct HresvelgrTravelActor`, and what they
knew is now named in the header. All 168 Ratatosk and 228 Hresvelgr units match
(`tools/check.py`; `Hresvelgr_PlayDefeatSequence` cannot be linked alone by check.py,
`__umodsi3`, and is checked by the ROM build). `make -j4` ends `build/boktai3.gba: OK`;
`tools/test_all.py` passes (after updating the autopilot test fakes to the base shape).
No compiler diagnostic was added in either directory
(compared unit by unit with origin/main).

Next step for a successor: rename `BossActor.unkA1` to `stepFlags` (and StateActor's) with the
owner of the shared code; it would turn the six functions that moved to minor or hard back.

## What changed

Ratatosk (`include/bosses/ratatosk/ratatosk.h`, 102 units touched):

* `flags` -> `base.actionFlags`; `behaviorFlag` -> `base.unkA1`; `facing`/`facing8` ->
  `base.animationFacing4/8`; `unknownB2` -> `base.animationFinished`; `contactAttack`/
  `contactFlags` -> `base.hitStatRewardFlags`/`hitReactionFlags`; `playerDistance` ->
  `base.playerDistances[0]`; `requestedAngle` -> `base.playerBearings[0]`;
  `presentationFrames` -> `base.effectTimer`; `player`/`playerPosition` -> `base.players[0]`/
  `playerPositions[0]`; `savedAngle` -> `base.savedFacing`; `receiver` -> `base.messages`;
  `attachment` -> `base.attachmentEffect`; `attachmentParams[0/1]` ->
  `base.effectParameter`/`effectDuration`; `damageRegistration` -> `base.damageTarget`;
  `damageKind` -> `base.damageCollider`; the rest keep their names under `base.`.
* The init's private `RatatoskInit_SetDamageHandler`/`SetStateHandler` are
  `BossActor_SetDamageHook`/`SetRequestHook`; its locals named `base` are `boss` and
  `paletteSource`.
* The five moves installed directly (hit reactions, the defeat) have one prototype in the
  header with their real signature `(struct Ratatosk *, s32 frame)`; four units had declared
  them `(void)`. `Ratatosk_StartReaction` takes that type and casts once to the base's.
* `Ratatosk_Create` uses the type (`sizeof(struct Ratatosk)`, `u32 id` as the Count's).
* Kept: `RATATOSK_SET_FACING` (ratatosk_facing.h). Replacing it with the inline
  `Ratatosk_SetFacing` in its three units does not match (the macro's `__typeof__` copy
  allocates differently); its body now reads the base.

Hresvelgr (`include/bosses/hresvelgr/hresvelgr_travel.h`):

* Base map: `tick` -> `callbackFrame`; `behaviorFlags` -> `unkA1`; `phase`/`phaseFrame` ->
  `reactionPhase`/`reactionTimer`; `facing4/8` -> `animationFacing4/8`;
  `requestedAnimation`/`currentAnimation` -> `actionAnimation`/`actionState`; `finished`,
  `changed`, `pulse` -> `actionFinished`, `actionChanged`, `animationFinished`;
  `contactFlags`/`contactAttributes` -> the two hit flag words; `targetDistance`/
  `targetHeading` (0xC8/0xCC) -> `playerDistances[0]`/`playerBearings[0]`; `swayAngle` ->
  `effectTimer`; `eventScripts` -> `eventArguments`; `callback` -> `actionTryUpdate`;
  `actionRequestCallback` -> `actionReset`; `player`/`origin` -> `players[0]`/
  `playerPositions[0]`; `savedHeading` -> `savedFacing`.
* 0xE4: three names (`effectTimer`, Ratatosk's `presentationFrames`, Hresvelgr's
  `swayAngle`, and a fourth, `ticks`, in `Hresvelgr_Update`'s view). Settled on the base's
  `effectTimer`: every boss counts it once a frame (Hresvelgr in `Hresvelgr_Update`).
  Hresvelgr's sway reads its low byte as a sine angle; the read stays `(u8)` (a word read
  does not match, and the byte is what the sine table wants).
* Views folded (the unit's own padded struct replaced by the class): `struct Hresvelgr` in
  `Hresvelgr_DispatchSceneMessages`, `_HasCellOverride`, `_HasAdjacentOverride`,
  `_InitializeCollider`, `_OnBodyContact`, `_OnSecondaryContact`, `_InitializeRadialOffsets`,
  `_SelectPlayerAnimation`, `_UpdateAnimationAndTargets`; `ActorReaction`
  (`Hresvelgr_Update`); `ColliderActor` (`_InitLowerBodyCollider`, `_UpdateCameraOffset`);
  `OffsetActor` (`_StepTowardTarget`); `SceneMover` (`_IsNearTarget`, `_SetSideTarget`);
  `DirectionGate` (`_IsAngleInModeRange`); `Actor` (`_UpdateTravel`); `HresvelgrDamage`
  and `DamageTransform` (`_ApplyContactDamage`). The `Trigger` view is the base's
  `messages.queue`; the command view is `struct HresvelgrCommand`, the same shape as
  Ratatosk's `RatatoskCommand` (both are `SceneEventCommand` with an `s16 args[]` tail).
* Own members named from those views, each from its readers and writers:

| Offset | Old | New | Evidence |
|---|---|---|---|
| 0x310 | `reactionStage` | `renderShake` | `_UpdateAnimationAndTargets` jitters the sprite while it counts down; set 15 with debris, 6 by `_MoveCollisionReaction` |
| 0x31A | `pad31A` | `sunlightCooldown` | 60 after a `sunLevel * 5` hit (`_ApplyContactDamage`) |
| 0x31C-0x322 | `motionX..W` | `bodyHitDamage`, `lowerBodyHitDamage`, `bodyHitFlags`, `lowerBodyHitFlags` | written by the two body-collider callbacks, taken and cleared by `_ApplyContactDamage`; `Hresvelgr_ClearMotion` is `Hresvelgr_ClearPendingHits` |
| 0x326-0x32A | `pad326` | `debrisPending`, `sparksPending`, `flinchPending`, `hitDirection` | same functions |
| 0x358-0x35C | `unknown358..35C` | `attackPower`, `attackKnockback`, `attackInvincibility` | keyword `a`; `Collider_SetAttackProperties` parameters |
| 0x376/0x378 | `lowerBodyDamage`/`bodyDamage` | `lowerBodyDamageShift`/`bodyDamageShift` | the callbacks shift the hit's cost right by them |
| 0x37A | `unknown37A` | `hitContactHundredths` | `PlayerStats_AddContactHundredths` after the base's |
| 0x38A | `travel` | `travelSpeed` (u16) | `_UpdateTravel` uses it as speed and arrival radius; `SetTravelTime` was `SetTravelSpeed` |

  Types changed to what the readers load: `flinchThreshold` and `hitContactHundredths` s16,
  the four hit words u16, `travelSpeed` u16. The hit palette is `normalPalette[7]` (bank
  0x2F7); `_SelectPlayerAnimation` copies the player's palette into rows 13-15.
* `base.unkA1` is not unused in Hresvelgr: bit 1 makes `_RunStateCallback` skip the move a
  frame after `_UpdateRestart`, bit 2 (set by the attack cycles) turns a hit with stat-reward
  flags 16 into a counter (flag 0x04000000), bit 4 keeps the camera off the boss. Comments in
  the Hresvelgr header and in `boss_actor.h` (comment only) say so.
* Docs: `docs/bosses/ratatosk.md`, `docs/bosses/hresvelgr.md` (base vocabulary, the hit
  bookkeeping, keyword `a`), `docs/OBJECT_MODEL.md` ("The boss base", the open question
  answered), `docs/BUGS.md` N19 wording. Tools: `tools/pilot/observe.mjs` (both bosses read
  `base.`; Hresvelgr's position was `h.position`, which did not exist, now
  `base.body.position`), `tools/autopilot/lib/hresvelgr.js`. No function or data symbol was
  renamed, so `symbols/` is unchanged; `tools/portcov/judged.py --check` passes.

## Measured

Linter (`tools/concessions.py` over each directory and its headers): Ratatosk 0 errors, 92
warnings before and after; Hresvelgr 0 errors, 99 before and after. The per-line diff is
renames only (`p->player` to `p->base.players[0]` and the like): no warning disappeared or
appeared.

Census (`tools/readability.py --list`, clean/minor/hard):

* Ratatosk: 125/36/11 -> 124/37/11. One clean -> minor: `Ratatosk_UpdateBehavior` now reads
  `base.unkA1` (was `behaviorFlag`, an unfounded name).
* Hresvelgr: 152/55/27 -> 158/49/27. 11 minor -> clean (the folded views:
  `_HasCellOverride`, `_HasAdjacentOverride`, `_InitLowerBodyCollider`, `_InitializeCollider`,
  `_IsAngleInModeRange`, `_IsNearTarget`, `_SelectPlayerAnimation`, `_SetSideTarget`,
  `_Update`, `_UpdateAnimationAndTargets`, `_UpdateCameraOffset`), 1 hard -> minor
  (`_ApplyContactDamage`), 5 clean -> minor and 1 minor -> hard (`_RunStateCallback`), all
  six only for the placeholder `unkA1` that replaced `behaviorFlags`. That is the base's name
  and outside this lane; the meaning is now documented.

Read to clean: `Hresvelgr_UpdateCameraOffset` (the shift is the high half of the squared player
distance, which the compiler loads as a halfword; the old view hid that as a `camera.shift`
member), `Hresvelgr_IsAngleInModeRange` (the player's bearing against the boss's side),
`Hresvelgr_UpdateAnimationAndTargets`. They read as what they do.

Not checked: no emulator run; the new names rest on the code, not on a replay.
`flinchPending` (0x329) has no writer in C. The doc test was not rerun.

## Could not name

* `unknown37E`, `unknown380` (Hresvelgr), `unknown174`, `unknown498`, `unknown4A0`,
  `unknownCBC`, `attackEA8` (Ratatosk): no reader found beyond what the docs say.

## For the Fable list

* `BossActor.unkA1` should be `stepFlags` (and StateActor's at once): only Hresvelgr sets
  bits, all cleared before every controller step. Renaming it is outside this lane's slice.
* `Hresvelgr_InitializeRadialOffsets` keeps a pre-existing visible steering (the pointer
  built as `i * 8 + (u32)actor` then `+ 0x338`, i.e. `&shotOffsets[i]`); the plain form does
  not match. It also resets six unrelated members, so the name is too narrow.
* A shared `SceneEventCommand` with an `s16 args[]` tail would replace `RatatoskCommand` and
  `HresvelgrCommand` (and Vanargand's `PendingCommand`); it lives in
  `include/scene/actor/scene_event_types.h`, outside the slice.
* The move handlers that use the shared inlines still take `struct StateActor *` (as the
  Count's do) until the shared code moves to `struct BossActor *`.

## Needs a change outside my slice

* `include/bosses/boss_actor.h`: the `unkA1` rename (comment updated only).
* `include/scene/actor/scene_event_types.h`: the command tail (above).
