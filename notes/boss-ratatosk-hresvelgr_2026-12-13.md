# boss-ratatosk-hresvelgr lane, 2026-12-13

Tags: #bosses #ratatosk #hresvelgr

## Hand-off

Branch `claude/wk-boss-ratatosk-hresvelgr` (pushed, no PR). Every unit in
`src/bosses/ratatosk/` matches; the combined ROM builds (`build/boktai3.gba: OK`).

Done for Ratatosk:

* `struct Ratatosk` opens with `struct Task` and a 0x30-byte gap nobody touches;
  it embeds its `AnimSpriteResource` + `AnimSprite` (0x32C/0x34C), `ScaledShadow`
  and `SceneMessageReceiver` instead of byte arrays. Three members were
  mislabeled and are fixed: `nearTarget` is `lowHealth`, 0xE2 is
  `contactHundredths` (0xE1 is `healthRatio`), and `animation`/`animationData`
  were swapped.
* Enums `RatatoskMode`, `RatatoskAttack`, `RatatoskInactivePhase`,
  `RatatoskScriptedPhase`, `RatatoskMove` in the header, used at every call site.
* 61 functions renamed (all numbered `State`N / borrowed-prefix names gone).
* `docs/bosses/ratatosk.md` written and listed in `docs/INDEX.md`.
* Census `src/bosses/ratatosk`: before 26 clean / 123 minor / 23 hard; now
  123 / 38 / 11.

Not done:

* Ratatosk: 11 hard functions left (`tools/readability.py --list
  src/bosses/ratatosk --class all | grep hard`): placeholders in
  `Ratatosk_UpdatePuppeteer` (`sum_081F7FD0`, `q`), the sun-orb functions
  (`struct OrbitEffectPosition` view casts), `Ratatosk_UpdateCollidersAndPalette`,
  `Ratatosk_InitializeFromScript` (`attackEA8`, `parameterED2`), the particle
  functions. The view headers in `include/bosses/ratatosk/` (`ratatosk_orb_*`,
  `proximity_*`, `scene_distance_entry_layout.h`, ...) still want folding into
  `struct Ratatosk`.
* No RatatoskFlags enum yet: bit meanings are in the doc's damage section.
* Hresvelgr not started: `HresvelgrTravelActor` (`include/bosses/hresvelgr/
  hresvelgr_travel.h`) opens with `pad0[0x51]`; from the offsets it is a Task
  (0x18), a gap, then the SceneActorBody (direction 0x51, position 0x54,
  velocity 0x5C), the same head as Ratatosk. Start there.

Next step: Hresvelgr's head (same recipe as Ratatosk's commit 2d07dd2980), then
its enums and names, then `docs/bosses/hresvelgr.md`.

## Needs a change outside my slice

* A shared boss head. Bytes 0x48-0x178 of Ratatosk, Count, Sabata, Hresvelgr and
  Vanargand are the scene-actor framework's (`src/scene/actor/scene_actors.c`
  sees them as `struct StateActor`, `include/npc/story_character/state_actor.h`).
  Each boss header repeats the member list; one embedded struct would end that.
* `include/engine/engine.h` declares `s32 Callback_InvokeActor(void *, void *)`.
  Several Ratatosk callers only match with `(u8)Callback_InvokeActor(...)`: the
  original returned u8 (a bool). Changing the declaration touches every user.
* `include/bosses/state_actor_action_entry.h` is no longer used by Ratatosk.

## Could not name

`unknown18[0x30]` (no access), `unknownB2`, `unknownCD[3]`, `unknownE3`,
`unknown154[4]`, `unknown174[8]`, `unknown498`, `unknown4A0`, `unknownCB8`,
`unknownCBC` (only cleared), `unknownCC4`, `unknownE71` (cleared with the damage
queue), `attackEA8`, `parameterED2` (script keyword X, default 1000); flags
0x20, 0x80000, 0x100000. The last two arguments of
`Ratatosk_PlayAttachmentEffect` are named `scaleX`/`scaleY` provisionally.

## For the Fable list

* `Ratatosk_RemoveAnimation` returns `u32` with no return statement (the value
  is Anim_Remove's leftover r0); the fix is under `UBFIX`. Should it be `void`
  once a matching form is found?
* `Ratatosk_UpdateOrbPointDistancesToSelf` walks the point and its distance with
  two pointers that step one `struct RatatoskSlot` each; one pointer does not
  match. Is that how the authors wrote it, or a sign of a different slot layout?
* `Ratatosk_UpdateHeldKnockback` needs `struct Ratatosk *self = actor;` for one
  store to match.
* Move names 20-36 (poses, gestures) are named from the sprite sequences alone;
  the cutscenes that use them would settle better names.
