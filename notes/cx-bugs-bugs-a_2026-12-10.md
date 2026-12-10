# Original-game bug sweep: monsters and bosses

Tags: #bugs #actors

**Review (cxreview2, 2026-12-10).** The IDs below are the lane's. On merge, 13 entries were
dropped (N16, N19, N21, I3, D33, D34, D35, D37, D38, D39, D45, D47, D48), the rest renumbered
to close the gaps, and L10-L26 became L11-L27 (main had taken L10). The ID map and the reasons
are in [cxreview2](review/cxreview2_2026-12-10.md).

## Handoff

The current queue contains 1,296 C units, 2,929 functions and 115,788 source
lines. It was generated with `tools/source_files.py`'s `load_units`, sorted
by first function address, and checked against both source directories. The
stale build queue has 1,082 paths and starts too late. The latest sweep
finished Vanargand and reached Ratatosk's timed pose, unit 1009.
Resume with row 1010 in the ROM-order queue.

## Catalog tally

- U (undefined return): U6, U7.
- N (out-of-range reads or writes): N16, N17, N18, N19, N20, N21, N22.
- I (uninitialized data): I2, I3, I4, I5, I6.
- D (dead code): D31, D32, D33, D34, D35, D36, D37, D38, D39, D40, D41, D42, D43, D44, D45, D46, D47, D48, D49, D50.
- L (logic bugs): L10, L11, L12, L13, L14, L15, L16, L17, L18, L19, L20, L21, L22, L23, L24, L25, L26.
- Updated existing C1 reachability evidence.
- Other classes: zero.

I2 uses a ROM instruction check for the two reads and the box helper. Confirmed
the N16–N18 instruction and table facts against the ROM. Reachability comes
from the script and caller walks described in the entries. Existing coverage
shows the enclosing functions, without operand or branch coverage for these sites.

## Compiler warning inventory

The `dead-code` and `proved-zero` checks ran against all 1,296 units and printed
3 dead-code and 7 proved-zero warnings. This run only selected those two kinds.
Definitions and warnings are reviewed as the ROM-order source sweep reaches them.

- `ContactActor_UpdateRetreat.c:68` (proved-zero): matching C for an unused
  constant load. The low two bits of the fixed random origin 0403B714 are zero.
  The ROM puts the origin in r8 without reading it. The OR expression is a
  decompilation workaround for that leftover, with no game-side bit-setting bug.
  See `notes/review/residue/nat2-bosses-a.tsv`.
- `spider.c:1237` and `spider.c:1277` (proved-zero): both are matching
  workarounds. At 080A403C and 080A403E the ROM directly loads the real
  random table and counter addresses. The retained mask is `(0xF4 << 2) + 0x2F`,
  or 1023. The dead terms only affect
  allocation of those values in the decompilation. At the cooldown test
  the ROM uses only flag 8. See `notes/review/residue/nat2-monsters-b.tsv`.
- `Skeleton_UpdateDefeat.c:346,352,406` (one proved-zero and two dead-code):
  all three are matching workarounds. The three original sound calls use
  immediate song 0xE5 at +0x462 and +0x1E7C, and literal 0x3AD at +0x70E.
  The ROM has no song call using the random table address. See the
  register-allocation breakdown in `notes/review/residue/nat2-monsters-b.tsv`.
- `Sabata_SpawnImpactDebris.c:46` (proved-zero): matching workaround that
  keeps the sine-table load inside the particle loop. The ROM at +0x5A
  loads 086149C4 directly and uses the unadjusted table twice. See the
  loop-hoisting comparison in `notes/review/residue/nat2-bosses-a.tsv`.
- `Hresvelgr_UpdateBoundaryBarrage.c:107` (proved-zero): matching
  workaround. The ROM loads the facing byte at +0x264, shifts it right
  by one, then tests the result without the palette term. The term keeps
  0x2F0 live through the random draw. See
  `notes/review/residue/nat2-bosses-a.tsv`.
- `Hresvelgr_PlayDefeatSequence.c:120` (dead-code): matching workaround.
  The ROM's rising spray at +0x398 has the only motion construction
  call in the function. It uses the tree's live path with lifetime 64.
  The signed-side fallback only shapes register allocation in C.
- The Ratatosk site is still ahead in the queue.

## Checked leads

- The Nidhoggr duel already has N15, D27 and D28 in the catalog. Its target
  pointer overlap shares N18 with the Count. The reserved grid cell has its
  own I3 entry. The projected-display height setter guards a NULL display, so
  the shipped locked duel with `-C 0` is safe on that call.
- Five Count pool slot helpers fall off their non-void declarations
  (`ContactActor_InitializeSlot`, `ContactActor_DestroySlot`,
  `ContactActor_HideSlot`, `CountBats_InitializeSlot`, `CountBats_HideSlot`).
  Each caller ignores the result, so no new undefined result is consumed.
- Clang's supplemental syntax diagnostics ran over the queue with ARM types.
  Three Nidhoggr units have const declaration mismatches under Clang that
  are covered by decision 15. Its automatic diagnostics did not find the
  Count stack reads, which needed caller and ROM inspection.

- C1: parsed all 5,615 populated GCL slots with `gcx.Image` and
  `gclview.block`. Recursively counted 12,734 command nodes. All registry
  keys were constants and none was 60FB or 4E22. The Bat failure remains
  staged only.
- A source argument-count scan against C definitions reported one literal
  arity shortfall across the lane after filtering character-literal false
  positives, the Hresvelgr call already in L2. The scan covers named direct
  C calls and is a lead for the manual pass over function-pointer dispatch.
- Ghost dialogue: traced the effect callback through GCL 1156 and the
  state-2 dispatch. Decoded terrain 0980 for L11. The octant seam is in the
  ROM. The test case uses decoded floor and heading arithmetic.
- Ghost and Lun: drain/follow completion sends behavior 3 to phase 0, the
  five-entry primary table. The shorter drain/follow table belongs to phase 2.
  All four CCD3 forms and all three 680E forms supply a positive `-P` divisor.
- `Ghost_NoOp` (08095574) has no branch reference or embedded ROM word with
  either Thumb address spelling. It is covered by D3's general never-called class.
- Renamed `Spider_HandleUnusedAction` to `Spider_WaitForContactWindup`. It is
  a reachable no-op. The greater-than-16383
  arm of `SceneActorPlacement_SelectPlayerApproach` selects behavior 16,
  whose animation control performs the windup while that no-op runs. The
  Spider unit matched code and data. The review register retained its verdict.
- L12 comes from the power-on `pilot-continuous` controller movie with
  `skipPollFrames` removed from the key stream, the recipe's fixed RTC and
  solar schedule, and `fasttick 8219b24`. A single ROM run under `nice -n 15`
  probed 080A4798, 080A4848, 080A488C, 080A48AA and 080A48BE after
  movie frame 385500. At harness frame 396570 the scan from 080A308A used
  r4=02030E44 for i=0 through 4. The waypoint word was 09800B80. The dot
  product in r1 was −266 and the Z term in r0 was −16 at each 080A488C.
  Thus direction (−10, −1) gives −2314 at the skipped HP DE25 path-1 point 4.
  The full probe window logged 34 scans. Twelve had a repeated candidate with
  a later qualifying waypoint on decoded path 1.
- The same L12 stall occurs in `Vorn_SelectRouteAwayFromTarget` (080B1FA8).
  The complete power-on replay logged seven scans. At harness frames 225297
  and 225530, 080B20B4 compared equal waypoint words 08800380 and then
  repeated the read at 02030760 through index 12. Both entered the random
  path at 080B20E2. HP 6E11 path 3 is the only decoded 13-point path with
  the observed points at indices 2 and 3. Procedure 3191 loads it. A
  second run at 080B2096, 080B20A2 and 080B20A6 measured the dot product
  operands. At frame 225297, point 2 minus actor was (−446, 738), with
  direction (8, −6) and dot −7996. Point 3 then gives −3388. At frame
  225530 the corresponding point-3 result is −5809. The third stall at
  frame 225776 begins at index 6 and has no later qualifying point.
- The Vorn retry byte at context +0x696 is zeroed on animation entry.
  `Vorn_SelectHitRecovery` does not change it. A repository search found
  no other field or literal-offset writes aside from the dead decrement.
  `SceneActor_UpdateDelayedAnimation` reads the adjacent timer and flags.
- Renamed `Vorn_SpawnHazard` at 080B61C4 to
  `Skeleton_SetForwardAttackProperties`. Its four calls all come from
  Skeleton approach actions. The callee only sets properties on the
  already initialized forward attack collider. Both units match code and
  data. The portcoverage judgment register has no entry for the old name.
- The Golem windup calls the dust burst with equal X and Z components.
  The ROM instruction check and frame-zero dispatch support L13. No
  rendered dust comparison was made.
- `Golem_UpdateChargeWindup` clears the contact latch at +0x634 through
  its charge-context view. That field is `pendingEvent` in the Golem view
  and `pendingHits` in the other view. A repeated-slide stale ID would
  require a path from the first slide to the second that skips windup.
- L14 comes from replaying through movie frame 240000 with the fixed RTC,
  solar changes, and `fasttick 8219b24`. Probes at 080B6C42, 080B6C90,
  080B6C54, 080B6C62, 080B6C70 and 080B6CB0 logged 272 angle comparisons,
  49 rejections, and 28 rejections with a difference through 24. On harness
  frames 208031 and 208073 the same actor (r5=0200F474) went to the fallback
  at (difference, bearing) (3, 3) and entered the basic category check at
  (6, 16). No modified-ROM comparison was made.
- `Dog_UpdateCollisionBounds` loads the wide box from sp+8 at 080DED02.
  The vertical halfword at sp+0xA has no writer. Both uses of the packed
  wide-box X field preserve that halfword. The White Forest Axe movie
  covers `Dog_UpdateTrailAttack` and its timed collider control. The
  inherited height and its effect on a specific collision are unmeasured.
- Renamed `Dog_ResetIdleControl`, `Dog_UpdateLeapControl` and
  `Dog_UpdateShadowlessApproach` with the `Mimic_` prefix. The only
  references are in the Mimic's primary action table, at 0, 15 and 16.
  Both affected units match. The Octopus's own await-target callback
  installs `Octopus_ApplyHeldTargetDamage`, renamed from
  `Ivy_ApplyHeldTargetDamage`. The Octopus unit also matches.
- `Octopus_ReleaseCapturedTarget` passes the address of an unset stack
  position twice, both with response mode 2. The callee only reads the
  position in modes 0 and 1. This does not consume uninitialized data.
- `SceneActor_GetDirectionFlags` has no default return statement. Its
  masked and shifted switch input is always 0 through 3, so every path
  returns a value.
- Renamed `Sword_HandleUnusedComponentState` to
  `Sword_UpdateInactiveComponent`. Sword initialization leaves all four
  components inactive. Their update table dispatches this no-op before
  launch. The two changed units match, and the review register retained
  the old symbol's outcome judgment.
- The short `SwordGroup` view in `child_group.c` declares three components
  followed by padding. The backing `SwordTask` has four. The ROM's fourth
  stride addresses the fourth component within the allocation. N19
  concerns a count greater than four via `-n`, which both shipped DB8D
  commands omit.
- Both shipped Axe variants give positive approach divisors under `-O`,
  30 and 10. The later timed flicker instead relies on the first local
  stack word for a palette flag (I5). The spin sound in D42 compares an
  untruncated temporary after the byte store.
- All callers of `ActorExtension_ResetState` ignore its result. Its C
  definition falls through, and some units declare it `void`. There is
  no caller consuming an indeterminate return value.
- Sabata shares N18. The ROM stores at +0x7C, +0x94 and +0x96 and
  advances only one word at +0x98. Both shipped placements omit `-P`.
  The state-table read in N20 would read the Armor table's initial zero.
  Only fixed states through 16 are requested by Sabata's controllers.
- The D43 palette selector is a two-instruction constant routine. The
  code retains three unused options. The ROM and source do not establish
  why the selector was specialized.
- The L15 timer's writers are 0817E3B0, 0817E3E2 and 0817FC38. The
  ordinary Dark Fang trace counted an entry to the hit state. The timer
  and the number of frames of visible jitter were outside its projection.
- L16 was measured on the power-on `pilot-continuous` prefix. The probe at
  081811F0 on harness frame 61937 entered from 081843D1. The store at
  0818126C wrote 30 to actor 0200E3A4 plus 0x3C6. The marker's vertical
  halfword at actor +0x406 was zero on the marker's first bounce update
  at 08180A9E. The probe logged 32 updates for that marker. Its first
  three sampled Y velocities were 0, −1 and −2. The separate loose
  particle's last update was 60483. The Bronze Armor ends its defeat in
  scene 2803, and neither actor effect changes collision.
- The Armor heavy attack indexes three eight-entry arrays by animation
  frame. CB05 resource 761E has two and eight keys in the two attack
  sequences of each of the four sprite variants, so the indices in
  these two animations are in bounds.
- `ArmorEffect_Stop` (08180898) has no direct call found in the ROM
  disassembly and no embedded pointer under either address spelling.
  Its omitted return value has no known consumer.
- The recursive GCL scan verified the thirteen Armor command forms and
  their literal `-t` options for N21. It also confirmed the Sword and
  Sabata procedure call IDs. `gcx.py dis` prints zero-based table slots
  in its headers. `gclview.procedure` takes the ID a script passes to the
  VM, which is one greater than that slot.
- D44's orbit selector is initialized to 3 at `Armor_InitParts` +0x2DE.
  The effect pool steps the three embedded records and increments +0x5C2.
  Launch and reset helpers write the individual part flags and the active
  count at +0x5C4. This leaves +0x5C0 unchanged once initialized.
- `Armor_ReceiveColliderContact` can call its `-f` hook with zero
  arguments and an unset values pointer. Its shipped procedure IDs 0x035C,
  0x0C1E and 0x2262 consume no incoming positional arguments. The rendered
  procedure at call ID 0x035C is empty.
- Nidhoggr's flyby effect starts with speed 38. The ROM's durations
  at 0824F292 permit 47 live physics steps. Summing the speed over its
  phases gives 1351, well below the comparator value 4096. Renamed the
  initializer and updater for the flyby attack. All three changed units
  matched both code and data. The existing coverage verdict was retained.
- `Nidhoggr_ClearEffectPools` clears callbacks and leaves occupancy masks.
  Both callers are task destructors and release the pool. The large
  colliders at slot +0xCC are on the transient priority list, which
  `PositionQueue_FlushPending` clears. The destroy callbacks remove the
  persistent colliders at +0x120.

## Open leads

- The Sword body palette countdown at 080F6414 is decremented even while
  inactive. ROM stores wrap modulo 65536. Need to establish what the
  resulting palette write can alter after a long idle in a shipped room.
- The Sword's wave, thrust and return updates use the timer before
  decrementing it. The regular return starts with the outbound endpoint
  plus one. The ROM runs those attacks only through particular component
  transitions, which need shipped reachability before attributing a
  one-frame overshoot to ordinary play.
- `Ivy_UpdateAnchorApproach` (080F2538) uses drift X for both axes even
  though the collision response sets two components and the approach
  decays both. The regular route is through the Sword's inactive child
  mode. Coverage has no run entering that approach. The lead turns on
  whether the shipped Sword can reach the phase with nonzero unequal
  components.
- `PhaseObject_TickEntryReset` (080F2AAC) starts its inner reset loop at
  the outer rotation-step index, which can skip the earliest entries.
  The preceding transition sets every entry flag. Need the entry rotation
  and retained presentation phase in a shipped Sword path to establish
  an observable difference.
- Octopus and Ivy hold timing always samples player zero's input tick,
  while their hold controls address a target player by slot. D41 shows
  that the normal target searches only select slot zero. A shipped binding
  to a different slot would be needed to exercise the timer discrepancy.
- `Mummy_UpdateBurnDamage` (080D812C): on slot expiry the routine clears
  the active bit and decrements the live count. The ROM at +0x16C–0x170
  decrements the expired duration from zero. Its loop scans a prefix
  bounded by the live count, so two occupied slots could leave slot 1
  out of range of the scan as soon as slot 0 expires. Need a shipped
  overlap through `SceneActorReaction_ApplyEscalatingHit`.
- The Mummy cardinal route scan starts the horizontal bound at the column
  of the next cell. Moving out from the outermost column would wrap to
  the neighboring row. Need to inspect the reachable edge-cell records
  before attributing a shipped effect. In its shared terrain query
  `SceneActorTerrain_CanTraverseCell` (0812E118), reads at +0x70 and +0x74
  subtract a byte from the unset local center on slopes. X and Z are
  stored at +0xA6 and +0xDA. The running probe is checking actual values.
- `Golem_UpdateChargePursuit` (080CCD7C): the link-mode check can continue
  routing without a tracked target, and the route-completion side later
  dereferences that target. Both windup entry callers require a target.
  A shipped way to lose the binding during pursuit and still finish that
  route is unverified.
- `Ghoul_SelectRetreatRoutePoint` (0808AF38): skip-current-waypoint branch
  +0x10C jumps past the pointer advance at +0x120, so an eligible current
  point causes the remaining scan to reread it and fall back to random.
  The call from `Ghoul_BeginAlternateRoute` has no known caller. The other
  branch, via `Ghoul_UpdateProbeApproach` and `Bat_UpdateProbeReaction`,
  lacks an ordinary-play replay. Resolve whether a shipped Ghoul can
  enter primary behavior 15 with a later eligible route point.
- `Slime_ResolveBodyContact` (0808E2CC): angles 224–255 round into quarter
  4 and miss the four-case displacement switch. The bit-0x800 source is a
  moving puzzle block's step collider. Check a shipped block and Slime
  collision at that bearing before asserting ordinary reachability.
- `ActorMovement_CanReachTarget` (0817A23C) masks the angle difference
  before adding 48. The ROM at +0xA6–0xAC rejects all negative differences
  for a different terrain cell, including the −48 through −1 half of the
  apparent facing window. Need an ordinary Sabata sample where the terrain
  and distance predicates would pass. The same-cell path bypasses the test.
- `ActorEffect_UpdateIdleScript` (0817B3EC) fills four stack words, then
  passes sp+0x20 as the argument descriptor of `Script_Call`. Trace the
  dispatch and the `-e` script slots at actor +0xC60. Procedure 4235
  supplies 0xEF9 and 0xEFA, and procedure 6415 omits the slots. The VM's
  `Script_GetCallArgument` reads descriptor +4 only for positive argument
  numbers. The two root procedures do not read positional arguments.
  Verify whether any inline blocks of those procedures consume one.
- `Sabata_FollowHazardPath` first picks indices 0–3 and 0–4, then can
  advance the point index through 8 without checking the route. Verify
  the loaded terrain for both boss placements and whether the path
  action runs in either one with an out-of-range index.
- The Armor lunge enters `Armor_UpdatePartRetraction` with timer 21 after
  setting the endpoint at 20. Its first return step extrapolates one
  increment past the endpoint before moving inward. The same formula
  appears in Sword. Verify a shipped lunge trajectory and whether the
  extra step changes its collision window. Armor states 2 and 4 are
  excluded from orbit by D44, so the analogous wave path remains dormant.
- `Nidhoggr_InitParts` sets row 21's palette base to actor +0x723C.
  Row 21's sequence 0xA uses key 5 for every piece in frames 34–37.
  The ARM renderer adds 5 × 32 bytes before copying, selecting the time
  palette at actor +0x72DC. A stock save-0045 probe measured key 0xF1A8
  paired with pointer 02015CB0 for actor 0200E9D4. Keyframe changes keep
  the installed palette base. The bias is part of the renderer's addressing.
- Nidhoggr's state 0x42 selected row 22 sequence 0x15 six times in the
  stock save-0045 flyby replay. The intended adjacent sequence 0x38 uses
  matching three-key timing and piece positions shifted right by 240.
  Row 23 already uses 0x15 in foreground mode. See L18. A separate ROM
  and script check established the dormant cutscene camera overwrite in L17.
- Hresvelgr uses its centers pointer for both operands in the inactive
  array clamp (L19). A ROM scan found no Thumb or ARM call and no entry
  word at any alignment. The other unused scalar/table helpers also
  had no call or pointer reference in the scan, including variants
  that accept a negative table index or a zero divisor.
- The save-0023 Hresvelgr replay used the checksum-pinned
  `pilot-hresvelgr-full-battle` battery and input. It entered
  `ActorAction_PlayTetherSequence` 2,100 times. The retained state 3
  has no incoming transition (D46). Neither body contact callback ran
  in this trace. Both call the same stat grant twice with different
  cost increments. To establish a gameplay bug, find an ordinarily
  registered contact with a nonzero stat reward.
- Both random fan callbacks initialize the shot count to 3–9 (D47).
  The renderer and the remaining Hresvelgr controller are still in review.
- A second Hresvelgr replay probes the Solar Root binding result
  (U6), the four tether substates (D46), the reward and the environment
  damage replacement. The reward call passed zero at frame 11846,
  consistent with the shipped spawns omitting `-E`. Renamed the reward
  field and entry callback. The three changed units and all 74
  header dependents matched. Renamed the Solar Root binder and matched
  its two affected units. Historical filenames were kept.
- At 081A1FF0, all 21 environment hits replaced zero prior damage
  with 50. A contact hit concurrent with that pulse remains unverified.
  The initialized table bound admits 39 (N22), but the largest internal
  request is 38. Added Hresvelgr's dormant two-target overlap to N18.
- `Hresvelgr_PlayNearestPointTravel` is already cataloged in L2.
  The save-0023 replay passed the snap call twice, on frames 1833
  and 2538. The probe was after the call and did not capture its
  incoming r3.
- The stock 0023 replay returned 081A3ED3 to the Hresvelgr homing
  pool's sign check (U7). The scheduler ignores the separate
  `Hresvelgr_UpdateShots` result, and the projectile-spawn wrapper
  discards the state setter's incidental result.
- The same controls produced 328 homing angle samples, including
  ten reverse turns one unit short of the symmetric result (L20).
  The impact trace logged 21 projectile hits and seven scatter
  particles each, all with Z offset −256 (L21). All 21 tether
  repulsion calls received position pointer 02010F64. Check an
  ordinary impact with a missing tether before cataloging its
  unchecked NULL path.
- Homing trail entries live 200 updates, longer than their owner
  shot's maximum 191 updates. Release is NULL-safe for failed
  allocations. A separate presentation lead remains: the trail
  constructor computes its initial position before replacing the
  reused slot's radius, height and angular step. The newer motion
  pool runs before the older shot pool in the same priority list.
  Probe the first render and the next update before recording an
  observable stale-position result.
- A raw save-0070 replay with `pilot-vanargand-defeat` controller
  input showed ten pair-transition fallback reads. In seven,
  the following selection repeated the same row's first entry
  (L22). The trace reached the defeat window in scene 6165.
- The body-stage script selection was never entered in that replay.
  Its only entry gate tests the stage <= 2 with a nonzero script and
  an unbroken part. The state-30 completion marks the action finished
  once, advances its phase and clears the next update's finished
  signal through the callback runner. The unchecked script-array
  read is controlled by these entry and completion conditions.
- A second stock save-0070 replay measured three charge completions
  immediately followed by the debug transform (L23). The first changed
  (550, 768, 878) to (549, 768, 869), matching the neutral integer
  project/unproject calculation. The debug button branch was not taken.
- Vanargand's blue palette flash restore and its default branch are
  unreachable (D48). Initialization can select bank 0x82 independently.
  The two intro modes' stores to +0x5C2 are overwritten by the common
  return path (D49). Script procedures 6160 and 6557 supply the intro
  options.
- Renamed Vanargand's charge-sprite initializer, defeat-entry callback
  and experience reward. The five changed units matched and 101 of 101
  header dependents matched. Historical filenames were kept.
- A stock save-0070 replay confirmed both forms of the paired strike
  skip their local phases 3–5 (D50). The defeat leap's first descent
  update reported completion for both moving parts. The parent accepted
  it at frame 20418 and requested the flash on the next frame (L24).
  The exact probes are in `build/bugs-a/evidence/vanargand-part-actions`
  and `build/bugs-a/evidence/vanargand-leap`.
- The projectile pool's initialization and release helpers fall off
  non-void declarations. The pool, expiration and destruction callers
  ignore those results. The attack collider is a pending spatial entry;
  only the persistent body collider requires removal from the source list.
- The Vanargand part constructor's 32-word BIOS copies fill two banks at
  each destination. Banks 3 and 6 are populated by the copies starting at
  banks 2 and 5. The first per-part palette restore is initialized.
- The stock head chase registered a generic scene body using an
  unset stack vector. Generic target metrics still read its inherited
  coordinates after the separate scrolling position is set (I6).
- The first five trail spawns in the head chase copied X into the
  passive collider's Y and Z until its first update (L25). A RAM
  dump showed six passive links for the same collider across three
  buckets (L26). A second X-for-all-axes copy in the head's dampening
  collider was measured with all zeros. The head task is cleared by
  `Task_Create`, the constructor sets scrolling position after collider
  setup, and all shipped spawns start with `-i 1`.
- Renamed the trail's passive collider, its initializer and its
  no-op contact callback. The active collider's contact callback now
  describes the impact it starts. All 12 changed units and all 20
  header dependents matched. Historical filenames were kept.
- The head registers an extra body collider in the persistent contact
  manager. Its destructor removes the passive spatial entry and
  generic actor body, with no call to remove the extra contact
  collider. Trace the destruction and collision manager to establish
  whether a reference survives a shipped departure. The trail pool's
  own destructor also removes at most one link for each collider.
- Ratatosk's random movement selector is bounded below index 8 while
  the unlocked initializer loads nine entries. Check the live point
  coordinates before classifying the last index as omitted: a repeated
  endpoint or a distinct center point may be intentional.
- Ratatosk's projectile volley reverses the intended direction of
  a positive bearing difference greater than 128. The first full
  battle sample had differences 23, 41 and -12. A qualifying ordinary
  volley is still needed. Its homing shot has no facing-3 direction
  assignment but does have a facing-3 launch offset. The probe's one
  launch used the default direction. Its exact facing is unverified.
- The attack counter at +0x574 increments twice in the ROM. It clocks
  presentation oscillation. The pair-transition timeout at +0x5C0 is
  a different field. The measured part-damage defeat can leave a
  negative internal HP. The presentation code writes zero to the HUD
  health field whenever internal HP is nonpositive.
- Nidhoggr's slow and fast returns set a positive X velocity for an
  initially positive offset, then clear both variables on the first
  update. Slow Return's ordinary flyby trace entered with offset
  −0x19900 and crossed zero 727 harness frames later. Neither observed
  Fast Return entered on its positive side. The positive-start snap
  needs an ordinary entry from X > 480 before claiming a play effect.
- `CentipedeBody_ConvergeReactionMotion` (080A71A0) and
  `Centipede_RecoverFromSegmentLoss` (080ABB18) both advance the target count
  while `ActorTrail_RemoveLastSegment` decrements the live count. Starting
  at 4 live and a health quotient of 2, the ROM removes one segment and
  stops at 3. The shipped 0AC7 initializer supplies the four segments and
  a quotient denominator of starting health divided by 5. Establish a
  shipped hit or sequence that crosses from at least 4 to 2 in one reaction
  before adding a logic entry.
- `Centipede_RecordVisitedRoute` writes four slots while the reset and
  lookup span six. Slots 4 and 5 retain the reset cell and continue to mark
  it as visited when the recent positions have wrapped. Check whether a
  shipped route choice changes before treating the retained origin as a bug.
- `Vorn_GetAnimationEvent` indexes six halfwords of animation timing data, and
  CB05 resource 3DB6 has nine keys in sequences 6 and 7. Prove an index
  of 6 or greater is live at a caller while one of those sequences plays.

## Units swept in ROM order

- 08021EA8 `src/bosses/count/actor_graphics_and_basic_states.c`
- 08024F2C `src/bosses/count/SceneActorAnimation_TransitionVariant.c`
- 080251C4 `src/bosses/count/SceneActorAnimation_UpdateChargeApproach.c`
- 0802533C `src/bosses/count/SceneActorAnimation_UpdateLungeAttack.c`
- 08025550 `src/bosses/count/SceneActorAnimation_UpdateHomingLunge.c`
- 08025714 `src/bosses/count/SceneActorAnimation_UpdateRecoilSlide.c`
- 080257D0 `src/bosses/count/SceneActorAnimation_UpdateChargeSlide.c`
- 0802592C `src/bosses/count/SceneActorAnimation_UpdatePlayerGrab.c`
- 08025CD4 `src/bosses/count/SceneActorAnimation_UpdateSwingLight.c`
- 08025D60 `src/bosses/count/SceneActorAnimation_UpdateSwingHeavy.c`
- 08025DEC `src/bosses/count/SceneActorAnimation_UpdateChargeShotRelease.c`
- 08025FFC `src/bosses/count/SceneActorAnimation_UpdateImpactHazard.c`
- 08026248 `src/bosses/count/SceneActorAnimation_UpdateImpactFinish.c`
- 0802634C `src/bosses/count/SceneActorAnimation_ResetActionState.c`
- 08026398 `src/bosses/count/SceneActorAnimation_UpdateImpactRelease.c`
- 08026488 `src/bosses/count/SceneActorAnimation_UpdateFlashWindup.c`
- 0802667C `src/bosses/count/SceneActorAnimation_UpdateFlashPulse.c`
- 08026780 `src/bosses/count/SceneActorAnimation_UpdateFlashAlternating.c`
- 08026908 `src/bosses/count/SceneActorAnimation_UpdateFlashAlternatingRepeat.c`
- 08026AA4 `src/bosses/count/SceneActors_UpdateRouteProjectileAttack.c`
- 08026C38 `src/bosses/count/SceneActors_UpdateTravelProjectileAttack.c`
- 08026DE0 `src/bosses/count/SceneActors_UpdateShrinkingReaction.c`
- 08026EB4 `src/bosses/count/SceneActors_UpdateKnockbackReaction.c`
- 08026FF0 `src/bosses/count/Count_UpdateSwayReaction.c`
- 08027214 `src/bosses/count/SceneActors_UpdateDeathReaction.c`
- 080277B8 `src/bosses/count/SceneActors_UpdateStationaryReaction.c`
- 08027824 `src/bosses/count/SceneActors_UpdateDirectionalTurn.c`
- 0802797C `src/bosses/count/SceneActors_UpdateEightDirectionTurn.c`
- 08027AD4 `src/bosses/count/SceneActors_UpdateContractingShake.c`
- 08027BF0 `src/bosses/count/SceneActors_UpdateExpandingShake.c`
- 08027CF8 `src/bosses/count/SceneActors_UpdateHazardAttack.c`
- 08027DAC `src/bosses/count/SceneActors_UpdateRestPose.c`
- 08027E44 `src/bosses/count/SceneActors_UpdateReleasePose.c`
- 08027F08 `src/bosses/count/SceneActors_UpdateSpecialPose.c`
- 08027FA0 `src/bosses/count/SceneActors_UpdateAnchoredReaction.c`
- 08028040 `src/bosses/count/SceneActors_UpdateUnmirroredReaction.c`
- 080280CC `src/bosses/count/SceneActors_UpdateSwarmAttack.c`
- 080282BC `src/bosses/count/SceneActors_UpdateBlinkReaction.c`
- 08028394 `src/bosses/count/SceneActors_RunUnpausedState.c`
- 080283BC `src/bosses/count/SceneActors_TryApplyRequestedState.c`
- 08028414 `src/bosses/count/SceneActors_SpawnDestructionParticles.c`
- 080284FC `src/bosses/count/Count_ApplyPendingDamage.c`
- 080287DC `src/bosses/count/Count_UpdateFrame.c`
- 080289FC `src/bosses/count/Count_UpdatePresentation.c`
- 08028DDC `src/bosses/count/Count_DecrementBarrierCount.c`
- 08028DFC `src/bosses/count/Count_GetBarrierCount.c`
- 08028E18 `src/bosses/count/Count_TriggerBackgroundFlash.c`
- 08028E6C `src/bosses/count/Count_TryQueueCommand.c`
- 08028EC0 `src/bosses/count/Count_QueueDefaultCommand.c`
- 08028F24 `src/bosses/count/Count_Update.c`
- 08028F48 `src/bosses/count/Count_Destroy.c`
- 08028F78 `src/bosses/count/Count_InitFromScript.c`
- 08029798 `src/bosses/count/Count_Create.c`
- 080297E8 `src/bosses/nidhoggr/duel.c`
- 080427FC `src/bosses/count/contact_actor_display.c`
- 08042E18 `src/bosses/count/ContactActor_UpdateTracking.c`
- 08042F44 `src/bosses/count/ContactActor_UpdateRoaming.c`
- 0804331C `src/bosses/count/ContactActor_UpdateRandomWalk.c`
- 080434A8 `src/bosses/count/ContactActor_UpdateBurst.c`
- 08043620 `src/bosses/count/ContactActor_UpdateReaction.c`
- 0804373C `src/bosses/count/ContactActor_UpdateRetreat.c`
- 08043A50 `src/bosses/count/ContactActor_UpdateAwaitHide.c`
- 08043A98 `src/bosses/count/ContactActor_UpdateInactive.c`
- 08043ACC `src/bosses/count/ContactActorPool_Update.c`
- 08043C24 `src/bosses/count/ContactActorPool_Destroy.c`
- 08043C4C `src/bosses/count/ContactActorPool_Initialize.c`
- 08043CE0 `src/bosses/count/ContactActorPool_Create.c`
- 08043D2C `src/bosses/count/ContactActorPool_Start.c`
- 08043F5C `src/bosses/count/ContactActorPool_RequestClear.c`
- 08043F64 `src/bosses/count/CountBats_ApplyHealthContact.c`
- 08043FAC `src/bosses/count/CountBats_IgnoreResourceContact.c`
- 08043FB0 `src/bosses/count/CountBats_InitializeSlot.c`
- 08044118 `src/bosses/count/CountBats_DestroySlot.c`
- 0804413C `src/bosses/count/CountBats_HideSlot.c`
- 08044174 `src/bosses/count/CountBats_SetDirectionalSequence.c`
- 080441CC `src/bosses/count/CountBats_UpdateIdle.c`
- 080441D0 `src/bosses/count/CountBats_UpdateAdvance.c`
- 08044290 `src/bosses/count/CountBats_UpdateTracking.c`
- 0804437C `src/bosses/count/CountBats_UpdateCharge.c`
- 08044480 `src/bosses/count/CountBats_UpdateReaction.c`
- 08044594 `src/bosses/count/CountBats_Update.c`
- 080447AC `src/bosses/count/CountBats_Destroy.c`
- 080447D4 `src/bosses/count/CountBats_Initialize.c`
- 08044814 `src/bosses/count/CountBats_Create.c`
- 08044854 `src/bosses/count/CountBats_SpawnCharge.c`
- 08044934 `src/bosses/count/CountBats_SpawnPairedAdvance.c`
- 08044AD4 `src/bosses/count/CountBats_SpawnPairedAdvanceCount.c`
- 08045D18 `src/bosses/nidhoggr/duel_minions.c`
- 08046880 `src/bosses/nidhoggr/duel_orbs.c`
- 08047F68 `src/bosses/nidhoggr/duel_bursts.c`
- 08084F44 `src/monsters/bat.c`
- 08085D58 `src/monsters/ghoul_states.c`
- 08086C1C `src/monsters/bat_restore.c`
- 08089168 `src/monsters/ghoul.c`
- 0808E208 `src/monsters/slime.c`
- 08091E54 `src/monsters/bee.c`
- 08095574 `src/monsters/ghost.c`
- 0809AE0C `src/monsters/lun.c`
- 0809ED00 `src/monsters/crow.c`
- 080A2048 `src/monsters/spider.c`
- 080A5B8C `src/monsters/centipede/tentacle_body.c`
- 080A7188 `src/monsters/centipede/CentipedeBody_ClearStateEntryFlag.c`
- 080A71A0 `src/monsters/centipede/CentipedeBody_ConvergeReactionMotion.c`
- 080A73B4 `src/monsters/centipede/CentipedeBody_UpdateDefeat.c`
- 080A7700 `src/monsters/centipede/CentipedeBody_ApproachWaypoint.c`
- 080A79E8 `src/monsters/centipede/CentipedeBody_UpdateRetreat.c`
- 080A7C84 `src/monsters/centipede/CentipedeBody_UpdatePursuit.c`
- 080A7F60 `src/monsters/centipede/CentipedeBody_UpdateSpiral.c`
- 080A8144 `src/monsters/centipede/SceneActorPlacement_UpdateFlaggedResponse.c`
- 080A8280 `src/monsters/centipede/CentipedeBody_ReturnToCellCenter.c`
- 080A85BC `src/monsters/centipede/Centipede_UpdateKnockbackSlide.c`
- 080A8750 `src/monsters/centipede/Centipede_UpdateKnockback.c`
- 080A88CC `src/monsters/centipede/CentipedeBody_InitBehaviorTable.c`
- 080A88DC `src/monsters/centipede/CentipedeBody_GetDirectionFrame.c`
- 080A8904 `src/monsters/centipede/Centipede_SelectWanderRoute.c`
- 080A8CDC `src/monsters/centipede/CentipedeBody_UpdateSegmentPositions.c`
- 080A8D50 `src/monsters/centipede/CentipedeBody_InitSegmentAnimations.c`
- 080A8EBC `src/monsters/centipede/Centipede_AssignSegmentPhases.c`
- 080A8F38 `src/monsters/centipede/CentipedeBody_RefreshDirectionalAnimations.c`
- 080A915C `src/monsters/centipede/CentipedeBody_ResetDirectionalAnimations.c`
- 080A9374 `src/monsters/centipede/CentipedeBody_UpdateSegmentMotion.c`
- 080A93F4 `src/monsters/centipede/CentipedeBody_RestartSegmentAnimations.c`
- 080A95F8 `src/monsters/centipede/SpritePool_FlagEntries.c`
- 080A964C `src/monsters/centipede/CentipedeBody_RemoveSegmentSprites.c`
- 080A9688 `src/monsters/centipede/Centipede_UpdateSegmentHeadings.c`
- 080A9738 `src/monsters/centipede/Centipede_ResetOscillation.c`
- 080A975C `src/monsters/centipede/SpritePool_ConsumeStateFlag.c`
- 080A97AC `src/monsters/centipede/Centipede_TargetMarkedSegment.c`
- 080A985C `src/monsters/centipede/Centipede_ActivateMarkedSegment.c`
- 080A9910 `src/monsters/centipede/Centipede_UpdateOscillation.c`
- 080A9970 `src/monsters/centipede/Centipede_InitSegmentUpdateState.c`
- 080A9988 `src/monsters/centipede/Centipede_ShiftSegmentTrail.c`
- 080A9AA0 `src/monsters/centipede/ActorTrail_ApplyAngularOffsets.c`
- 080A9BD8 `src/monsters/centipede/Centipede_InterpolateSegmentPositions.c`
- 080A9DB0 `src/monsters/centipede/Centipede_UpdateSegmentPositions.c`
- 080AA024 `src/monsters/centipede/Centipede_ResetSegmentPositions.c`
- 080AA078 `src/monsters/centipede/Centipede_InitCollision.c`
- 080AA10C `src/monsters/centipede/ActorTrail_ResetAtSavedPosition.c`
- 080AA240 `src/monsters/centipede/Centipede_UpdateSegmentWave.c`
- 080AA524 `src/monsters/centipede/ActorTrail_RemoveLastSegment.c`
- 080AA5D8 `src/monsters/centipede/ActorTrail_RemoveAllSegments.c`
- 080AA688 `src/monsters/centipede/Centipede_RemoveSegmentColliders.c`
- 080AA724 `src/monsters/centipede/Centipede_AdvanceMotionPhase.c`
- 080AA744 `src/monsters/centipede/Centipede_ScatterSegmentOffsets.c`
- 080AA8C4 `src/monsters/centipede/Centipede_AlignSegmentsToTerrain.c`
- 080AAA90 `src/monsters/centipede/Centipede_UpdateSegmentImpulses.c`
- 080AABEC `src/monsters/centipede/Centipede_EnterHitReaction.c`
- 080AAC8C `src/monsters/centipede/Centipede_OnSegmentAttackCollision.c`
- 080AAC90 `src/monsters/centipede/Centipede_ReactToContact.c`
- 080AADE4 `src/monsters/centipede/Centipede_ApplyPendingRadialVelocity.c`
- 080AAE64 `src/monsters/centipede/Centipede_InitSegmentColliders.c`
- 080AAFF4 `src/monsters/centipede/Centipede_InitProfile.c`
- 080AB010 `src/monsters/centipede/Centipede_OnResolveVariantValue.c`
- 080AB04C `src/monsters/centipede/Centipede_ResolveBlockedMovement.c`
- 080AB294 `src/monsters/centipede/Centipede_SpawnSparkBurst.c`
- 080AB408 `src/monsters/centipede/ActorTrail_UpdateTimedScale.c`
- 080AB4E0 `src/monsters/centipede/Centipede_ResetRouteHistory.c`
- 080AB51C `src/monsters/centipede/Centipede_HasVisitedRoute.c`
- 080AB54C `src/monsters/centipede/Centipede_RecordVisitedRoute.c`
- 080AB57C `src/monsters/centipede/SceneActor_ResetQueuedState.c`
- 080AB604 `src/monsters/centipede/SceneActor_TryRequestFacingReaction.c`
- 080AB6F4 `src/monsters/centipede/Tentacle_FireSecondaryAttack.c`
- 080AB7BC `src/monsters/centipede/Centipede_UpdateSegmentColliders.c`
- 080AB968 `src/monsters/centipede/Centipede_UpdateRetraction.c`
- 080ABAAC `src/monsters/centipede/Centipede_InitStateHandlers.c`
- 080ABABC `src/monsters/centipede/Centipede_UpdatePendingVelocity.c`
- 080ABAC8 `src/monsters/centipede/Centipede_UpdateComponents.c`
- 080ABB18 `src/monsters/centipede/Centipede_RecoverFromSegmentLoss.c`
- 080ABCDC `src/monsters/centipede/Centipede_OnUpdate.c`
- 080ABD14 `src/monsters/centipede/Centipede_InitPlayerReference.c`
- 080ABD30 `src/monsters/centipede/CentipedeBody_Destroy.c`
- 080ABDCC `src/monsters/centipede/Centipede_Init.c`
- 080ACBA8 `src/monsters/centipede/Centipede_Create.c`
- 080ACBE0 `src/monsters/vorn/SceneActor_AimArcAtPlayer.c`
- 080ACCD4 `src/monsters/vorn/Centipede_SetSegmentPosition.c`
- 080ACCF0 `src/monsters/vorn/vorn.c`
- 080AEE08 `src/monsters/vorn/Vorn_UpdateDefeat.c`
- 080AF1E0 `src/monsters/vorn/vorn_find.c`
- 080AFBF4 `src/monsters/vorn/vorn_think.c`
- 080B197C `src/monsters/vorn/vorn_common.c`
- 080B551C `src/monsters/skeleton/skeleton_main.c`
- 080BD1F0 `src/monsters/skeleton/Skeleton_UpdateDefeat.c`
- 080BF0E4 `src/monsters/skeleton/skeleton_rise.c`
- 080C0668 `src/monsters/skeleton/scene_actor_approach.c`
- 080C12FC `src/monsters/skeleton/skeleton.c`
- 080C47B8 `src/monsters/golem/golem_main.c`
- 080C9844 `src/monsters/golem/golem_2.c`
- 080CC910 `src/monsters/golem/golem_main_2.c`
- 080D0C30 `src/monsters/mummy/mummy.c`
- 080D1784 `src/monsters/mummy/Mummy_ResumeSavedRouteAfterAnimation.c`
- 080D1A98 `src/monsters/mummy/mummy_entry.c`
- 080DDD28 `src/monsters/dog.c`
- 080E6E08 `src/monsters/mimic.c`
- 080E98A4 `src/monsters/octopus.c`
- 080ED328 `src/monsters/ivy/ivy.c`
- 080F2700 `src/monsters/ivy/ColorPulse_PrepareTargetDash.c`
- 080F2858 `src/monsters/ivy/ColorPulse_AlignTargetHeading.c`
- 080F2960 `src/monsters/ivy/ColorPulse_BeginNearApproach.c`
- 080F29C4 `src/monsters/ivy/Ivy_UpdatePositionTransition.c`
- 080F2AAC `src/monsters/ivy/PhaseObject_TickEntryReset.c`
- 080F2B94 `src/monsters/ivy/Ivy_WaitForSecondaryActionCompletion.c`
- 080F2BE4 `src/monsters/ivy/PhaseObject_GrowCountdown.c`
- 080F2C34 `src/monsters/ivy/PhaseObject_TickCountdown.c`
- 080F2D00 `src/monsters/ivy/PhaseObject_WaitForActionCompletions.c`
- 080F2D50 `src/monsters/ivy/PhaseObject_ApproachTarget.c`
- 080F2E6C `src/monsters/ivy/PhaseObject_EndApproachPause.c`
- 080F2F24 `src/monsters/ivy/PhaseObject_QueueScatterAfterActions.c`
- 080F2F7C `src/monsters/ivy/PhaseObject_UpdateEntryScatter.c`
- 080F31AC `src/monsters/ivy/PhaseObject_BeginEntryMotion.c`
- 080F3230 `src/monsters/ivy/PhaseObject_ConvergeEntries.c`
- 080F33BC `src/monsters/ivy/child_group.c`
- 080F421C `src/monsters/ivy/ivy_child.c`
- 080F4B94 `src/monsters/sword/ActorPhase_OrbitParent.c`
- 080F4CC4 `src/monsters/sword/Sword_InitWaveAttack.c`
- 080F4CFC `src/monsters/sword/ActorPhase_BeginLunge.c`
- 080F4E30 `src/monsters/sword/Sword_UpdateHorizontalWaveFlight.c`
- 080F4EEC `src/monsters/sword/Sword_UpdateDepthWaveFlight.c`
- 080F4FA8 `src/monsters/sword/Sword_UpdateHorizontalWaveReturn.c`
- 080F508C `src/monsters/sword/Sword_UpdateDepthWaveReturn.c`
- 080F5170 `src/monsters/sword/Sword_DecelerateReturn.c`
- 080F52C0 `src/monsters/sword/Sword_BeginTargetOrbit.c`
- 080F542C `src/monsters/sword/ActorPhase_AccelerateTurn.c`
- 080F54D4 `src/monsters/sword/Sword_UpdateThrustDelay.c`
- 080F5504 `src/monsters/sword/Sword_UpdateThrustExtension.c`
- 080F558C `src/monsters/sword/Sword_UpdateThrustRetraction.c`
- 080F5620 `src/monsters/sword/Sword_AccelerateReturnTurn.c`
- 080F56D8 `src/monsters/sword/ActorPhase_DampMovement.c`
- 080F57E8 `src/monsters/sword/Sword_InitSpinningLunge.c`
- 080F5964 `src/monsters/sword/Sword_UpdateLungeSpinup.c`
- 080F59E0 `src/monsters/sword/Sword_UpdateSpinningLunge.c`
- 080F5B68 `src/monsters/sword/TargetMotion_AdvanceFollowSegment.c`
- 080F5C9C `src/monsters/sword/Sword_DampTargetReturn.c`
- 080F5E74 `src/monsters/sword/Sword_UpdateComponentPaletteRestore.c`
- 080F5EBC `src/monsters/sword/Sword_SetTrajectoryFromCurrentPosition.c`
- 080F5F24 `src/monsters/sword/Sword_BeginRestOrbit.c`
- 080F60B8 `src/monsters/sword/IvyChild_UpdateAfterBob.c`
- 080F6118 `src/monsters/sword/Sword_UpdateWaveAttack.c`
- 080F6170 `src/monsters/sword/Sword_UpdateThrustAttack.c`
- 080F61C8 `src/monsters/sword/Sword_UpdateSpinningLungeAttack.c`
- 080F6220 `src/monsters/sword/TargetMotion_UpdateFlashingExit.c`
- 080F636C `src/monsters/sword/Sword_HandleUnusedComponentState.c`
- 080F6370 `src/monsters/sword/Sword_UpdateComponentControl.c`
- 080F63C4 `src/monsters/sword/Sword_UpdateComponents.c`
- 080F6414 `src/monsters/sword/Sword_UpdateBodyPaletteRestore.c`
- 080F645C `src/monsters/sword/Sword_UpdateDamage.c`
- 080F669C `src/monsters/sword/Sword_UpdateTask.c`
- 080F6718 `src/monsters/sword/Sword_DestroyTask.c`
- 080F67AC `src/monsters/sword/Sword_InitTask.c`
- 080F6F90 `src/monsters/sword/Sword_InitAttackComponents.c`
- 080F7458 `src/monsters/sword/Sword_InitializeFromScript.c`
- 080F752C `src/monsters/sword/Sword_Create.c`
- 080F757C `src/monsters/axe/axe_contact.c`
- 080F8010 `src/monsters/axe/actor_phase.c`
- 080F85B0 `src/monsters/axe/axe.c`
- 08179B9C `src/bosses/sabata/impact.c`
- 0817A0FC `src/bosses/sabata/position_search.c`
- 0817A238 `src/bosses/sabata/SceneActors_GetDefaultRadius.c`
- 0817A23C `src/bosses/sabata/position_target.c`
- 0817A354 `src/bosses/sabata/SabataPosition_FindTrackedPointInBounds.c`
- 0817A3C4 `src/bosses/sabata/position_effects.c`
- 0817A900 `src/bosses/sabata/Sabata_TestPlayerInAttackArea.c`
- 0817A918 `src/bosses/sabata/SabataPosition_TestRandomPointNearPlayer.c`
- 0817AA14 `src/bosses/sabata/Sabata_FindNearbyAttackPosition.c`
- 0817AA5C `src/bosses/sabata/SceneActors_ConsumePendingSignal.c`
- 0817AA7C `src/bosses/sabata/Sabata_GetAttackActivity.c`
- 0817AAB8 `src/bosses/sabata/Sabata_IsHealthDepleted.c`
- 0817AAD0 `src/bosses/sabata/Sabata_ConfigureAttackCollider.c`
- 0817AB2C `src/bosses/sabata/ActorAttachment_PlayEffect.c`
- 0817ABEC `src/bosses/sabata/Sabata_SpawnDestructionParticles.c`
- 0817ACD0 `src/bosses/sabata/ActorEffect_SpawnAtAngle.c`
- 0817AD7C `src/bosses/sabata/Sabata_SpawnBobbingFormation.c`
- 0817AEC8 `src/bosses/sabata/Sabata_SpawnImpactDebris.c`
- 0817AFE8 `src/bosses/sabata/SceneActors_SetParticleControlMode.c`
- 0817AFF4 `src/bosses/sabata/Sabata_CanStartAttack.c`
- 0817B058 `src/bosses/sabata/Sabata_TakeReachedTarget.c`
- 0817B078 `src/bosses/sabata/Sabata_ResetAttackSequence.c`
- 0817B0B4 `src/bosses/sabata/Sabata_UpdateSequencePalette.c`
- 0817B2DC `src/bosses/sabata/Sabata_DispatchCommands.c`
- 0817B3EC `src/bosses/sabata/ActorEffect_UpdateIdleScript.c`
- 0817B4B4 `src/bosses/sabata/SceneActors_UpdateTransitionToState14.c`
- 0817B504 `src/bosses/sabata/SceneActors_UpdateTransitionToState15.c`
- 0817B554 `src/bosses/sabata/SceneActors_UpdateTransitionToState16.c`
- 0817B5A4 `src/bosses/sabata/SceneActors_DispatchSubtypeHandler.c`
- 0817B5C0 `src/bosses/sabata/combat_commands.c`
- 0817BB54 `src/bosses/sabata/combat_states.c`
- 0817C318 `src/bosses/sabata/SabataState_HoldAnimation13.c`
- 0817C358 `src/bosses/sabata/Sabata_UpdateFlaggedRecovery.c`
- 0817C390 `src/bosses/sabata/SceneActorState_WaitForFlagClear.c`
- 0817C3F4 `src/bosses/sabata/Sabata_SelectCombatAction.c`
- 0817D530 `src/bosses/sabata/Sabata_RunVariantCallback.c`
- 0817D54C `src/bosses/sabata/Sabata_RunGuardedPhaseCallback.c`
- 0817D588 `src/bosses/sabata/Sabata_RunPhaseEntryCallback.c`
- 0817D5A4 `src/bosses/sabata/Sabata_RunPhaseExitCallback.c`
- 0817D5C0 `src/bosses/sabata/Sabata_ResetAndRunPhaseCallback.c`
- 0817D5E4 `src/bosses/sabata/ActorAnimation_UpdateDirectional.c`
- 0817D67C `src/bosses/sabata/attacks.c`
- 0817E378 `src/bosses/sabata/reactions.c`
- 0817F330 `src/bosses/sabata/Sabata_UpdateTurnToAlternateDirection.c`
- 0817F41C `src/bosses/sabata/Sabata_RunUnpausedStateCallback.c`
- 0817F444 `src/bosses/sabata/Sabata_InitStateDispatch.c`
- 0817F49C `src/bosses/sabata/Sabata_ApplyPendingDamage.c`
- 0817F734 `src/bosses/sabata/Sabata_UpdateFrame.c`
- 0817F9C0 `src/bosses/sabata/Sabata_UpdatePresentation.c`
- 0817FD50 `src/bosses/sabata/SceneActor_UpdateUnlessPaused.c`
- 0817FDA0 `src/bosses/sabata/SceneActor_DestroyComponents.c`
- 0817FDE0 `src/bosses/sabata/Sabata_InitFromScript.c`
- 08180380 `src/bosses/sabata/Sabata_CreateFromScript.c`
- 081803D8 `src/bosses/sabata/Sabata_AdvanceStepFromScript.c`
- 08180898 `src/monsters/armor/scene_combat_actor.c`
- 08181134 `src/monsters/armor/actor_marker.c`
- 08181634 `src/monsters/armor/actor_palette.c`
- 08182454 `src/monsters/armor/armor_motion.c`
- 08182F60 `src/monsters/armor/actor_controller_transitions.c`
- 08183CAC `src/monsters/armor/ActorController_UpdateLayeredMid.c`
- 08183D9C `src/monsters/armor/ActorController_UpdateLayeredEnd.c`
- 08183E4C `src/monsters/armor/ArmorActor_UpdateFixedSpeedMotion.c`
- 0818400C `src/monsters/armor/ActorController_UpdateLayeredMidNoSound.c`
- 081840F0 `src/monsters/armor/ActorController_UpdateLayeredMidWithRestoreDelay.c`
- 081841D4 `src/monsters/armor/ActorController_UpdateBounceParticle.c`
- 081842B0 `src/monsters/armor/Armor_UpdateDefeatSequence.c`
- 08184430 `src/monsters/armor/ActorController_UpdateBreakApartTransition.c`
- 081846F4 `src/monsters/armor/ActorController_UpdateChargeAttackTransition.c`
- 08184930 `src/monsters/armor/ActorController_FinishDelayedTransition.c`
- 081849DC `src/monsters/armor/actor_controller_motion.c`
- 08184C1C `src/monsters/armor/ActorController_CompleteMotionTransition.c`
- 08184D18 `src/monsters/armor/ActorController_UpdateArmorAnimationTransition.c`
- 08184F04 `src/monsters/armor/ActorController_UpdateAnimation.c`
- 08184FE8 `src/monsters/armor/actor_controller_requests.c`
- 081854DC `src/monsters/armor/armor_actions.c`
- 08185DE0 `src/monsters/armor/armor_tracking.c`
- 081864C4 `src/monsters/armor/armor_behavior.c`
- 08186CC8 `src/monsters/armor/Armor_SelectAlignedAttack.c`
- 08186EB4 `src/monsters/armor/Armor_SelectTimedAttack.c`
- 08187230 `src/monsters/armor/Armor_UpdateAxisAttackDecision.c`
- 081875EC `src/monsters/armor/Armor_UpdateAlignedAttackDecision.c`
- 081879A8 `src/monsters/armor/Armor_UpdateMeleeDecision.c`
- 08187F44 `src/monsters/armor/Armor_UpdateCloseCombatDecision.c`
- 081885BC `src/monsters/armor/Armor_UpdateAlignedChargeWithRecovery.c`
- 08188B7C `src/monsters/armor/Armor_UpdateAlignedChargeWithDistantStrike.c`
- 0818911C `src/monsters/armor/Armor_UpdateTimedAttackMode.c`
- 081896D0 `src/monsters/armor/Armor_UpdateFacingDecision.c`
- 08189C54 `src/monsters/armor/Armor_UpdatePrimaryBehaviorByFlag.c`
- 08189C80 `src/monsters/armor/Armor_UpdateSecondaryBehaviorByFlag.c`
- 08189CAC `src/monsters/armor/Armor_UpdatePrimaryBehaviorByInverseFlag.c`
- 08189CD8 `src/monsters/armor/Armor_UpdateSecondaryBehaviorByInverseFlag.c`
- 08189D04 `src/monsters/armor/Armor_UpdateAlignedStrikeDecision.c`
- 08189FF8 `src/monsters/armor/Armor_UpdateModeAttackDecision.c`
- 0818A4C8 `src/monsters/armor/Armor_DispatchTypeUpdate.c`
- 0818A500 `src/monsters/armor/Armor_ApplySceneCommands.c`
- 0818A820 `src/monsters/armor/Armor_Update.c`
- 0818ADB4 `src/monsters/armor/Armor_Destroy.c`
- 0818AEC8 `src/monsters/armor/Armor_InitExtendedCollider.c`
- 0818AF30 `src/monsters/armor/Armor_InitCollider.c`
- 0818AF78 `src/monsters/armor/Armor_SetPlanarVelocity.c`
- 0818AFEC `src/monsters/armor/Armor_UpdateContactBoost.c`
- 0818B178 `src/monsters/armor/Armor_UpdateAccumulatedBehavior.c`
- 0818B2A0 `src/monsters/armor/Armor_UpdateBehaviorAfterContact.c`
- 0818B7AC `src/monsters/armor/Armor_ReceiveColliderContact.c`
- 0818BCB4 `src/monsters/armor/Armor_ReceiveTargetEvent.c`
- 0818BDAC `src/monsters/armor/Armor_TriggerBehavior35.c`
- 0818BE30 `src/monsters/armor/Armor_InitCombatColliders.c`
- 0818C0BC `src/monsters/armor/Armor_InitFromScript.c`
- 0818C674 `src/monsters/armor/Armor_Create.c`
- 0818C6DC `src/monsters/armor/Armor_OnPartStateSound.c`
- 0818C6F8 `src/monsters/armor/Armor_OnPartDamageCollision.c`
- 0818C974 `src/monsters/armor/Armor_UpdatePartBobbing.c`
- 0818C9C4 `src/monsters/armor/Armor_BeginPartStretch.c`
- 0818CA04 `src/monsters/armor/Armor_UpdatePartStretch.c`
- 0818CA6C `src/monsters/armor/Armor_RetractPartStretch.c`
- 0818CAF0 `src/monsters/armor/Armor_InitPartOrbitTimer.c`
- 0818CB30 `src/monsters/armor/Armor_UpdatePartOrbit.c`
- 0818CC10 `src/monsters/armor/Armor_BeginPartSpinup.c`
- 0818CC48 `src/monsters/armor/Armor_BeginPartTravelToPlayer.c`
- 0818CD80 `src/monsters/armor/Armor_UpdatePartTravelXWave.c`
- 0818CE48 `src/monsters/armor/Armor_UpdatePartTravelZWave.c`
- 0818CF10 `src/monsters/armor/Armor_UpdatePartWaveXReturn.c`
- 0818CFEC `src/monsters/armor/Armor_UpdatePartWaveZReturn.c`
- 0818D0C8 `src/monsters/armor/Armor_DampPartWaveReturn.c`
- 0818D21C `src/monsters/armor/Armor_InitPartLunge.c`
- 0818D384 `src/monsters/armor/Armor_AcceleratePartTurn.c`
- 0818D430 `src/monsters/armor/Armor_UpdatePartLungeDelay.c`
- 0818D460 `src/monsters/armor/Armor_UpdatePartLunge.c`
- 0818D4F4 `src/monsters/armor/Armor_UpdatePartRetraction.c`
- 0818D590 `src/monsters/armor/Armor_AcceleratePartReturnTurn.c`
- 0818D640 `src/monsters/armor/Armor_DampPartMovement.c`
- 0818D754 `src/monsters/armor/spinning_approach.c`
- 0818DC50 `src/monsters/armor/SpinningApproach_DampReturnMovement.c`
- 0818DE44 `src/monsters/armor/Armor_UpdatePartDescent.c`
- 0818DEBC `src/monsters/armor/Armor_UpdatePartRebound.c`
- 0818DF50 `src/monsters/armor/Armor_UpdatePartPaletteRestore.c`
- 0818DF90 `src/monsters/armor/Armor_CapturePartMotionEndpoint.c`
- 0818DFF8 `src/monsters/armor/Armor_InitPartStretch.c`
- 0818E170 `src/monsters/armor/Armor_StartPartOrbitMotion.c`
- 0818E1BC `src/monsters/armor/Armor_StartPartSpinMotion.c`
- 0818E200 `src/monsters/armor/Armor_StartPartReturnMotion.c`
- 0818E244 `src/monsters/armor/Armor_StartPartApproachMotion.c`
- 0818E288 `src/monsters/armor/Armor_UpdatePartFlash.c`
- 0818E3F4 `src/monsters/armor/Armor_InitPartDescent.c`
- 0818E4BC `src/monsters/armor/Armor_UpdatePartColliders.c`
- 0818E574 `src/monsters/armor/Armor_UpdatePart.c`
- 0818E5E4 `src/monsters/armor/Armor_InitParts.c`
- 0818E910 `src/monsters/armor/SceneEffectPool_Update.c`
- 0818E98C `src/monsters/armor/Armor_DestroySpriteColliders.c`
- 0818E9B8 `src/monsters/armor/SpriteColliderGroup_ActivateParts.c`
- 0818EA1C `src/monsters/armor/Armor_IsSequenceIncomplete.c`
- 0818EA3C `src/monsters/armor/SpriteColliderGroup_ResetActiveParts.c`
- 0818EA90 `src/monsters/armor/Armor_QueueFallingParts.c`
- 0818EBF4 `src/bosses/nidhoggr/NidhoggrEffect_InitPool.c`
- 0818ECAC `src/bosses/nidhoggr/Nidhoggr_ClearEffectPools.c`
- 0818ECFC `src/bosses/nidhoggr/NidhoggrEffect_UpdatePool.c`
- 0818EE38 `src/bosses/nidhoggr/Nidhoggr_StepPoolAnimation.c`
- 0818EF58 `src/bosses/nidhoggr/Nidhoggr_DestroySpriteEffect.c`
- 0818EF64 `src/bosses/nidhoggr/Nidhoggr_StepMovingSpriteEffect.c`
- 0818F0FC `src/bosses/nidhoggr/NidhoggrEffect_TickSpriteLifetime.c`
- 0818F218 `src/bosses/nidhoggr/EffectPool_AllocateSlot.c`
- 0818F24C `src/bosses/nidhoggr/Nidhoggr_CreateFallingAttackTrail.c`
- 0818F2C0 `src/bosses/nidhoggr/Nidhoggr_CreateFallingAttackGroundBurst.c`
- 0818F334 `src/bosses/nidhoggr/Nidhoggr_CreateThreePointBurst.c`
- 0818F38C `src/bosses/nidhoggr/Nidhoggr_CreateLowerSweepBurst.c`
- 0818F3D8 `src/bosses/nidhoggr/Nidhoggr_CreateUpperSweepBurst.c`
- 0818F424 `src/bosses/nidhoggr/Nidhoggr_CreateTimedPositionEffect.c`
- 0818F444 `src/bosses/nidhoggr/Nidhoggr_CreateBurstEffects.c`
- 0818F50C `src/bosses/nidhoggr/EffectPool_CreateTimedEffect.c`
- 0818F588 `src/bosses/nidhoggr/SceneEffect_ResetState.c`
- 0818F5D0 `src/bosses/nidhoggr/Nidhoggr_DestroyCollidableEffect.c`
- 0818F5EC `src/bosses/nidhoggr/Nidhoggr_DestroyShadowedEffect.c`
- 0818F610 `src/bosses/nidhoggr/SceneEffectPool_AllocateSlot.c`
- 0818F66C `src/bosses/nidhoggr/Nidhoggr_OnEffectCollision.c`
- 0818F678 `src/bosses/nidhoggr/SceneAnimation_OnEffectContact.c`
- 0818F6A4 `src/bosses/nidhoggr/Nidhoggr_UpdateFallingAttackEffect.c`
- 0818FA54 `src/bosses/nidhoggr/Nidhoggr_CreateFallingAttackEffect.c`
- 0818FC00 `src/bosses/nidhoggr/Nidhoggr_UpdateDetachedAttackEffect.c`
- 0818FD9C `src/bosses/nidhoggr/Nidhoggr_CreateAttachedAttackEffect.c`
- 0818FEE4 `src/bosses/nidhoggr/Nidhoggr_UpdateSeekingAttackEffect.c`
- 08190274 `src/bosses/nidhoggr/Nidhoggr_CreateSeekingAttackEffect.c`
- 081903FC `src/bosses/nidhoggr/Nidhoggr_UpdateDistanceLimitedEffect.c`
- 08190498 `src/bosses/nidhoggr/Nidhoggr_CreateDistanceLimitedEffect.c`
- 081905F0 `src/bosses/nidhoggr/BossAttack_ActivateCollider.c`
- 08190670 `src/bosses/nidhoggr/SceneAnimation_InitTimedCollider.c`
- 081906E4 `src/bosses/nidhoggr/effect_pool.c`
- 08190C98 `src/bosses/nidhoggr/Nidhoggr_ChangeCompletedPartState.c`
- 08190CE4 `src/bosses/nidhoggr/SceneAnimation_SetSlotState.c`
- 08190D1C `src/bosses/nidhoggr/SceneAnimation_UpdateSlotSequenceFourReveal.c`
- 08190DCC `src/bosses/nidhoggr/SceneAnimation_UpdateSlotSequenceFourHide.c`
- 08190E8C `src/bosses/nidhoggr/SceneAnimation_SetSlotFrameThirteen.c`
- 08190EEC `src/bosses/nidhoggr/large_scene_animation_controller.c`
- 0819AE10 `src/bosses/hresvelgr/DamageNumberDisplay_ShowDefaultSize.c`
- 0819AE44 `src/bosses/hresvelgr/ActionState_Reset.c`
- 0819AE54 `src/bosses/hresvelgr/ActionState_SetState.c`
- 0819AE64 `src/bosses/hresvelgr/ActionState_AdvanceState.c`
- 0819AE78 `src/bosses/hresvelgr/ActionState_ResetSubstate.c`
- 0819AE84 `src/bosses/hresvelgr/ActionState_SetSubstate.c`
- 0819AE90 `src/bosses/hresvelgr/ActionState_AdvanceSubstate.c`
- 0819AEA0 `src/bosses/hresvelgr/ActionState_ResetStep.c`
- 0819AEA8 `src/bosses/hresvelgr/ActionState_SetStep.c`
- 0819AEB0 `src/bosses/hresvelgr/ActionState_AdvanceStep.c`
- 0819AEBC `src/bosses/hresvelgr/Math_ApproachHalf.c`
- 0819AEE0 `src/bosses/hresvelgr/Math_ApproachQuarter.c`
- 0819AF14 `src/bosses/hresvelgr/Math_ApproachEighth.c`
- 0819AF48 `src/bosses/hresvelgr/Math_ApproachSixteenth.c`
- 0819AF7C `src/bosses/hresvelgr/Math_UnwrapAngleNearReference.c`
- 0819AFA4 `src/bosses/hresvelgr/Math_ClampAroundCenter.c`
- 0819AFB8 `src/bosses/hresvelgr/Math_ClampAngleAroundReference.c`
- 0819AFF0 `src/bosses/hresvelgr/Math_StepTowardTarget.c`
- 0819B010 `src/bosses/hresvelgr/Math_BlendWithTableFactor.c`
- 0819B050 `src/bosses/hresvelgr/Math_ApproachAngleByHalf.c`
- 0819B094 `src/bosses/hresvelgr/Math_ApproachAngleByQuarter.c`
- 0819B0E8 `src/bosses/hresvelgr/Math_ApproachAngleByEighth.c`
- 0819B13C `src/bosses/hresvelgr/Math_ApproachAngleBySixteenth.c`
- 0819B190 `src/bosses/hresvelgr/Math_ApproachAngleByFrameCount.c`
- 0819B200 `src/bosses/hresvelgr/Math_StepAngleTowardTarget.c`
- 0819B244 `src/bosses/hresvelgr/Math_BlendAngleWithTableFactor.c`
- 0819B2A4 `src/bosses/hresvelgr/ScalarApproach_HalfArray.c`
- 0819B2E4 `src/bosses/hresvelgr/Math_ApproachShortArrayByQuarter.c`
- 0819B330 `src/bosses/hresvelgr/Math_ApproachShortArrayByEighth.c`
- 0819B37C `src/bosses/hresvelgr/Math_ApproachShortArrayBySixteenth.c`
- 0819B3C8 `src/bosses/hresvelgr/Math_WrapAngleArrayNearTargets.c`
- 0819B410 `src/bosses/hresvelgr/Math_ClampShortArrayAroundCenters.c`
- 0819B44C `src/bosses/hresvelgr/Math_StepShortArrayTowardTargets.c`
- 0819B488 `src/bosses/hresvelgr/ScalarApproach_ApplyProfileArray.c`
- 0819B4E4 `src/bosses/hresvelgr/Math_ApproachAngleArrayByHalf.c`
- 0819B548 `src/bosses/hresvelgr/Math_ApproachAngleArrayByQuarter.c`
- 0819B5B8 `src/bosses/hresvelgr/Math_ApproachAngleArrayByEighth.c`
- 0819B628 `src/bosses/hresvelgr/Math_ApproachAngleArrayBySixteenth.c`
- 0819B69C `src/bosses/hresvelgr/Math_ApproachAngleArrayByFrameCount.c`
- 0819B734 `src/bosses/hresvelgr/Math_StepAngleArrayTowardTargets.c`
- 0819B794 `src/bosses/hresvelgr/Hresvelgr_ApproachArrayHalf.c`
- 0819B7DC `src/bosses/hresvelgr/Hresvelgr_ApproachArrayQuarter.c`
- 0819B824 `src/bosses/hresvelgr/Hresvelgr_ApproachArrayEighth.c`
- 0819B86C `src/bosses/hresvelgr/Hresvelgr_ApproachArraySixteenth.c`
- 0819B8B4 `src/bosses/hresvelgr/ScalarApproach_ApplyAngleProfileArray.c`
- 0819B930 `src/bosses/hresvelgr/Hresvelgr_GetEnvironmentalLevel.c`
- 0819B96C `src/bosses/hresvelgr/Hresvelgr_SetAnimation.c`
- 0819B9E4 `src/bosses/hresvelgr/Hresvelgr_HasCellOverride.c`
- 0819BA7C `src/bosses/hresvelgr/Hresvelgr_HasAdjacentOverride.c`
- 0819BB18 `src/bosses/hresvelgr/Hresvelgr_EmitFacingMotionBurst.c`
- 0819BCB8 `src/bosses/hresvelgr/Hresvelgr_EmitFacingMotion.c`
- 0819BF34 `src/bosses/hresvelgr/Hresvelgr_SelectPlayerAnimation.c`
- 0819C024 `src/bosses/hresvelgr/Collider_IgnoreCallback.c`
- 0819C028 `src/bosses/hresvelgr/Hresvelgr_InitializeCollider.c`
- 0819C0D0 `src/bosses/hresvelgr/Hresvelgr_OnBodyContact.c`
- 0819C1B8 `src/bosses/hresvelgr/Hresvelgr_OnSecondaryContact.c`
- 0819C29C `src/bosses/hresvelgr/Hresvelgr_BeginDamageReaction.c`
- 0819C3D0 `src/bosses/hresvelgr/ColliderActor_InitBodyCollider.c`
- 0819C484 `src/bosses/hresvelgr/ColliderActor_InitLowerBodyCollider.c`
- 0819C51C `src/bosses/hresvelgr/ColliderActor_UpdateCameraOffset.c`
- 0819C5D4 `src/bosses/hresvelgr/Hresvelgr_GetTravelTarget.c`
- 0819C6AC `src/bosses/hresvelgr/Hresvelgr_SetRandomTravelTarget.c`
- 0819C794 `src/bosses/hresvelgr/SceneMover_SetSideTarget.c`
- 0819C7E4 `src/bosses/hresvelgr/SceneMover_IsNearTarget.c`
- 0819C83C `src/bosses/hresvelgr/DirectionGate_IsAngleInModeRange.c`
- 0819C870 `src/bosses/hresvelgr/Hresvelgr_SetSineScaledVelocity.c`
- 0819C8F8 `src/bosses/hresvelgr/Hresvelgr_SetCosineScaledVelocity.c`
- 0819C980 `src/bosses/hresvelgr/ColliderActor_SetTargetPosition.c`
- 0819CA38 `src/bosses/hresvelgr/Hresvelgr_RefreshTarget.c`
- 0819CB7C `src/bosses/hresvelgr/Hresvelgr_UpdateTravel.c`
- 0819CCEC `src/bosses/hresvelgr/OffsetActor_StepTowardTarget.c`
- 0819CD60 `src/bosses/hresvelgr/Hresvelgr_SteerTowardTarget.c`
- 0819CFEC `src/bosses/hresvelgr/Hresvelgr_TryStartReaction.c`
- 0819D190 `src/bosses/hresvelgr/HresvelgrDebug_CycleAnimation.c`
- 0819D1D0 `src/bosses/hresvelgr/OffsetActor_UpdateRepeatedAnimation.c`
- 0819D2C0 `src/bosses/hresvelgr/OffsetActor_UpdateAnimationSequence.c`
- 0819D394 `src/bosses/hresvelgr/OffsetActor_UpdateExtendedAnimationSequence.c`
- 0819D4D8 `src/bosses/hresvelgr/Hresvelgr_UpdateTerrainManeuver.c`
- 0819D660 `src/bosses/hresvelgr/OffsetActor_UpdateFacingWait.c`
- 0819D718 `src/bosses/hresvelgr/Hresvelgr_UpdateActionTwoRequest.c`
- 0819D768 `src/bosses/hresvelgr/ActorAction_PlayDescentSequence.c`
- 0819D84C `src/bosses/hresvelgr/ActorAction_PlayTetherSequence.c`
- 0819D928 `src/bosses/hresvelgr/Hresvelgr_UpdateRepeatedCharge.c`
- 0819DAB4 `src/bosses/hresvelgr/Hresvelgr_UpdateOpeningAttackCycle.c`
- 0819DD44 `src/bosses/hresvelgr/Hresvelgr_UpdateAttackCycle.c`
- 0819E028 `src/bosses/hresvelgr/Hresvelgr_UpdateActionTwentySevenRequest.c`
- 0819E078 `src/bosses/hresvelgr/Hresvelgr_UpdateActionTwentyEightRequest.c`
- 0819E0BC `src/bosses/hresvelgr/Hresvelgr_UpdateActionTwentyNineRequest.c`
- 0819E0F4 `src/bosses/hresvelgr/Hresvelgr_UpdateActionThirtyRequest.c`
- 0819E12C `src/bosses/hresvelgr/Hresvelgr_UpdateActionThirtyOneRequest.c`
- 0819E170 `src/bosses/hresvelgr/ActorAction_WaitThenChangeBehavior.c`
- 0819E1EC `src/bosses/hresvelgr/HresvelgrState_Hold37.c`
- 0819E25C `src/bosses/hresvelgr/ActorAction_FinishRecoveryAnimation.c`
- 0819E2D4 `src/bosses/hresvelgr/HresvelgrState_Hold35.c`
- 0819E344 `src/bosses/hresvelgr/HresvelgrState_Restart.c`
- 0819E3B4 `src/bosses/hresvelgr/Hresvelgr_BeginLinkedAnimation.c`
- 0819E408 `src/bosses/hresvelgr/Hresvelgr_SelectNextBehavior.c`
- 0819E5EC `src/bosses/hresvelgr/Hresvelgr_UpdatePrimaryBehavior.c`
- 0819E620 `src/bosses/hresvelgr/Hresvelgr_UpdateSecondaryBehavior.c`
- 0819E648 `src/bosses/hresvelgr/Hresvelgr_UpdateTriggerBehavior.c`
- 0819E664 `src/bosses/hresvelgr/Hresvelgr_UpdateActiveMode.c`
- 0819E6A0 `src/bosses/hresvelgr/Hresvelgr_UpdateSecondaryMode.c`
- 0819E6C8 `src/bosses/hresvelgr/Hresvelgr_UpdateTriggerMode.c`
- 0819E6E4 `src/bosses/hresvelgr/Hresvelgr_UpdateBehaviorMode.c`
- 0819E708 `src/bosses/hresvelgr/ActorAnimation_ResetSequence.c`
- 0819E754 `src/bosses/hresvelgr/Actor_SetHeadingVelocity.c`
- 0819E7B0 `src/bosses/hresvelgr/Hresvelgr_ResetAnimationAndRunCallback.c`
- 0819E7F0 `src/bosses/hresvelgr/Hresvelgr_UpdateGroundSlam.c`
- 0819E978 `src/bosses/hresvelgr/Hresvelgr_UpdateHazardVisit.c`
- 0819EAE4 `src/bosses/hresvelgr/ActorAction_UpdateDirectionalAnimation.c`
- 0819EB84 `src/bosses/hresvelgr/DirectionBurst_EmitCenteredFan.c`
- 0819EBD0 `src/bosses/hresvelgr/DirectionBurst_EmitFan.c`
- 0819EC08 `src/bosses/hresvelgr/hresvelgr_burst_phases.c`
- 0819F49C `src/bosses/hresvelgr/DirectionBurst_EmitSpreadTriple.c`
- 0819F4D8 `src/bosses/hresvelgr/DirectionBurst_EmitAxisLine.c`
- 0819F55C `src/bosses/hresvelgr/DirectionBurst_EmitOffset.c`
- 0819F5B4 `src/bosses/hresvelgr/DirectionBurst_EmitStaggeredLine.c`
- 0819F638 `src/bosses/hresvelgr/Hresvelgr_UpdateRandomVolleyPhase.c`
- 0819F788 `src/bosses/hresvelgr/Hresvelgr_UpdateAlternatingVolley.c`
- 0819F954 `src/bosses/hresvelgr/Hresvelgr_UpdateRecoveryPhase.c`
- 0819F9FC `src/bosses/hresvelgr/Hresvelgr_UpdateFacingActionPhase.c`
- 0819FADC `src/bosses/hresvelgr/Hresvelgr_UpdateMotionPhase.c`
- 0819FB4C `src/bosses/hresvelgr/OffsetActor_PlayTargetSequence.c`
- 0819FC34 `src/bosses/hresvelgr/Hresvelgr_UpdateTurningCharge.c`
- 0819FE9C `src/bosses/hresvelgr/Hresvelgr_UpdatePlayerRelease.c`
- 081A04B8 `src/bosses/hresvelgr/OffsetActor_PlayBoundarySequence.c`
- 081A0558 `src/bosses/hresvelgr/Hresvelgr_UpdateTargetMotion.c`
- 081A063C `src/bosses/hresvelgr/Hresvelgr_UpdateAlternatingMotion.c`
- 081A06E4 `src/bosses/hresvelgr/Hresvelgr_PlaySideTargetSequence.c`
- 081A07AC `src/bosses/hresvelgr/Hresvelgr_PlayAscentSequence.c`
- 081A0888 `src/bosses/hresvelgr/Hresvelgr_UpdateAlternatingOrbit.c`
- 081A0954 `src/bosses/hresvelgr/Hresvelgr_PlayDelayedReposition.c`
- 081A09C4 `src/bosses/hresvelgr/Hresvelgr_PlayDescent.c`
- 081A0A88 `src/bosses/hresvelgr/Hresvelgr_PlayTargetedTravel.c`
- 081A0B20 `src/bosses/hresvelgr/Hresvelgr_PlayNearestPointTravel.c`
- 081A0BC8 `src/bosses/hresvelgr/Hresvelgr_UpdateBoundaryBarrage.c`
- 081A0EA4 `src/bosses/hresvelgr/Hresvelgr_EmitRandomMotionBurst.c`
- 081A0FF0 `src/bosses/hresvelgr/Hresvelgr_UpdateOscillatingMotionBurst.c`
- 081A1138 `src/bosses/hresvelgr/Hresvelgr_OnActionTwentyEight.c`
- 081A117C `src/bosses/hresvelgr/Hresvelgr_UpdateRandomAnimation.c`
- 081A1244 `src/bosses/hresvelgr/Hresvelgr_BeginRestAnimation.c`
- 081A12DC `src/bosses/hresvelgr/Hresvelgr_UpdateRisingProjectile.c`
- 081A14FC `src/bosses/hresvelgr/Hresvelgr_PlayDefeatSequence.c`
- 081A1BE0 `src/bosses/hresvelgr/Hresvelgr_UpdateTimedPose.c`
- 081A1CBC `src/bosses/hresvelgr/ActorReaction_BeginCollisionPhase.c`
- 081A1D18 `src/bosses/hresvelgr/Hresvelgr_UpdateFlaggedMotionBurst.c`
- 081A1E5C `src/bosses/hresvelgr/ActorReaction_UpdateCallbackGate.c`
- 081A1EA4 `src/bosses/hresvelgr/Hresvelgr_ApplyRequestedAction.c`
- 081A1EFC `src/bosses/hresvelgr/Hresvelgr_ApplyContactDamage.c`
- 081A2378 `src/bosses/hresvelgr/Hresvelgr_InitializeRadialOffsets.c`
- 081A2430 `src/bosses/hresvelgr/Hresvelgr_DispatchSceneMessages.c`
- 081A26D8 `src/bosses/hresvelgr/Hresvelgr_UpdateAnimationAndTargets.c`
- 081A2858 `src/bosses/hresvelgr/Hresvelgr_UpdateCollisionPresentation.c`
- 081A2BBC `src/bosses/hresvelgr/Hresvelgr_CopyUpdateTable.c`
- 081A2BD4 `src/bosses/hresvelgr/ActorReaction_Tick.c`
- 081A2C3C `src/bosses/hresvelgr/Hresvelgr_Destroy.c`
- 081A2C80 `src/bosses/hresvelgr/Hresvelgr_InitFromScript.c`
- 081A3270 `src/bosses/hresvelgr/Hresvelgr_Create.c`
- 081A32CC `src/bosses/hresvelgr/Hresvelgr_GetAnimationIdentifier.c`
- 081A32E0 `src/bosses/hresvelgr/Hresvelgr_SetLinkedActor.c`
- 081A32EC `src/bosses/hresvelgr/EffectVariant_SetProperties.c`
- 081A3340 `src/bosses/hresvelgr/Hresvelgr_FindInactiveShot.c`
- 081A3380 `src/bosses/hresvelgr/Hresvelgr_ReleaseShot.c`
- 081A33B8 `src/bosses/hresvelgr/Hresvelgr_TickShot.c`
- 081A3430 `src/bosses/hresvelgr/Hresvelgr_UpdateShots.c`
- 081A3468 `src/bosses/hresvelgr/Hresvelgr_DestroyShotPool.c`
- 081A349C `src/bosses/hresvelgr/Hresvelgr_OnShotCollision.c`
- 081A34B4 `src/bosses/hresvelgr/Hresvelgr_InitShotCollider.c`
- 081A3554 `src/bosses/hresvelgr/Hresvelgr_InitializeShots.c`
- 081A3600 `src/bosses/hresvelgr/Hresvelgr_InitShotPool.c`
- 081A3634 `src/bosses/hresvelgr/DirectionBurst_EmitConfigured.c`
- 081A36FC `src/bosses/hresvelgr/Hresvelgr_KillShotPoolTask.c`
- 081A3710 `src/bosses/hresvelgr/Hresvelgr_CreateShotPool.c`
- 081A376C `src/bosses/hresvelgr/DirectionBurst_Emit.c`
- 081A37BC `src/bosses/hresvelgr/Hresvelgr_GetHomingShotTargetAngle.c`
- 081A37E0 `src/bosses/hresvelgr/HresvelgrEffectPool_FindIdleActiveEntry.c`
- 081A3828 `src/bosses/hresvelgr/EffectEntry_Release.c`
- 081A388C `src/bosses/hresvelgr/HresvelgrEffectPool_AllocateEntry.c`
- 081A398C `src/bosses/hresvelgr/HresvelgrEffectPool_ReleaseTetherNearAnchor.c`
- 081A39E0 `src/bosses/hresvelgr/HresvelgrEffectPool_UpdateEntry.c`
- 081A3D00 `src/bosses/hresvelgr/HresvelgrEffectPool_UpdateActiveEntries.c`
- 081A3D50 `src/bosses/hresvelgr/Hresvelgr_DestroyHomingShotPool.c`
- 081A3D90 `src/bosses/hresvelgr/Hresvelgr_OnHomingShotCollision.c`
- 081A3DA8 `src/bosses/hresvelgr/Hresvelgr_InitHomingShotCollider.c`
- 081A3E48 `src/bosses/hresvelgr/HresvelgrEffectPool_CreateEntries.c`
- 081A3F04 `src/bosses/hresvelgr/HresvelgrEffectPool_Initialize.c`
- 081A3F70 `src/bosses/hresvelgr/HresvelgrEffectPool_KillTask.c`
- 081A3F84 `src/bosses/hresvelgr/HresvelgrEffectPool_Create.c`
- 081A3FDC `src/bosses/hresvelgr/HresvelgrEffectPool_CreateEntry.c`
- 081A4020 `src/bosses/hresvelgr/Hresvelgr_FindInactiveEffect.c`
- 081A4064 `src/bosses/hresvelgr/HresvelgrMotion_UpdatePosition.c`
- 081A4100 `src/bosses/hresvelgr/HresvelgrMotion_Create.c`
- 081A427C `src/bosses/hresvelgr/Hresvelgr_ReleaseEffect.c`
- 081A42AC `src/bosses/hresvelgr/HresvelgrMotion_UpdateFalling.c`
- 081A4420 `src/bosses/hresvelgr/HresvelgrMotion_UpdateTimedFallingSprite.c`
- 081A4594 `src/bosses/hresvelgr/Hresvelgr_UpdateMotionEntry.c`
- 081A46B0 `src/bosses/hresvelgr/Hresvelgr_UpdateEffects.c`
- 081A46EC `src/bosses/hresvelgr/Hresvelgr_DestroyEffectPool.c`
- 081A4718 `src/bosses/hresvelgr/EffectSpritePool_InitializeEntries.c`
- 081A4760 `src/bosses/hresvelgr/EffectSpritePool_Initialize.c`
- 081A47D0 `src/bosses/hresvelgr/HresvelgrMotion_KillManagerTask.c`
- 081A47E4 `src/bosses/hresvelgr/Hresvelgr_CreateEffectPool.c`
- 081A4834 `src/bosses/hresvelgr/HresvelgrMotion_SetEnabled.c`
- 081A488C `src/bosses/hresvelgr/HresvelgrMotion_CreateConfigured.c`
- 081A48E0 `src/bosses/hresvelgr/HresvelgrMotion_CreateWithDelta.c`
- 081A492C `src/bosses/hresvelgr/Hresvelgr_SetFallingAttackState.c`
- 081A4940 `src/bosses/hresvelgr/Hresvelgr_FindFreeProjectileSlot.c`
- 081A4984 `src/bosses/hresvelgr/Hresvelgr_InitializeProjectile.c`
- 081A4A78 `src/bosses/hresvelgr/Hresvelgr_ReleaseProjectile.c`
- 081A4AB4 `src/bosses/hresvelgr/Hresvelgr_EmitImpactExplosions.c`
- 081A4B80 `src/bosses/hresvelgr/Hresvelgr_RepelNearbyTetherActor.c`
- 081A4BC8 `src/bosses/hresvelgr/Hresvelgr_UpdateProjectileImpact.c`
- 081A4BF8 `src/bosses/hresvelgr/Hresvelgr_UpdateFallingProjectile.c`
- 081A4D8C `src/bosses/hresvelgr/Hresvelgr_UpdateProjectilePool.c`
- 081A4DB4 `src/bosses/hresvelgr/Hresvelgr_DestroyProjectilePool.c`
- 081A4DF0 `src/bosses/hresvelgr/Hresvelgr_InitializeProjectilePool.c`
- 081A4ED8 `src/bosses/hresvelgr/Hresvelgr_KillProjectilePoolTask.c`
- 081A4EEC `src/bosses/hresvelgr/Hresvelgr_CreateProjectilePool.c`
- 081A4F48 `src/bosses/hresvelgr/Hresvelgr_SpawnProjectile.c`
- 081A4F78 `src/bosses/hresvelgr/Hresvelgr_ResetMotionState.c`
- 081A4FE8 `src/bosses/hresvelgr/Hresvelgr_UpdateFallingMotion.c`
- 081A5100 `src/bosses/hresvelgr/TimedEffect_UpdateShutdown.c`
- 081A516C `src/bosses/hresvelgr/Hresvelgr_UpdateMovingProjectile.c`
- 081A5198 `src/bosses/hresvelgr/Hresvelgr_DestroyMovingProjectile.c`
- 081A51B8 `src/bosses/hresvelgr/Hresvelgr_InitializeMotionCollider.c`
- 081A522C `src/bosses/hresvelgr/Hresvelgr_InitializeFallingActor.c`
- 081A5314 `src/bosses/hresvelgr/Hresvelgr_CreateMovingProjectile.c`
- 081A5360 `src/bosses/hresvelgr/DamageNumberDisplay_ShowWithDefaultScale.c`
- 081A5394 `src/bosses/vanargand/Vanargand_NudgeScreenPositionWithA.c`
- 081A53E8 `src/bosses/vanargand/Vanargand_NudgeScreenPositionWithB.c`
- 081A543C `src/bosses/vanargand/Vanargand_NudgeWorldPositionWithA.c`
- 081A54F0 `src/bosses/vanargand/Vanargand_NudgeWorldPositionWithB.c`
- 081A55A4 `src/bosses/vanargand/Vanargand_ResetPaletteTransition.c`
- 081A55D4 `src/bosses/vanargand/Vanargand_BlendPaletteBanks.c`
- 081A5614 `src/bosses/vanargand/Vanargand_UpdatePaletteTransition.c`
- 081A6104 `src/bosses/vanargand/positioned_effect.c`
- 081A681C `src/bosses/vanargand/ScreenPalette_UpdateTransition.c`
- 081A68CC `src/bosses/vanargand/Vanargand_StopActionSequence.c`
- 081A68E4 `src/bosses/vanargand/Vanargand_StartActionSequence.c`
- 081A68F8 `src/bosses/vanargand/Vanargand_AdvanceEffectStageOne.c`
- 081A690C `src/bosses/vanargand/Vanargand_AdvanceEffectStageThree.c`
- 081A6920 `src/bosses/vanargand/ScreenPalette_UpdateState.c`
- 081A6A08 `src/bosses/vanargand/Vanargand_TestProjectedHorizontalRange.c`
- 081A6AEC `src/bosses/vanargand/Vanargand_GetTargetLateralDistance.c`
- 081A6C24 `src/bosses/vanargand/Vanargand_UpdateCameraOffset.c`
- 081A6D0C `src/bosses/vanargand/Camera_UpdatePlayerBlendOffset.c`
- 081A6DCC `src/bosses/vanargand/Camera_BlendOffset.c`
- 081A6E9C `src/bosses/vanargand/Vanargand_SetPendingCue.c`
- 081A6EBC `src/bosses/vanargand/Vanargand_OnPartTrigger.c`
- 081A6EF8 `src/bosses/vanargand/Vanargand_OnPartContact.c`
- 081A6F34 `src/bosses/vanargand/Vanargand_InitPartCollider.c`
- 081A6FC8 `src/bosses/vanargand/Vanargand_RemovePartSprites.c`
- 081A6FF4 `src/bosses/vanargand/VanargandPair_InitAuxiliarySprite.c`
- 081A7040 `src/bosses/vanargand/Vanargand_InitPart.c`
- 081A70F8 `src/bosses/vanargand/Vanargand_UpdatePartCollision.c`
- 081A7204 `src/bosses/vanargand/Vanargand_ApplyPartDamage.c`
- 081A72E8 `src/bosses/vanargand/Vanargand_UpdatePartAnimation.c`
- 081A7454 `src/bosses/vanargand/Vanargand_UpdateMode26.c`
- 081A74A4 `src/bosses/vanargand/Vanargand_UpdateMode27.c`
- 081A74F4 `src/bosses/vanargand/Vanargand_UpdateMode2.c`
- 081A7574 `src/bosses/vanargand/Vanargand_UpdateMode28.c`
- 081A75C4 `src/bosses/vanargand/Vanargand_UpdateMode16.c`
- 081A7614 `src/bosses/vanargand/Vanargand_UpdateMode13.c`
- 081A7664 `src/bosses/vanargand/VanargandPair_RunSelectionScript.c`
- 081A76C8 `src/bosses/vanargand/Vanargand_BeginExitTransition.c`
- 081A770C `src/bosses/vanargand/VanargandPair_UpdateTimedExit.c`
- 081A7760 `src/bosses/vanargand/Vanargand_UpdateIdleTransition.c`
- 081A77B0 `src/bosses/vanargand/Vanargand_UpdateActiveExitTransition.c`
- 081A780C `src/bosses/vanargand/Vanargand_DispatchPrimaryState.c`
- 081A7828 `src/bosses/vanargand/VanargandPair_DispatchTransitionCommands.c`
- 081A7A0C `src/bosses/vanargand/VanargandPair_AdvancePairState.c`
- 081A7AD0 `src/bosses/vanargand/VanargandPair_AdvanceConditionalPairState.c`
- 081A7BE0 `src/bosses/vanargand/Vanargand_UpdateModeEffect.c`
- 081A7C10 `src/bosses/vanargand/VanargandPair_SelectPairTransition.c`
- 081A7C94 `src/bosses/vanargand/VanargandPair_UpdatePairConditions.c`
- 081A7D80 `src/bosses/vanargand/VanargandPair_ApplyPairTransition.c`
- 081A7EA0 `src/bosses/vanargand/VanargandPair_RequestPairReaction.c`
- 081A7FC0 `src/bosses/vanargand/Vanargand_UpdatePairEntry.c`
- 081A8044 `src/bosses/vanargand/VanargandPair_UpdateDelayedPairState.c`
- 081A809C `src/bosses/vanargand/VanargandPair_UpdateActiveTransition.c`
- 081A8100 `src/bosses/vanargand/Vanargand_UpdateTimedMode4.c`
- 081A815C `src/bosses/vanargand/Vanargand_UpdateTimedMode5.c`
- 081A81B8 `src/bosses/vanargand/Vanargand_UpdateTimedMode6.c`
- 081A8214 `src/bosses/vanargand/Vanargand_UpdateModeCycle.c`
- 081A82C4 `src/bosses/vanargand/Vanargand_UpdateTimedMode10.c`
- 081A8320 `src/bosses/vanargand/VanargandPair_UpdateActivePairState.c`
- 081A8378 `src/bosses/vanargand/Vanargand_UpdateVariantEntry.c`
- 081A8408 `src/bosses/vanargand/Vanargand_UpdateMode9Transition.c`
- 081A84B0 `src/bosses/vanargand/Vanargand_UpdateMode3Transition.c`
- 081A8550 `src/bosses/vanargand/Vanargand_UpdateEntryTransition.c`
- 081A85AC `src/bosses/vanargand/Vanargand_UpdateTargetFlagTransition.c`
- 081A8638 `src/bosses/vanargand/Vanargand_UpdateProximityTransition.c`
- 081A8718 `src/bosses/vanargand/Vanargand_UpdateTimedMode13.c`
- 081A8774 `src/bosses/vanargand/VanargandPair_ResetPairMode.c`
- 081A87D0 `src/bosses/vanargand/ActorSoundPhase_UpdateStop.c`
- 081A8820 `src/bosses/vanargand/ActorSoundPhase_UpdateConditionalStop.c`
- 081A8888 `src/bosses/vanargand/Vanargand_UpdateTimedAlternateTransition.c`
- 081A8938 `src/bosses/vanargand/Vanargand_UpdateQueuedActionTransition.c`
- 081A8A0C `src/bosses/vanargand/Vanargand_UpdateMode23Transition.c`
- 081A8A74 `src/bosses/vanargand/Vanargand_UpdateMode20.c`
- 081A8AE4 `src/bosses/vanargand/Vanargand_UpdateMode24Transition.c`
- 081A8B28 `src/bosses/vanargand/Vanargand_UpdateMode25Transition.c`
- 081A8BA4 `src/bosses/vanargand/ActorSoundPhase_EnterPhase21.c`
- 081A8C00 `src/bosses/vanargand/Vanargand_DispatchSecondaryState.c`
- 081A8C1C `src/bosses/vanargand/Vanargand_RunSecondaryPhaseCallback.c`
- 081A8C38 `src/bosses/vanargand/Vanargand_RunInterruptibleModeCallback.c`
- 081A8C64 `src/bosses/vanargand/Vanargand_RunSecondaryModeCallback.c`
- 081A8C80 `src/bosses/vanargand/Vanargand_RunSharedModeCallback.c`
- 081A8C9C `src/bosses/vanargand/Vanargand_RunModeCallback.c`
- 081A8CC0 `src/bosses/vanargand/ActorSoundPhase_StartFlaggedAnimation.c`
- 081A8D2C `src/bosses/vanargand/Vanargand_UpdateMotionTrack.c`
- 081A8E08 `src/bosses/vanargand/Vanargand_UpdateCaptureSetup.c`
- 081A8F48 `src/bosses/vanargand/Vanargand_UpdatePlayerDrain.c`
- 081A9178 `src/bosses/vanargand/Vanargand_UpdateTargetDash.c`
- 081A93A0 `src/bosses/vanargand/Vanargand_UpdateMovingPairAttack.c`
- 081A95A8 `src/bosses/vanargand/Vanargand_UpdatePairedAttack.c`
- 081A96E0 `src/bosses/vanargand/Vanargand_UpdateSequencedPairAttack.c`
- 081A9910 `src/bosses/vanargand/Vanargand_UpdateSynchronizedPairAttack.c`
- 081A9BB4 `src/bosses/vanargand/Vanargand_UpdateFacingPairAttack.c`
- 081A9DDC `src/bosses/vanargand/Vanargand_UpdateAlternatingPairAttack.c`
- 081A9F88 `src/bosses/vanargand/Vanargand_UpdateChargedPairAttack.c`
- 081AA178 `src/bosses/vanargand/Vanargand_UpdateRepeatedPairAttack.c`
- 081AA330 `src/bosses/vanargand/vanargand_actions.c`
- 081AAE10 `src/bosses/vanargand/Vanargand_UpdateLeapTrack.c`
- 081AAFC0 `src/bosses/vanargand/Vanargand_UpdateAnimationGate.c`
- 081AB078 `src/bosses/vanargand/Vanargand_UpdatePaletteLeap.c`
- 081AB3DC `src/bosses/vanargand/ActorSoundPhase_StartTimedAnimation.c`
- 081AB438 `src/bosses/vanargand/Vanargand_UpdateOffsetMotion.c`
- 081AB50C `src/bosses/vanargand/Vanargand_RunDefeatSequence.c`
- 081AB904 `src/bosses/vanargand/Vanargand_UpdatePartDebugControls.c`
- 081ABA64 `src/bosses/vanargand/Vanargand_UpdateChargeSequence.c`
- 081AC954 `src/bosses/vanargand/Vanargand_OnPrimaryStopState.c`
- 081AC9A8 `src/bosses/vanargand/ActorSoundPhase_StartAnimation15.c`
- 081ACA10 `src/bosses/vanargand/ActorSoundPhase_StartAnimation4.c`
- 081ACA78 `src/bosses/vanargand/Vanargand_OnAlternateStopState.c`
- 081ACAC4 `src/bosses/vanargand/Vanargand_WaitForActionRelease.c`
- 081ACB60 `src/bosses/vanargand/Vanargand_UpdateDelayedPartAnimation.c`
- 081ACC24 `src/bosses/vanargand/Vanargand_ApplyPendingDamage.c`
- 081AD0D0 `src/bosses/vanargand/Vanargand_ApplyRequestedMode.c`
- 081AD3C0 `src/bosses/vanargand/Vanargand_UpdateStateCallback.c`
- 081AD3E8 `src/bosses/vanargand/Vanargand_UpdateAnimationAndTargets.c`
- 081AD564 `src/bosses/vanargand/Vanargand_UpdatePresentation.c`
- 081ADBB8 `src/bosses/vanargand/Vanargand_CycleDebugAnimation.c`
- 081ADBF8 `src/bosses/vanargand/Vanargand_OnDamage.c`
- 081ADD0C `src/bosses/vanargand/Vanargand_Update.c`
- 081ADD5C `src/bosses/vanargand/Vanargand_DestroyAnimatedPart.c`
- 081ADD7C `src/bosses/vanargand/Vanargand_DestroyPartSprites.c`
- 081ADD9C `src/bosses/vanargand/SceneComposite_Destroy.c`
- 081ADDF0 `src/bosses/vanargand/HresvelgrChild_Init.c`
- 081ADEAC `src/bosses/vanargand/Vanargand_InitBackgroundAttachment.c`
- 081ADF38 `src/bosses/vanargand/Vanargand_InitSpriteGroup.c`
- 081ADFB8 `src/bosses/vanargand/SceneBackdrop_Initialize.c`
- 081AE008 `src/bosses/vanargand/Vanargand_InitAnimatedAttachment.c`
- 081AE0C0 `src/bosses/vanargand/Vanargand_Init.c`
- 081AF488 `src/bosses/vanargand/Vanargand_Create.c`
- 081AF4F4 `src/bosses/vanargand/Vanargand_ResetFromScript.c`
- 081AF540 `src/bosses/vanargand/Vanargand_ProjectEffectOffset.c`
- 081AF5A0 `src/bosses/vanargand/SceneAnimation_SelectSequence.c`
- 081AF5EC `src/bosses/vanargand/Vanargand_UpdateTransientEffect.c`
- 081AF628 `src/bosses/vanargand/Vanargand_DestroyTransientEffect.c`
- 081AF640 `src/bosses/vanargand/Vanargand_InitTransientEffect.c`
- 081AF6F4 `src/bosses/vanargand/Vanargand_CreateTransientEffect.c`
- 081AF738 `src/bosses/vanargand/PairedSceneActor_ShowDamageNumber.c`
- 081AF76C `src/bosses/vanargand/Vanargand_ResetState.c`
- 081AF7F4 `src/bosses/vanargand/PairedSceneActor_ApplyHalfDamage.c`
- 081AF9E8 `src/bosses/vanargand/Vanargand_EmitPartTrail.c`
- 081AFA28 `src/bosses/vanargand/VanargandCombat_BeginTimedState.c`
- 081AFABC `src/bosses/vanargand/VanargandCombat_OnColliderEventNoOp.c`
- 081AFAC0 `src/bosses/vanargand/VanargandCombat_InitializeContact.c`
- 081AFB94 `src/bosses/vanargand/VanargandCombat_InitializeCollider.c`
- 081AFC50 `src/bosses/vanargand/VanargandCombat_InitializeBodyCollider.c`
- 081AFD04 `src/bosses/vanargand/Vanargand_ClearPartContact.c`
- 081AFD10 `src/bosses/vanargand/PairedSceneActor_UpdateHalfPresentation.c`
- 081AFF98 `src/bosses/vanargand/PairedSceneActor_ReenterHalfState.c`
- 081B0018 `src/bosses/vanargand/PairedSceneActor_InitializeHalf.c`
- 081B019C `src/bosses/vanargand/VanargandCombat_Deactivate.c`
- 081B0244 `src/bosses/vanargand/Vanargand_OnPartIdle.c`
- 081B0248 `src/bosses/vanargand/Vanargand_SpawnPartEmergenceEffects.c`
- 081B03C0 `src/bosses/vanargand/PairedSceneActor_UpdatePlayerCapture.c`
- 081B08B8 `src/bosses/vanargand/VanargandCombat_UpdatePlayerApproach.c`
- 081B0F34 `src/bosses/vanargand/VanargandCombat_UpdatePlayerCapture.c`
- 081B118C `src/bosses/vanargand/VanargandCombat_BeginPlayerRelease.c`
- 081B1334 `src/bosses/vanargand/VanargandCombat_UpdateGuardedApproach.c`
- 081B18C8 `src/bosses/vanargand/VanargandCombat_UpdateRisingStrike.c`
- 081B1B90 `src/bosses/vanargand/VanargandCombat_UpdateFlankingStrike.c`
- 081B1E24 `src/bosses/vanargand/vanargand_parts.c`
- 081B61E0 `src/bosses/vanargand/PairedSceneActor_ApplyToHalf.c`
- 081B6244 `src/bosses/vanargand/PairedSceneActor_ApplyToSelectedHalves.c`
- 081B6310 `src/bosses/vanargand/PairedSceneActor_SetResetValues.c`
- 081B6354 `src/bosses/vanargand/PairedSceneActor_InitHalves.c`
- 081B63F4 `src/bosses/vanargand/Vanargand_SetPartAnimationParameter.c`
- 081B6410 `src/bosses/vanargand/Vanargand_SetPairedMotionParameter.c`
- 081B6424 `src/bosses/vanargand/Vanargand_SetPairedEffectParameter.c`
- 081B643C `src/bosses/vanargand/Vanargand_IsEitherComponentFlag40Set.c`
- 081B646C `src/bosses/vanargand/PairedSceneActor_ApplyToActiveHalf.c`
- 081B64D4 `src/bosses/vanargand/PairedSceneActor_AreSelectedHalvesFinished.c`
- 081B654C `src/bosses/vanargand/PairedSceneActor_GetActiveMask.c`
- 081B658C `src/bosses/vanargand/ScenePair_CountPositiveCounters.c`
- 081B65CC `src/bosses/vanargand/Vanargand_GetComponentWithFlag10.c`
- 081B6604 `src/bosses/vanargand/ActorEffect_UpdateFadeFrame.c`
- 081B6668 `src/bosses/vanargand/VanargandEffect_UpdateLifetime.c`
- 081B6690 `src/bosses/vanargand/VanargandEffect_Update.c`
- 081B66C8 `src/bosses/vanargand/VanargandEffect_Destroy.c`
- 081B66E0 `src/bosses/vanargand/VanargandEffect_Initialize.c`
- 081B67B0 `src/bosses/vanargand/VanargandEffect_Create.c`
- 081B6810 `src/bosses/vanargand/vanargand_projectiles.c`
- 081EC380 `src/bosses/vanargand/VanargandHead_InitResources.c`
- 081EC384 `src/bosses/vanargand/VanargandHead_IsReady.c`
- 081EC388 `src/bosses/vanargand/ActorEffect_SpawnRandomizedBurst.c`
- 081EC4AC `src/bosses/vanargand/ActorEffect_SpawnBurstAtAnchor.c`
- 081EC5C8 `src/bosses/vanargand/VanargandHead_EmitPeriodicParticles.c`
- 081EC5F8 `src/bosses/vanargand/VanargandHead_EmitPeriodicBursts.c`
- 081EC628 `src/bosses/vanargand/ScreenLayers_ShowPair.c`
- 081EC670 `src/bosses/vanargand/ScreenLayers_HidePair.c`
- 081EC6BC `src/bosses/vanargand/ActorDisplay_UpdateScreenAnchor.c`
- 081EC7D8 `src/bosses/vanargand/ActorDisplay_UpdateForegroundSprite.c`
- 081EC974 `src/bosses/vanargand/ActorDisplay_UpdateAccentSprite.c`
- 081ECADC `src/bosses/vanargand/ActorDisplay_RefreshScreenLayer.c`
- 081ECB60 `src/bosses/vanargand/ScreenLayers_SelectRandomVariant.c`
- 081ECBC0 `src/bosses/vanargand/ActorEffect_SpawnOffsetEffect.c`
- 081ECC70 `src/bosses/vanargand/ActorMotion_AdvanceTowardScreenTarget.c`
- 081ECD44 `src/bosses/vanargand/SceneMover_ApproachScreenX.c`
- 081ECE80 `src/bosses/vanargand/SceneMover_StepPastScreenX.c`
- 081ECF18 `src/bosses/vanargand/VanargandHead_UpdateIdleDisplay.c`
- 081ED1A4 `src/bosses/vanargand/VanargandHead_UpdatePlayerFollowingDisplay.c`
- 081ED5F4 `src/bosses/vanargand/VanargandHead_UpdateMovingDisplay.c`
- 081ED89C `src/bosses/vanargand/VanargandHead_UpdateUnusedState.c`
- 081ED8A0 `src/bosses/vanargand/VanargandHead_UpdateDelayedMovement.c`
- 081EDB74 `src/bosses/vanargand/VanargandHead_UpdateLeftDeparture.c`
- 081EDE4C `src/bosses/vanargand/VanargandHead_UpdatePastEdgeDeparture.c`
- 081EE130 `src/bosses/vanargand/VanargandHead_UpdatePeriodicEffectAction.c`
- 081EE518 `src/bosses/vanargand/VanargandHead_UpdateHitSensitiveDeparture.c`
- 081EEAC4 `src/bosses/vanargand/VanargandHead_DestroyTask.c`
- 081EEAD8 `src/bosses/vanargand/VanargandHead_UpdatePaletteDispersal.c`
- 081EEDDC `src/bosses/vanargand/VanargandHead_UpdateCoordinateAdvance.c`
- 081EEE30 `src/bosses/vanargand/VanargandHead_UpdateEndingIdle.c`
- 081EEE34 `src/bosses/vanargand/SceneMover_InterpolateScreenX.c`
- 081EEEBC `src/bosses/vanargand/VanargandHead_UpdateFinalIdle.c`
- 081EEEC0 `src/bosses/vanargand/VanargandHead_RefreshScreenLayer.c`
- 081EEECC `src/bosses/vanargand/VanargandHead_UpdateShakingDeparture.c`
- 081EF12C `src/bosses/vanargand/VanargandHead_UpdateClearEntered.c`
- 081EF140 `src/bosses/vanargand/VanargandHead_TickStateCallback.c`
- 081EF14C `src/bosses/vanargand/VanargandHead_EnterIdleState.c`
- 081EF1A0 `src/bosses/vanargand/VanargandHead_EnterMovementState.c`
- 081EF1F4 `src/bosses/vanargand/VanargandHead_EnterAlternateMovementState.c`
- 081EF248 `src/bosses/vanargand/VanargandHead_EnterRandomizedActionState.c`
- 081EF29C `src/bosses/vanargand/VanargandHead_EnterSequenceTwoActionState.c`
- 081EF2F0 `src/bosses/vanargand/VanargandHead_EnterDelayedMovementState.c`
- 081EF344 `src/bosses/vanargand/VanargandHead_UpdateMainStateTransition.c`
- 081EF398 `src/bosses/vanargand/VanargandHead_UpdateAlternateStateTransition.c`
- 081EF3EC `src/bosses/vanargand/VanargandHead_UpdateDestroyTransition.c`
- 081EF440 `src/bosses/vanargand/VanargandHead_UpdateMotionPhase.c`
- 081EF4D8 `src/bosses/vanargand/VanargandHead_UpdateEndingTransition.c`
- 081EF6FC `src/bosses/vanargand/VanargandHead_UpdateSecondaryDestroyTransition.c`
- 081EF750 `src/bosses/vanargand/VanargandHead_BeginOffscreenSelection.c`
- 081EF7A8 `src/bosses/vanargand/ScreenPhase_BeginSelection.c`
- 081EF804 `src/bosses/vanargand/VanargandHead_EnterHorizontalTweenState.c`
- 081EF880 `src/bosses/vanargand/VanargandHead_BeginFinalTransition.c`
- 081EF8F0 `src/bosses/vanargand/VanargandHead_UpdatePrimaryTransitionWait.c`
- 081EF914 `src/bosses/vanargand/VanargandHead_UpdateEndingScene.c`
- 081EFE84 `src/bosses/vanargand/VanargandHead_UpdateTransitionDisplay.c`
- 081F00FC `src/bosses/vanargand/VanargandHead_AdvanceToHorizontalTween.c`
- 081F0190 `src/bosses/vanargand/VanargandHead_UpdateSecondaryTransitionWait.c`
- 081F01B4 `src/bosses/vanargand/VanargandHead_DispatchPhaseCallback.c`
- 081F01D0 `src/bosses/vanargand/VanargandHead_DispatchPrimaryModeCallback.c`
- 081F01EC `src/bosses/vanargand/VanargandHead_DispatchSecondaryModeCallback.c`
- 081F0208 `src/bosses/vanargand/VanargandHead_DispatchUpdateCallback.c`
- 081F022C `src/bosses/vanargand/ScreenPhase_DampenMotion.c`
- 081F029C `src/bosses/vanargand/ActorReaction_MarkSequenceHit.c`
- 081F02EC `src/bosses/vanargand/VanargandHead_BeginScaledCooldown.c`
- 081F0384 `src/bosses/vanargand/VanargandHead_InitCollider.c`
- 081F0464 `src/bosses/vanargand/VanargandHead_InitSecondaryCollider.c`
- 081F053C `src/bosses/vanargand/VanargandHead_InitContactCollider.c`
- 081F05D0 `src/bosses/vanargand/VanargandHead_OnTargetContact.c`
- 081F065C `src/bosses/vanargand/VanargandHead_RegisterRenderCallback.c`
- 081F0678 `src/bosses/vanargand/VanargandHead_IgnoreResponse.c`
- 081F067C `src/bosses/vanargand/VanargandHead_SetMotionMode.c`
- 081F0734 `src/bosses/vanargand/VanargandHead_DispatchPendingCommands.c`
- 081F0E24 `src/bosses/vanargand/VanargandHead_InitBackgroundAndMotion.c`
- 081F0F68 `src/bosses/vanargand/VanargandHead_InitDisplaySprites.c`
- 081F1240 `src/bosses/vanargand/VanargandHead_RemoveSprites.c`
- 081F1260 `src/bosses/vanargand/VanargandHead_ResetDisplayState.c`
- 081F1274 `src/bosses/vanargand/VanargandHead_UpdatePresentation.c`
- 081F1B14 `src/bosses/vanargand/VanargandHead_Update.c`
- 081F1BF8 `src/bosses/vanargand/VanargandHead_OnDestroy.c`
- 081F1C2C `src/bosses/vanargand/VanargandHead_InitFromScript.c`
- 081F2034 `src/bosses/vanargand/VanargandHead_Create.c`
- 081F2084 `src/bosses/vanargand/VanargandHead_ReturnZero.c`
- 081F2088 `src/bosses/vanargand/VanargandHead_SetMotionModeFromScript.c`
- 081F213C `src/bosses/vanargand/VanargandHead_SetTimerFromScript.c`
- 081F2190 `src/bosses/vanargand/Vector3_AddComponents.c`
- 081F21B0 `src/bosses/vanargand/Vector3_CopyComponents.c`
- 081F21C0 `src/bosses/vanargand/MotionEffectPool_FindFreeEntry.c`
- 081F21F4 `src/bosses/vanargand/MotionEffectPool_OnRenderComplete.c`
- 081F21F8 `src/bosses/vanargand/VanargandHead_OnEffectMotionComplete.c`
- 081F2208 `src/bosses/vanargand/SpriteTrail_InitializeEntry.c`
- 081F23A0 `src/bosses/vanargand/SpriteGroup_RemoveSlot.c`
- 081F2404 `src/bosses/vanargand/SpriteTrail_UpdatePositions.c`
- 081F2534 `src/bosses/vanargand/SpriteTrail_BeginImpact.c`
- 081F25A4 `src/bosses/vanargand/SpriteTrail_UpdateLaunch.c`
- 081F2678 `src/bosses/vanargand/SpriteGroup_UpdateExpiringSlot.c`
- 081F26BC `src/bosses/vanargand/SpriteGroup_UpdateSlots.c`
- 081F2700 `src/bosses/vanargand/VanargandHead_DestroyEffectPool.c`
- 081F273C `src/bosses/vanargand/VanargandHead_InitEffectPool.c`
- 081F2764 `src/bosses/vanargand/VanargandHead_CreateEffectPool.c`
- 081F27A4 `src/bosses/vanargand/SpriteTrail_InitCollider.c`
- 081F2838 `src/bosses/vanargand/SpriteTrail_InitRenderCollider.c`
- 081F28C4 `src/bosses/vanargand/SpriteTrail_CreateFixedEffect.c`
- 081F2A08 `src/bosses/vanargand/SpriteTrail_CreateMotionEffect.c`
- 081F2B70 `src/bosses/vanargand/SpriteTrail_ExpireIdleEntries.c`
- 081F2BB0 `src/bosses/vanargand/VanargandHead_UpdateImpactSprite.c`
- 081F2BFC `src/bosses/vanargand/VanargandHead_DestroyImpactSprite.c`
- 081F2C0C `src/bosses/vanargand/VanargandHead_InitImpactSprite.c`
- 081F2C64 `src/bosses/vanargand/TimedSprite_Init.c`
- 081F2C8C `src/bosses/vanargand/VanargandHead_CreateImpactSprite.c`
- 081F2CD4 `src/bosses/ratatosk/ActorResource_GetFixedId.c`
- 081F2CE4 `src/bosses/ratatosk/Ratatosk_GetDefaultPaletteIndex.c`
- 081F2CEC `src/bosses/ratatosk/PaletteEffect_RefreshPalette.c`
- 081F2D80 `src/bosses/ratatosk/Ratatosk_OscillateScale.c`
- 081F2DE8 `src/bosses/ratatosk/ActorProximity_UpdateSquaredDistances.c`
- 081F2E34 `src/bosses/ratatosk/Ratatosk_UpdatePointDistancesToPlayer.c`
- 081F2E88 `src/bosses/ratatosk/SceneDistance_UpdateLinkedDistances.c`
- 081F2EE0 `src/bosses/ratatosk/SceneDistance_UpdateLinkedTargetDistances.c`
- 081F2F38 `src/bosses/ratatosk/Ratatosk_FindPointNearestPlayer.c`
- 081F2F64 `src/bosses/ratatosk/Ratatosk_FindPointNearestReference.c`
- 081F2F90 `src/bosses/ratatosk/Ratatosk_FindPointFarthestFromPlayer.c`
- 081F3084 `src/bosses/ratatosk/Ratatosk_FindPointFarthestFromPosition.c`
- 081F30F0 `src/bosses/ratatosk/Ratatosk_GetRandomMovementPoint.c`
- 081F3130 `src/bosses/ratatosk/ratatosk_player_offsets.c`
- 081F32C8 `src/bosses/ratatosk/Ratatosk_IsPositionOutsideArena.c`
- 081F330C `src/bosses/ratatosk/Ratatosk_FindActiveTargetNearestPlayer.c`
- 081F333C `src/bosses/ratatosk/Ratatosk_FindActiveTargetNearestReference.c`
- 081F336C `src/bosses/ratatosk/Ratatosk_FindActiveTargetFarthestFromPlayer.c`
- 081F339C `src/bosses/ratatosk/Ratatosk_FindActiveTargetFarthestFromReference.c`
- 081F33CC `src/bosses/ratatosk/Ratatosk_ClearOrbPointActive.c`
- 081F33F0 `src/bosses/ratatosk/SceneDistance_ClearLinkedEntry.c`
- 081F3414 `src/bosses/ratatosk/Ratatosk_FindNearestPointExcept.c`
- 081F3450 `src/bosses/ratatosk/Ratatosk_FindPointNearestReferenceExcept.c`
- 081F348C `src/bosses/ratatosk/Ratatosk_GetOrbPointPosition.c`
- 081F34C8 `src/bosses/ratatosk/Ratatosk_GetPosition.c`
- 081F34D8 `src/bosses/ratatosk/Ratatosk_GetSelectedPointIndex.c`
- 081F34F0 `src/bosses/ratatosk/Ratatosk_GetSelectedTargetIndex.c`
- 081F3508 `src/bosses/ratatosk/Ratatosk_UpdateDirectionalAnimation.c`
- 081F3618 `src/bosses/ratatosk/Ratatosk_UpdateEightDirectionAnimation.c`
- 081F3720 `src/bosses/ratatosk/SceneActorAnimation_UpdateSwoopMotion.c`
- 081F3960 `src/bosses/ratatosk/SceneActorAnimation_UpdateSwoopApproach.c`
- 081F3AE4 `src/bosses/ratatosk/SceneActorAnimation_UpdateDiveApproach.c`
- 081F3C68 `src/bosses/ratatosk/Ratatosk_UpdateRadialSummonAttack.c`
- 081F4184 `src/bosses/ratatosk/Ratatosk_UpdateTimedAttack.c`
- 081F423C `src/bosses/ratatosk/ActorMotion_UpdateTimedPaletteAnimation.c`
- 081F4378 `src/bosses/ratatosk/Ratatosk_UpdateProjectileVolley.c`
- 081F467C `src/bosses/ratatosk/Ratatosk_UpdateHomingShot.c`
- 081F48AC `src/bosses/ratatosk/Ratatosk_UpdateSunOrbSummon.c`
- 081F4A6C `src/bosses/ratatosk/Ratatosk_UpdatePointEffectAnimation.c`
- 081F4B24 `src/bosses/ratatosk/Ratatosk_UpdateShrinkingAnimation.c`
- 081F4C08 `src/bosses/ratatosk/Ratatosk_UpdateFadeIn.c`
- 081F4CF8 `src/bosses/ratatosk/Ratatosk_UpdateDefeatSequence.c`
- 081F5120 `src/bosses/ratatosk/Ratatosk_BeginDirectionalReaction.c`
- 081F51D8 `src/bosses/ratatosk/Ratatosk_UpdateDirectionalRecovery.c`
- 081F5290 `src/bosses/ratatosk/Ratatosk_UpdateKnockbackRecovery.c`
- 081F55B0 `src/bosses/ratatosk/Ratatosk_UpdateOrbitingParticlePose.c`
- 081F56F0 `src/bosses/ratatosk/Ratatosk_UpdateLongTimedPose.c`
- 081F5748 `src/bosses/ratatosk/Ratatosk_UpdateTimedPose.c`
