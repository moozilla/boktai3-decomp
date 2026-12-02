# Codex minor-review pass, 2026-12-02

Tags: #phase3 #naturalize #matching

The review queue is the 785 blind-minor rows under npc, objects, player, link,
system, script, and minigames, in ROM order. The [row log](naturalize/codex-minor.tsv)
records the outcome and the source or compiler reason for each attempt. Its
changed rows await a blind re-judge.

## First checkpoint

The pass reached 08036C0C after attempting 106 rows (13.5% of the queue).
It landed 35 per-function commits and left 71 source bodies in place. All
changed units passed the stock per-unit ROM check and a before/after
concessions check. The affected headers passed their dependent checks,
including 174 units for the dispatch layout and 43 for the signed lift timer.

Several of the changes recovered types that explain the original code.

- 080042AC and 08004380 address the current terrain cell once before looking
  up the neighbor. A typed cell pointer preserves that address calculation.
- 08008F00 keeps a facing byte and a position step as separate route outputs.
  The route routine returns an arrival status and writes the facing to its
  fourth argument.
- 0800CC98 shares the contact-position type between the falling object,
  its script caller and the terrain query.
- 0801C874 reads paired tracking bounds as two columns in a difficulty
  table. Folding the second-column step into the linear index changes
  address formation in agbcc.
- 08020C40 recovers the complete scene dispatch task at 0200047C. The
  buffer index remains at offset 0x24, so the other dispatch consumers
  keep the same field access and code.
- 080341E0 receives the exchange key and five inputs together as one
  queue packet. 080359E4 and 08035B98 use the shared controller and its
  parent and child input packet types.

Several apparently redundant branches still have separate writes or calls
in the ROM. At 080045B0 the default and known-type cases each call the push
sound even though the sound IDs coincide. At 0801F3CC both terrain flag
writes survive. A direct callback field store at 080050AC forms its address
before loading the handler, while the ROM loads the handler first.

## Second checkpoint

The pass reached 081000C0 with 225 rows attempted (28.7% of the queue),
64 changed and 161 left. All source changes passed their unit ROM and
concessions checks.

- The tether actor now uses the shared display-position field. All 2,259
  header dependents matched after correcting a stale ELF symbol lookup.
  The checker uses the current function address from the symbol table
  when a renamed symbol also occurs at an earlier address in the ELF.
- The pile-driver state machines share the parent layout for screen
  presentation, particle pools, palette state and scheduled callbacks.
  All 125 dependents of the two pile-driver headers matched. The legacy
  time-palette API still takes its own pointer type at the API boundary.
- Both roaming-object initializers now use the terrain position type
  throughout. Keeping a typed local address for the terrain queries
  preserves the ROM's address calculation.
- The wooden-crate shake reads the random table through one pointer and
  advances the cursor before each lookup. A direct global table lookup
  changed when the compiler loaded the table address.

## Third checkpoint

The pass reached 0811D334 with 334 rows attempted (42.5% of the queue),
83 changed and 251 left. The stock ROM and concessions checks passed for
every landed function.

- The floor-trap hold, activation and release handlers address their
  embedded sprites directly. Replacing the whole-object alias preserves
  the ROM when the sprite address is formed at the same point.
- The link session settings write the sun phase at the named byte of the
  exchanged record. The selection state machine names the peer-wait and
  acknowledgement values. The session layout header checks covered 208
  source units each time it changed.
- The coffin-bike collision setup uses typed contact positions. The callback
  cast remains because the matching body changes parameter-copy order
  when given the spatial index signature directly.
- The participant layout recovers the signed motion height at offset 0x8E8.
  This value is also used as drift by scrolling scene actors, so the
  existing horizontal-velocity getter name remains. All 209 source
  dependents of the participant header matched.
- The terrain lookups share the playfield offset and row width, and use
  contact positions for truncated fixed-point coordinates. The clearance
  lookup also names its vertical origin. Both terrain-header changes passed
  their dependent checks.

## Fourth checkpoint

The pass reached 0815BF18 with 498 rows attempted (63.4% of the queue),
127 changed and 371 left. Each changed unit passed the ROM and
concessions checks.

- The script table and link display singletons now use their actual pointer
  types. Each change passed all 3,784 source checks for the RAM header.
- The visual palette is a pointer field. All 1,266 player header dependents
  matched. The equipment evaluator and palette setter accept pointer
  arguments for their existing descriptor and draw calls.
- Terrain queries use the existing width query and override cell layout.
  The tether target retains two terrain reads because both survive in the
  ROM. The player now searches stored directions directly in a bounded loop.
- The weapon cue selector reads a typed phase shared with the combo update.
  Animation commands use the existing cue sprite and aligned coordinate
  views, including the typed destination field.
- The fallback capture palette is named by its bank and returned as a
  pointer. The boss callers remain exact and use the pointer directly.

## Fifth checkpoint

The pass reached 0823A550 with 759 rows attempted (96.7% of the queue),
188 changed and 571 left. Each changed unit passed the stock ROM and
concessions checks.

- The script VM uses typed argument frames and named variable descriptors.
  Byte and word assembly order still matters for packed operands. The
  script actor registry now declares and inventories its IWRAM count at
  030025F4.
- The RFU loop uses the manager's request states and SDK notification codes.
  All 35 dependents of the wireless manager header matched. All 334
  dependents of the runtime transition header matched.
- Solar time calculation uses named sunrise, transit, sunset, and day
  boundary fields. The core calculation and its caller both matched.
- The game-state layout names the continuation range start and main save
  signature. Using the typed signature field in the save writer changes
  its load and store order, so its source remains unchanged.
- The equipment records use the existing 16-byte equipment type. The
  pause display shares part of the same region through its halfword view.
  The mechanical source updates and all 3,577 game-state header
  dependents matched. Direct array indexing in the inventory routines
  almost always changes agbcc's selection or order of address operands.
- Action flash update and destruction share the orbit, fade, and emitter
  fields. Their registration ignores return values, but void signatures
  change the callback instructions. The layout keeps the existing return
  types and the destructor's combined halfword read.

## Completed queue

The pass reached 08243CDC with 785 of 785 rows attempted
(100.0% of the queue), 210 changed, and 575 left.
The stock ROM checks passed for each changed unit. Before and after
concessions checks found no new sites.

- Linked player setup uses configuration records over the existing menu
  data region. The support edits and all 1,268 header dependents matched.
  The menu and player views describe the different uses of the same bytes.
- The actor registry count uses an ordinary IWRAM halfword. Both access
  functions and the two registry header dependents matched after removing
  the inherited volatile qualifier.
- The shared cue view exposes the secondary drawable and aligned movement
  velocity. The affected cue playback functions retain their original
  sequence timing. The existing terrain marker type supplied the grid
  index query without introducing a function-local union.
- The later cue layouts made four previously held rows match on retry.
  The two spiral effects use the aligned position and the two interaction
  callbacks restore the typed movement vector.
- The final solar timer function uses the Game Pak GPIO read-enable
  register name at the same hardware address.

The checker regression for current function names and stale ELF symbols
also passed. This worker verification used unit and header-dependent
ROM checks.

## Additional typed terrain and probe rewrites

The resumed pass checked the completed queue and revisited several
matching holdouts. All 785 rows have an outcome, with 214 changed and
571 left. The changed units passed their full ROM and concessions checks.

- The locked turn probe copies the existing aligned contact position for
  all four headings. The movement test reads the typed cell flags through
  the existing grid and override query.
- Floor trap creation copies its native contact position and uses one
  sprite address throughout display setup. Its header dependent matched
  with the supporting position type updates.
- Link-player setup reads the body ID as a word and writes the terrain
  probe kind as a halfword. The three supporting units matched, and the
  player header check reported 1266 of 1266 dependents match.
  Declaring the initialization callback void changed the tail registers.
  Returning the canonical byte-sized registration result added two shifts.

## Packet, display, and weapon cue follow-up

The next pass raised the count from 214 to 218 rewrites. All 785 queue
rows have outcomes, with 567 left after the matching attempts.

- Wireless exchange uses the 12-byte NI packet in its owning trade menu
  structure. The payload copy and the send retry path match, including the
  supporting update and all 29 header dependents.
- The tether and story actor write through the existing display world
  position. Removing the tether's height-query pointer changed address
  generation. Combining the story actor's two height calculations changed
  the sine and store sequence.
- The weapon combo test derives the next phase byte offset from the
  common record prefix and phase sizes. Direct phase indexing moved the
  table base and the phase offset into different Thumb instructions.

All four translation units passed the stock ROM and concessions checks.

## Typed terrain query follow-up

The pass raised the rewrite count from 218 to 223. All 785 queue rows
have an outcome, with 562 left after the matching attempts.

- Neighbor pushes receive a read-only contact position from the two
  player push actions. The neighbor height comes from the typed cell.
  Both player units and all 225 scene-object header dependents matched.
- Tether collision, passage barriers, and eligible-player targeting
  use the existing aligned player position. The tether and targeting
  queries also access the typed terrain flags.
- Turning reads typed occupancy flags. The puzzle and turn queries
  still perform the two index lookups found in the ROM. The targeting
  function reloads the player pointer before measuring distance.

The stock unit and concessions checks passed for all five rewrites.

## Scene body, station, and playback follow-up

This pass raised the rewrite count from 223 to 229. All 785 queue
rows have an outcome, with 556 left after matching attempts.

- Scene management and participant targeting share the player scene-body
  view. The body at 0x24 supplies its contact position and the chase
  record used by targeting.
- The resource station uses the common player type for interaction,
  resource transfer, and display. Its three supporting units and all 13
  station header dependents matched.
- Display slots expose both the renderer sprite and the sequence playback
  sprite at the same offset. All four dependent units matched.
- The target registry exposes the actor contact position at its existing
  body offset. All 143 registry header dependents matched. Directly
  merging the two target-kind branches changes the distance instructions.

All 6 changed functions passed the stock unit and concessions checks.

## Rig playback and script context follow-up

This pass raised the rewrite count from 229 to 232. All 785 queue
rows have an outcome, with 553 left after matching attempts.

- The main pile-driver sprite exposes its renderer and sequence playback
  layouts at the same address. The four supporting units and all 125
  rig header dependents matched.
- The saved script context contains the procedure table and the resolved
  section pointers. Struct copies preserve both bulk transfers on save
  and restore. The dependent check reported 3788 of 3788 dependents match.
- Kuro uses the frame callback type from the shared state actor storage
  and clears the display and completion flags in separate statements.
  The supporting units matched, and the header check reported
  216 of 216 dependents match.

All 3 rewrites passed the stock unit and concessions checks.

## Strike trap and script stack follow-up

This pass raised the rewrite count from 232 to 238. All 785 queue rows
have outcomes, with 547 left after matching attempts.

- Strike traps use typed renderer and playback views for the sprite and
  its graphics. The idle and hit sequences retain their original timing
  and the collision-controller header dependent matched.
- The loot effect passes position, velocity, and spread using the shared
  particle API. The original vector fill matches with its existing
  helper. Expanding the fill changes instruction scheduling.
- Script procedure lookup reads the metadata byte and packed offset
  through the same declared entry. All four VM header dependents matched.
- Both stack accesses use word-pointer subtraction from the top of the
  stack. Using a negative subscript changes agbcc's address formation.

All six rewrites passed the stock unit and concessions checks.

## Scheduled effects and acquisition follow-up

This pass raised the rewrite count from 238 to 242. All 785 queue rows
have outcomes, with 543 left after matching attempts.

- The angle-burst and seeking-effect handlers use the shared pile-driver
  schedule fields. Replacing the angle destination pointer changed the
  address and mask instructions. Removing the seeking effect's angle
  calculation removed a call present in the ROM.
- Tether acquisition names its placement, cue, and ending frames.
  The effect-state names follow the dispatch table at 08605ABC, and
  the tether-state names follow the passive and special entry handlers.
  All 25 dependents of the two updated headers matched.
- The timed sprite uses one embedded sprite pointer for the frame and
  completion flag updates.

All four rewrites passed the stock unit and concessions checks.
