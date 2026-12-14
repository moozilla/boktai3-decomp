# Ratatosk

Tags: #bosses #ratatosk

Ratatosk is the whip-and-chakram boss; his cutscene appearances use the same
object in scripted mode. Code:
`src/bosses/ratatosk/` (ROM 081F2DE8-081FC4xx), structure `struct Ratatosk` in
`include/bosses/ratatosk/ratatosk.h` (0xF30 bytes; its first 0x174 bytes are the boss
base, `struct BossActor base`, see `include/bosses/boss_actor.h`), sprite resource FB81 (36
sequences). The game's own hint text (script 979, texts 1872-1886) names three
attacks, Puppeteer, Shadow Puppeteer and Chakram, gives his element as Flame and
his weakness as Frost.

## Objects and how they are created

| Object | Created by | Notes |
|---|---|---|
| `struct Ratatosk` | `Ratatosk_Create` (Task_Create(8, 0xF30)), from the GCL actor registry | Registers itself as scene-actor slot 4 (`SceneActors_GetBySlot(4)` finds it). Script proc 5968 creates the fighting boss (`-l(health,40)` and the other keyword arguments read by `Ratatosk_InitializeFromScript`); proc 1687 creates the cutscene one with `-i 1` (`base.locked`). |
| Sprite | `Ratatosk_InitSprite`, `Ratatosk_InitializeFromScript` | `animationResource` (0x32C) + `animation` (0x34C, `struct AnimSprite`); the palette is copied to `paletteBase`/`paletteNormal`/`paletteAlternate*` for the flash effects (`Ratatosk_RefreshPalette`). |
| Colliders | `Ratatosk_InitHurtCollider`, `Ratatosk_InitWideBodyCollider`, `Ratatosk_InitFrontCollider` and siblings | Five `ContactCollider`s. The wide body collider's callback `Ratatosk_ReflectShot` removes a player projectile that hits it and fires a new one back at the player. The front collider's callback `Ratatosk_OnFrontCollision` sets `frontContact`. `Ratatosk_UpdateCollidersAndPalette` arms and disarms them from `base.actionFlags` each frame. |
| Shadow | `ScaledShadow` member `shadow` | hidden by flag 0x2000000. |
| Particle pools | `Ratatosk_CreateParticlePool` (24 slots), `Ratatosk_CreateAnimatedParticlePool` | sparks, the whip-spin particles (`Ratatosk_SpawnAnimatedParticle`, `Ratatosk_ReleaseAnimatedParticle`). |
| Sun-orb points | `orbPoints[9]`, `targets[4]`, `sunOrbs` | Nine fixed arena points; `Ratatosk_UpdateOrbPointDistancesToSelf`, `Ratatosk_UpdateSunOrbDistancesToSelf` and `Ratatosk_UpdateSunOrbDistancesToPlayer` refresh squared ground distances every 30 frames (`Ratatosk_UpdateAnimatedPosition`). `Ratatosk_ClearOrbPointActive` and `Ratatosk_ClearTargetActive` (called from `OrbitEffect_RemoveSlot`) free a slot. |
| Projectiles and clones | `HomingProjectile_*`, the PlayerClone pool, `Ratatosk_FireTrackingShotSpread` | see the attacks. |

`Ratatosk_Destroy` frees all of it; `Ratatosk_Update` is the task's per-frame
callback.

## State machine

Three levels, all members of the boss base (`p->base`, `struct BossActor`), which the
shared boss code in `src/scene/actor/scene_actors.c` also runs for the Count, Hresvelgr,
Sabata, Nidhoggr's duel actor and Vanargand:

1. `actionMode` (`enum RatatoskMode`) picks a table in `Ratatosk_UpdateBehavior`:
   combat (`Ratatosk_UpdateCombatMode`), inactive (`Ratatosk_UpdateInactiveMode`)
   or scripted (`Ratatosk_UpdateScriptedMode`). `actionIndex` is always 0.
2. `actionPhase` picks the phase handler: `enum RatatoskAttack`,
   `enum RatatoskInactivePhase` or `enum RatatoskScriptedPhase`.
3. A phase handler requests a move by writing `actionAnimation`
   (`enum RatatoskMove`); `Ratatosk_InitRequestedState` starts
   `sRatatoskReactionHandlers[move]` (the inline `Ratatosk_StartReaction`), and the
   running move is `actionState`. A move sets `actionFinished` when done.

### Combat (`actionMode` 0): `Ratatosk_UpdateAttackSelection`

| Phase | Handler | Moves | What happens |
|---|---|---|---|
| DEBUG_VIEWER | `Ratatosk_UpdateDebugMoveViewer` | any | R cycles moves 0..36, L dashes. Never selected in play. |
| FACE_PLAYER | `Ratatosk_UpdateFacePlayer` | IDLE | stand facing the player one loop |
| RELOCATE | `Ratatosk_UpdateRelocate` | STRETCH, DASH | grow tall, dash to `destination` |
| HOMING_RING | `Ratatosk_UpdateHomingRingAttack` | SUMMON_LASH, CHAKRAM, RAISE_RING_FLASH | a ring of homing projectiles around the player; waits for `HomingProjectile_GetActiveCount() == 0` |
| SHADOW_PUPPETEER | `Ratatosk_UpdateShadowPuppeteer` | SUMMON_LASH (clone branch), RAISE_RING_FLASH | player clones; Ratatosk hides (flags 8, 0x10: no body collider, invisible) |
| PUPPETEER | `Ratatosk_UpdatePuppeteer` | VOLLEY, DASH_FOUR_WAY, WHIP (DASH on a miss) | throws a projectile (VOLLEY, `Ratatosk_UpdateProjectileVolley`); if it hit the player (`hitTimer` set to 120 by `SceneProjectile_ConsumeHitEvent`), pulls the player toward the midpoint (`Player_BeginInterpolatedMovement`); rotating the pad past `angleLimit` (script keyword G) breaks free (`Player_EndState25`); otherwise the Dark Whip connects (`Player_ApplyInterpolatedMovement` at `waitTimer` 13). On a miss he dashes to a random path point and throws again, three throws at most. |
| SUN_ORB | `Ratatosk_UpdateSunOrbPlacement` | SUN_ORB_SUMMON, SUN_ORB_RAISE | raise a sun orb at the orb point nearest the player (`hasOrb`) |
| CHAKRAM | `Ratatosk_UpdateChakramAttack` | CHAKRAM x3 | three homing chakram throws (`Ratatosk_UpdateHomingShot`) |
| SUN_ORB_RELOCATION | `Ratatosk_UpdateSunOrbRelocation` | | move the orb |
| TAUNT | `Ratatosk_UpdateTaunt` | WHIP_SPIN | whip spin, song 0x559; entered when flag 0x200000 is set |
| RETREAT | `Ratatosk_UpdateRetreatSequence` | | entered when flag 0x400000 is set |
| REPEATED_RETREAT | `Ratatosk_UpdateRepeatedRetreat` | | |

`Ratatosk_UpdateAttackSelection` runs the handler of `actionPhase`, then, when the
handler has set `sequenceDone`, picks the next attack. After RELOCATE it chooses from a table by
`healthPhase`: {HOMING_RING, PUPPETEER}, then {SHADOW_PUPPETEER, CHAKRAM}, then
{REPEATED_RETREAT, REPEATED_RETREAT, SUN_ORB}. `savedAttack` holds the previous
attack and steers the next choice (for example, no second HOMING_RING straight
after one).

### Inactive (`actionMode` 1): `Ratatosk_UpdateInactiveState`

| Phase | Handler | What happens |
|---|---|---|
| HELD | `Ratatosk_UpdateHeldKnockback` | KNOCKBACK until flag 1 clears, then `interval = 1` and combat FACE_PLAYER |
| WAIT | `Ratatosk_UpdateInactiveWait` | count frames |
| FLINCH | `Ratatosk_UpdateFlinch` | FLINCH |
| FLINCH_RECOVERY | `Ratatosk_UpdateFlinchRecovery` | FLINCH_RECOVERY, then combat FACE_PLAYER |
| EFFECT | `Ratatosk_UpdateStatusEffect` | `SceneActors_ConfigureEffect(5)` for 120 frames, then combat |

### Scripted (`actionMode` 2): `Ratatosk_DispatchSceneCommands`

Scene commands arrive through `base.messages` (0x118). Most set a scripted phase whose
handler (`Ratatosk_Command*`) plays one move and acknowledges the command:

| Command | Phase / action | Command | Phase / action |
|---|---|---|---|
| 0 | STAND (`Ratatosk_CommandStand`) | 12 | DASH (`Ratatosk_CommandDash`, x, y, z) |
| 1 | IDLE (`base.savedFacing`) | 10 | KNOCKBACK |
| 3 | IDLE_EIGHT_WAY | 11 | DEFEAT |
| 4 | STRETCH | 19 | POSE |
| 38 | LASH | 37 / 39 | RAISE_RING (`paletteToggle` 0 / 1) |
| 40 | TWIRL_THEN_IDLE | 41 | GESTURE (`stateParameter`) |
| 42 | POSE_VARIANT | 43 | VANISH_THEN_STAND or APPEAR_THEN_IDLE |
| 7 | FADE_SHAKE_THEN_IDLE | 8 | SHAKE_THEN_STAND |
| 44 | CHAKRAM_POSE | 46 | HURT_POSE |
| 45 | CHAKRAM_POSE_SHORT | 50 | WHIP_SPIN |
| 5 | TURN (`Ratatosk_CommandTurn`) | | |

Commands acting at once: 2 places him, 9 plays an attachment effect
(`Ratatosk_PlayAttachmentEffect`), 15/16 palette effects, 47/48 tracking shots
(`Ratatosk_FireTrackingShotSpread`), 49 sets `shotTarget`.

### Moves

`enum RatatoskMove` in the header lists all 36 with their sprite sequences. The
handlers are `Ratatosk_Move*` where they are pure animations and
`Ratatosk_Update*` where they act (for example `Ratatosk_MoveDash`: polar
interpolation to `destination` over `duration`, afterimages, invulnerable when
`duration <= 32`; `Ratatosk_UpdateRadialSummonAttack`: at frame 57 the homing
ring or the clones).

Measured over a full battle on the ROM (`tools/portcov/recipes/pilot-ratatosk-full-battle.json`,
the struct dumped every tick): STRETCH sets `scaleMode` 1 for the dashes that follow it;
DASH moves him 1,000 to 2,000 units in 33, 65 or 130 frames (`duration` 32, 64, 128);
KNOCKBACK pushes him back about 150 units with flag 1; SUN_ORB_SUMMON is what he plays
during the sun-orb attack, alternating with SUN_ORB_RELOCATION; DEFEAT starts at 0 HP. In
that run the Puppeteer throws all missed, so the attack was three VOLLEY and DASH pairs.

## Damage and defeat

* `base.actionFlags` (0x9C) is per-frame: `Ratatosk_RunStateCallback` (the framework's
  `SceneActors_RunStateCallback`) clears it before the running move, which sets the
  bits it needs again. So flag 1 (held/knocked back) lasts as long as the KNOCKBACK
  move keeps setting it.
* Half health: `SceneActors_UpdateTargetMetrics` (called first in `Ratatosk_Update`)
  recomputes `healthRatio` = health * 128 / maxHealth and sets `lowHealth` when it is
  63 or less. When `lowHealth` changes, `Ratatosk_Update` picks a new `destination`
  (`Ratatosk_GetRandomMovementPoint`) and sets `savedAttack` to RELOCATE. Measured:
  `lowHealth` became 1 at 1,937 of 4,040 HP (ratio 61).
* Hits reach `Ratatosk_OnDamageCollision` (the hurt collider's callback), which
  adds to `frameDamage`; `Ratatosk_ApplyQueuedDamage` applies it once a frame.
* `healthPhase` (the attack pattern) rises to 1 below 11/16 of `maxHealth` and to 2
  below 11/32 (`Ratatosk_ApplyQueuedDamage`); each rise picks a new `destination` and
  sets `savedAttack` to RELOCATE. Measured: phase 1 at 2,681 HP, phase 2 at 1,337 HP
  (thresholds 2,777 and 1,388 for 4,040).
* Hidden (flag 0x10) or with `interruptLock` set, a hit is tripled (unless the
  player is in action 12 or 38) and capped near 500, and starts the KNOCKBACK
  move with flag 1 (`Ratatosk_UpdateKnockbackRecovery`; a lethal hit takes the defeat
  branch instead); `savedCounter`,
  `savedFrame`, `savedAttack` and `savedSequence` keep the interrupted attack.
* Defeat, in order. `Ratatosk_ApplyQueuedDamage`: health clamps to 0, flag 2 is set,
  the DEFEAT move (15, `Ratatosk_UpdateDefeatSequence`) is started directly and
  `Bestiary_UnlockEntry(1)` runs; no damage number. Then the defeat move: on its first
  frame the particle task is killed and the first event script runs (the fighting
  boss only; a `locked` one turns to `base.savedFacing`), sequence 26 and song 0x560 start,
  clones are released (`PlayerClone_BeginActiveReactions`), sun orbs fade
  (`SunOrb_FadeOutAll`) and the battle songs stop. Sparks fly every 16 frames and
  every frame from 136 to 150; at frame 140 song 0x33A and sequence 28. Later frames
  At frame 440 the fighting boss runs the second event script, awards
  `experienceReward` (script keyword X, default 1000) with `Player_AddExperience`,
  unlocks bestiary entry 0x51 and records the defeat (`EnemyDefeats_RecordTotals`,
  `EnemyDefeats_RecordType`);
  then `actionFinished`.
* The flag bits that the colliders read: 4 hurt collider off, 8 no body collider,
  0x10 hidden, 0x40000 translucent, 0x800000 wide colliders, 0x2000000 no shadow.

## Unknowns

* `base.unknown18` after the task header: no access found, and on the ROM nothing
  stores to it except `Task_Create`'s `Memory_Clear` (watched over a full battle, the
  Trinity cutscene, a Dark Fang fight and a 7,000-tick bank run; review note
  `notes/review/rv-boss-ratatosk-hresvelgr_2026-12-13.md`).
* In the base: `stepFlags` (cleared before every behavior step; only Hresvelgr sets bits),
  `unknownCD`, `unknownE3`, `unknown157`. Ratatosk's own: `unknown174`,
  `unknown498`, `unknown4A0`, `unknownCBC` (only cleared), `attackEA8`,
  `unknownE71`.
* Flags 0x20, 0x80000, 0x100000 (set while a sun orb is up) are not settled.
* The shared code still writes the base through `struct StateActor`
  (`include/npc/story_character/state_actor.h`), whose 0x48-0x174 has the same members;
  the Ratatosk units pass `struct Ratatosk *` where it expects one.
