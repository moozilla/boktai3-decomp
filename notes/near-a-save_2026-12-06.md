# Near a save (wk-near1), 2026-12-06

Tags: #port #coverage #pilot #armor

Lane: the "near a save" frontier class (functions reachable from one of the 83 bank saves by
playing a specific behavior state), by ordinary pilot play, largest groups first. Branch
`claude/wk-near1`. Every credit is a strict `portcov-v3` replay with a reviewed closing
outcome that the first-poll, load-only and play-omitted controls reject (`rebuild.py
--entry-only --only`, then `tools/pilot/newly_agreed.py`). Takes meet
`tools/pilot/standards.mjs`; damage and healing are stated per take.

## What clears bit 0 of the Armor flags word (+0xB32)

`Armor_InitFromScript` sets the word to `0x8001`. Bit 0 means "plating intact": every decision
function takes its second branch when it is clear (kind 4 alternates fast mode and launches its
parts with behavior 8; kind 6 and 12 change their charge branch; kind 12 starts the white fade,
behavior 41; kind 8 picks 41 only for kind 14).

The only writer that clears it is action 17, `ActorController_UpdateBounceParticle`
(081841D4), run by behavior 14 (`Armor_UpdateAction17`, index 14 of the behavior table at
0824F014; the earlier note counted the table from 1). Behavior 14 is set in one place,
`Armor_ReceiveColliderContact`:

* a contact that leaves the Armor below its guard threshold `+0xB24` while bit 0 is set (the
  threshold is script keyword `b`, by default half of the maximum health `+0xB1E`; every Armor
  creation procedure, 1628-1639 and 7698, passes half), or
* a contact that empties the guard health while the Armor guards (`flags & 2`).

Dark Fang does not do it. A bite reaches `Armor_ReceiveTargetEvent` (the target registry),
which sets behavior 17 (`Armor_StartAction4`, a stagger) on each bite and behavior 15 when the
grab ends; it never sets 14. Measured on bank 0059: one bite sequence took the Cloud Armor
from 1,920 to 1,005 with the word still `0x0001`; the next sword contact (1,005 to 886) set
behavior 14 and the word became `0x0100`. So the earlier Cloud Armor take kept bit 0 because
it stopped at 1,325 HP, above the threshold of 960.

`tools/pilot/tactics/armor-break.mjs` plays any Armor this way: the sword lookahead until bit 0
clears, a watch window of lookahead avoidance while the broken behaviors run, then the sword
lookahead to the defeat, and a close after the Armor's task is gone (the boss projection lists
the Armor until its death sequence destroys the task; the first Dual Armor recipe reviewed
"absent" 18 frames early and failed its outcome on both engines).

## Armor kinds and where they are

From the creation procedures (`tools/assets/gclview.py 1628 ... 1639 7698`; `bb38` is the kind):

| Kind | Decision | Procedure | Scenes | Note |
|---:|---|---|---|---|
| 0 | `Armor_SelectAlignedAttack` | 1628 | 2803 Bronze, 6465 | |
| 1 | `Armor_SelectTimedAttack` | 1629 | 3095 Iron, 6472 | |
| 2 / 3 | `Armor_UpdateAxisAttackDecision` / `...AlignedAttackDecision` | 1630 / 1631 | 3466 and 5111 Earth, 6479 | 3 when `proc_7699` |
| 4 / 5 | `Armor_UpdateMeleeDecision` / `...CloseCombatDecision` | 1632 / 1633 | 4787 and 5524 Cloud, 6493 | 5 when `proc_7699` |
| 6 / 7 | `...AlignedChargeWithRecovery` / `...WithDistantStrike` | 1634 / 1635 | 4579 and 5392 Flame, 6486 | 7 when `proc_7699` |
| 8 / 9 | `Armor_UpdateTimedAttackMode` / `...FacingDecision` | 1636 / 1637 | 4017 and 5368 Frost | 9 when `proc_7699` |
| 11 | `Armor_UpdateModeAttackDecision` | 1639 | 6260 / 6265 (Black Knight, `r708[0x6f] < 4`), 6528 | |
| 12 / 13 | `...PrimaryBehaviorByFlag` / `...SecondaryBehaviorByFlag` | 1638 / 7698 | 5846 Dual, 8815, 8822 | 13 when `proc_7699` |
| 10, 14, 15 | `...AlignedStrikeDecision`, `...PrimaryBehaviorByInverseFlag`, `...SecondaryBehaviorByInverseFlag` | none | none | no procedure creates them |

`proc_7699` is `gs[0x59e] % 2 == 1 && gs[0x5ac] != 8`: the odd kinds belong to an odd value of
the game-state word at +0x59E (0 on every bank save probed: 0030, 0038, 0042, 0059, 0062), so
they need the NG+ battery. Kinds 10, 14 and 15 have no creator in the script image: their
three decision functions are reachable only through the kind-indexed table at 0824F0CC with an
index no script supplies (data-dependent dead code; not moved, see hand-off).

The Black Knight's room 6260 is behind 6256, reached from 3700 CD42, from 3574 CD24, from
3569 CD24 (bank 0022, Ancient Tree before Hresvelgr); the navigator finds no path to 3569 CD24
from the bank's position, so the route has a precondition not found yet.

## Takes

| Take | Bank | Result | Damage per room | Connected | Attack-area overlap | Healing | Agreeing polls | Newly agreed |
|---|---:|---|---|---|---|---:|---:|---:|
| Dual Armor break | 0062 | Dual Armor (kind 12) broken at 1,071 HP, white fade, defeated | 5931: 0, 5846: 0 | 24/24 | 0/2,921 room frames | 0 | 4,346 recipe | 15 (6 from none, 9 from staged) |
| Cloud Armor break | 0059 | Cloud Armor (kind 4) broken below 960 HP, parts launched, defeated | 5378: 0, 5524: 0 | 20/20 | 0 | 0 | 3,869 recipe | 27 (all from staged) |
| Hresvelgr Dark Fang | 0023 | Hresvelgr defeated by three Dark Fang sequences, story 82 to 83 | 3588: 0, 3583: 0 | 3/3 (Dark Fang) | 0 | 0 | 2,572 recipe | 10 (5 from none, 5 from staged) |

Player life in the Hresvelgr take rises from 145 to 220: that is the trance form's own life
(Black Django), not healing; no item is used. No take accepts damage.

### Cloud Armor break (`pilot-dark-castle-cloud-armor-break`)

Credited through closing poll 3868 (boss type 0x80000004 absent at the close, scene 5524). The
27 functions are the broken kind 4's fast mode and part launch (behavior 8,
`Armor_UpdateDelayedAction12`) and the part stretch, orbit and lunge motions, all formerly
staged only.

### Hresvelgr Dark Fang (`pilot-hresvelgr-dark-fang`)

The first version replayed from the edited battery (`solarBaseline` in the recipe), which
`rebuild.py` classes as staged even though the play is ordinary; the kept take plays from the
raw battery (`rawBattery: true`). Three bite sequences defeat Hresvelgr (1,019 HP); the
story returns Django to scene 3583 at story 83, reviewed with the boss absent. Credited
through closing poll 2571. Newly agreed from none: `Hresvelgr_BeginDamageReaction`,
`ActorAction_WaitThenChangeBehavior`, `HresvelgrState_Hold37`,
`ActorReaction_BeginCollisionPhase`, `Hresvelgr_UpdateFlaggedMotionBurst`; from staged:
`Hresvelgr_SetCosineScaledVelocity`, `Hresvelgr_UpdateSecondaryBehavior`,
`Hresvelgr_UpdateSecondaryMode`, `Hresvelgr_BeginLinkedAnimation`,
`Hresvelgr_PlayDefeatSequence`.

46 of the 66 committed `pilot-*` recipes carry `solarBaseline` (the older segments do not set
`rawBattery`), so everything only they reach is filed as staged. Replaying those segments on
the raw battery would move their functions to ordinary play without new evidence work; that is
outside this lane (no new agreement) and is left for the pilot lane.

### Tried without a take

* Nidhoggr duel (bank 0046) as Black Django: the interior form's body hurts on contact
  (Django knocked back, mode 30, 15 life a touch) before the fang reaches it; the lookahead
  found no safe bite in 1,164 frames of trance. `NidhoggrDuel_OnDamage` stays open.
* Black Knight (kind 11, paired projectiles, behavior 7): route from bank 0022 not found.
* NG+ (odd kinds): bank 0086 continues through the credits to field 6612 with `gs[0x59e]`
  still 0; NG+ needs a clear-data new game, not attempted.
* Flame Armor (kind 6) with the Flame lens, bank 0039: flame contacts do too little damage
  for the contact-boost accumulation (behaviors 25/26/29 need decision phase 3 or 5) within
  the run; abandoned.
* Hresvelgr deeper phases with the sword (bank 0023, 5,000 frames of sword lookahead): six
  swings landed, then Hresvelgr stays airborne (y 832) and the lookahead finds nothing. The
  open states hang off `Hresvelgr_ApplyContactDamage`: a sword contact (`contactSource & 1`)
  while the action animation is 16 (attack cycle state 4) starts
  `Hresvelgr_EmitRandomMotionBurst` (33); four more contacts in 33 set `0x10000000`
  (`Hresvelgr_UpdateTimedPose`); gun contacts (`& 16`) adding past 180 set `0x80000000`.
  `Hresvelgr_UpdateMotionPhase` needs flag `0x100000`, which no C sets.
* Axe (24, bank 0029): its group's held and release controls (`Axe_UpdateDamageSpin`,
  `Axe_ReleaseAndIdle`) run only under a Dark Fang grab, but the 3998 Axe is an event fight
  in which the ability switch does nothing (Select+L leaves the ability at 0, as also in the
  Count's town at bank 0013); at bank 0030 the switch works in 3998 (reached 4006, 3960,
  3967, 3972, 3992) but the Axe is gone. The Axe is created only by scene 3997's script.
* Octopus (`SceneActorReaction_SetMotionMode`, bank 0044, scene 4855): Black Django loses
  about 1 life every 10 frames on the open deck, so `transformWhenSafe` never finds a safe
  trial (1,200 frames). A drain-tolerant fang lookahead would be needed for one function.
* Nidhoggr deck parts (`Nidhoggr_ApplyPartDamage`, bank 0045): three bites connected with
  the cannons, 46 damage, nothing new entered.
* Player sword modifiers (Player group F5EB, 41): the weapon hit callbacks come from the
  sword descriptor table at 08E6092C (modifier kinds 6 Frost, 7 Cloud on swords 31, 32, 40,
  41; kind 3 on none). Banks 0062, 0070, 0078 and 0085 hold swords 3, 26, 11, 9, 14 and 6
  only.
* Vanargand head (16) and the duel's locked variants (Grid attack, 21): script-selected
  states (`VanargandHead_SetMotionModeFromScript`; keyword 0x44 in procs 4339, 4862, 6425),
  not pad problems.

### Dual Armor break (`pilot-dark-castle-dual-armor-break`)

`rebuild.py --entry-only --only dual-armor-break`: port pass, ROM match through closing poll
4345, credited (boss type 0x8000000C at 2,256 HP at poll 1999, absent at the close; scene 5846,
story 168, life 351). Newly agreed from none: `Armor_UpdateWhiteFadeSequence`,
`Armor_StartSlowWhiteFade`, `ActorPalette_FadeWhite`, `SceneCombatActor_ResetAttackMode`,
`ActorController_UpdateLayeredAnimationTransition`, `DirectionalActor_UpdateSequence`. From
staged to ordinary: `Armor_UpdateTimedAttackMode`, `Armor_UpdateAccumulatedBehavior`,
`Armor_UpdateAxisChase`, `Armor_UpdateTrackingAction44`, `Armor_UpdatePlayerAlignmentAction25`
and `...45`, `Armor_UpdateWalkFastWithTrailEffect`, `Armor_UpdateRunWithTrailEffect`,
`SceneActor_SpawnSpriteEffect`.

## Dead code: `Clock_WaitCycles`

`tools/portcov/dead_code.py` groups may now name guarded call sites: callers outside the group
whose calls sit behind a reviewed condition that never holds. The ROM check allows exactly the
listed number of references from each and none from anywhere else (unit test
`test_dead_code_guarded_caller_needs_the_reviewed_count`). Group "RTC retry wait" holds
`Clock_WaitCycles`; its three callers each retry an SIIRTC call only after it returns 0, which
happens only while `gRtcProtected` is held, and each call follows `Rtc_Initialize`, which clears
it. docs/BUGS.md D5 now covers all three callers.

## Ledger rebuild and counts

Full rebuild (`rebuild.py -j4 --entry-only --compare HEAD`, under `nice`, 1,011 recipes, 41
minutes) against the committed tables: **no function lost credit** (no row's agreement kind
went down); 52 rose (11 from none to ordinary, 41 from staged to ordinary). The 16 recipes that
hang on the ROM (`staged/0BFE`, `staged/3A31`, `actor/F86E`, ...) carry no credit in the
committed tables either.

| | Before (committed) | After |
|---|---:|---:|
| Agreed, ordinary play | 7,577 | 7,629 |
| Agreed, staged | 1,262 | 1,221 |
| Agreed, all | 8,839 | 8,850 |
| Near a save | 485 | 479 |
| Needs real play | 1,331 | 1,325 |
| Never called | 740 | 741 (`Clock_WaitCycles`) |

By group (newly agreed from none / moved staged to ordinary): Armor 6 / 36 (Dual 6 / 9, Cloud
0 / 27), Hresvelgr 5 / 5.

## Yields and the stopping rule

Lane from 17:59. First worker-hour (to about 18:59): 11 functions newly agreed (52 counting the
staged ones now in ordinary play), so about 11 per worker-hour, just over the threshold of 10.
The next 10 minutes of exploration (Axe, Octopus, Count, Hresvelgr sword, deck fang, sword
modifiers) added none. The remaining near-a-save groups each need either a new tactic for one
or two functions (drain-tolerant Dark Fang outdoors), a script-selected state (Vanargand head,
duel variants), NG+ data (odd Armor kinds) or an unfound route (Black Knight), so the next lane
is expected below 10 per worker-hour: by DONE.md's rule this class is at its close once one
more lane confirms it.

## Hand-off

* Done and pushed: Dual Armor, Cloud Armor and Hresvelgr takes (recipes credited), the Armor
  plating finding and kinds table, `Clock_WaitCycles` proven dead (BUGS D5), BUGS D6 (Armor
  kinds 10, 14, 15 never created), regenerated `coverage/*`.
* Port-vs-ROM differences found: none (every take matched at every poll).
* Next, in order of expected yield: (1) Hresvelgr sword contacts during attack-cycle
  animation 16 (see "Tried without a take"), starting from the `hresvelgr-defeat` choreography
  on the raw battery; (2) a drain-tolerant fang lookahead (compare against a do-nothing trial)
  for `SceneActorReaction_SetMotionMode` and other target-registry callbacks outdoors;
  (3) the Black Knight route (3569 CD24 from bank 0022's position); (4) replaying the 46
  `solarBaseline` pilot recipes on the raw battery (staged to ordinary, pilot lane).
* Scratch scripts in `build/near1/` (not committed): `probe-banks.mjs`, `probe-swords.mjs`,
  `gain.mjs` (port-only gain of a movie against the ledger), `gclcallers.py` (GCL procedures
  whose text matches a pattern), `compare.py` (agreement kinds, committed vs new ledger).
