# Where an enemy defeat is counted

Tags: #matching #game-state #monsters 0806F218 080BD1F0 080D812C 080EE1B0 08132D2C 08134398 0813E284 08159210 08185BF0 081F4CF8

## Follow one hit

A Screamer kill at poll 3188 gives three simultaneous changes. The saved total at
`GameState +0x538` goes from 793 to 794, the Screamer field at +0x56A from
28 to 29 and the first slot at +0x87C from 0 to 1. See the
[recorded run](outcome-fixes_2026-12-06.md) and `Screamer_HandleDefeat`.
The old name `lifetimeTotal` for +0x87C was misleading.

* The script VM clears 0x74A bytes starting at +0x30 on a fresh game. The
  saved total and the type counts fall inside that interval. Both link
  encoders (08044E6C and 080451BC) put the saved total shifted right three
  into eight bits. Both decoders shift the received value back left three.
* The separate group at +0x87C is outside the interval.
  `GameState_IncrementCounter87C` indexes that group. Enemy defeat handlers
  use slot zero. Four signed halfwords fit before the parallel actor counts
  at +0x884. The interpretation of the index as player number is tentative.
* `EnemyDefeats_RecordTotals` performs both writes. The room-actor dispatcher
  then selects one type. An unhandled category still earns the totals.
  Each count increments below 9999 and is set to 9999 otherwise.
* Type credit also tests the body's reaction flags in ascending bit order.
  Only the **first** match among bits 7 through 11 increments one signed
  halfword at +0x58A through +0x592. The incremented value is clamped to
  0 through 9999. `Player_GetScaledTargetFlagBonus` at 0813E284 tests the
  same bits in the same order, awarding a point per 64 counts up to 10.

## Cross-check the type slots

The five large handlers below share the switch now in
`scene_actor_defeats.h`. Its keys are `MonsterCategory` from
`link/session/room_actor.h`. Read the offsets here as hexadecimal bytes
from the start of GameState. The numbers in parentheses are actor categories.

| Offset | Class | Offset | Class |
| --- | --- | --- | --- |
| 53A | Ghoul (4) | 54E | Lun (17) |
| 53C | Mummy (1) | 550 | Bat (18) |
| 53E | Spider (2) | 552 | Crow (19) |
| 540 | Golem (3) | 554 | Dog (21) |
| 542 | Skeleton (5, 6, 7) | 556 | Slime (22) |
| 544 | Tentacle (9) | 558 | Bee (20) |
| 546 | Mimic (10) | 55A | Ghost (23) |
| 548 | Sword, separate damage handler | 55C | Ivy (24) |
| 54A | Axe (12, 13) | 55E | Shared with script command 8954 |
| 54C | Octopus (14) | 560 | Vorn (25) |

At 081F4CF8 Ratatosk unlocks entry 0x51 and writes +55E. The same writes,
including reaction bit 0x800, also occur at 0806F218 for GCL 8954. The
tutorial Pile Driver witness for this command is in `symbols/identities.csv`.
Retain the neutral field name until the connection is understood.

The special handlers pair the halfword writes directly with bestiary IDs.
**These numbers are bestiary IDs.** Dragon Puppy writes +562 (3), Wind
Cannon +564 (34), Vulcan Cannon +566 (35), Garmr Statue +568 (30),
Screamer +56A (33), Poison Hand +56C (32), Popbud +56E (2), Statue +574
(28), Plasma Cannon +576 (36), Axe Armor +578 (29) and Muspell Head
+57C (31). The intervening gaps stay unnamed. Armor at +57E shares a
count across its variants while selecting each entry through
`sArmorBestiaryEntryByVariant`. The Iron Armor and Black Knight witnesses
both use constructor key E043, distinct from D459. The resulting
`EnemyDefeatCounts` occupies exactly 0x48 bytes. Moving the unknown ten
bytes before the bonus array into that record would round up the record
size on the original compiler and move every following field.

## Which actor gets credit

The contact handlers (08132D2C and 08134398) and Mummy (080D812C) share
`SceneActor_AwardDefeat`. Link mode notifies the selected player and
returns. Locally, ownership bit zero and a clear placement bit 0x80 allow
the player rewards. Skeleton categories 5 through 7 count themselves at
final defeat, after the revival test. The local code checks placement
again after callbacks before recording the actor ID, even if the player
received no reward. It then disables the body collider.

All six callers of `Player_RefreshLifeState` pass two arguments. The first
comes from hit attributes. `SceneActorReaction_HandleColliderContact`
copies the attacker's stat reward flags there. The Sword contact callback
copies those flags into +D60. The second argument is the second X value
in the spawn script, a byte in room actors or a signed halfword for Sword.
The routine at 08159210 ignores both and refreshes slot zero if present.

## Why ordinary source works

The older [matching template](defeat-stats-template.md) describes the
initial obstacles. The controls below use the same compiler and flags as
the game. Diagnostic compiler experiments explained the differences.
Stock object checks established the final matches.

* **Armor, 08185BF0.** A normal indexed bonus store made the ARM compiler
  clear a temporary halfword by ANDing with zero before inserting the new
  value. The optimizer removed the clear but kept a copy of zero for a
  later callback, adding a move to r5. Passing the address across the clamp
  produced 384 bytes, passing the game or array base produced 392. Using
  typed pointer addition at the actual array reads and writes avoids the
  temporary, keeps the game's reloads and matches all 396 bytes.
* **Skeleton, 080BD1F0.** Removing two dead sound calls and object overlays
  initially swapped two saved addresses at stack offsets 0x94 and 0x98.
  The compiler caches repeated expressions before assigning stack space.
  The order it finds them in a hash table determines which slot is first.
  A control changing just the table size from 1701 to 1737 resolved all
  twenty differences. The real sequence has a 16-bit sample, a count of
  zero through three extra sparks and an 8-bit total. With these widths
  and the typed category reads, the stock pass used 1741 buckets. The
  category address wrapped into bucket 18 before the position in 1699.
  Result at 8b4ee6dfdf was 7,924 bytes exact. The shared burst also matches.
* **Mummy, 080D812C.** Writing a flag directly exposed the address of
  the flags at +314, while the game reuses the whole contact at +308.
  Preparing the contact and using the same body for display and awards
  lets the compiler save the address on paths that need it. Manually
  passing a saved body pointer into the display left an r6/r7 swap. With
  the display reading the actor itself, the compiler reused the body over
  six calls instead of two. It now overlaps an existing use of r6 and
  takes r7. This removes three hand-timed assignments. The number of
  active parts at +47E doubles the damage per part. The initial escalating
  hit sets a 600-frame timer and subsequent damage is due every 40 frames.
  Result at b33c7e2e6f was 6,504 bytes exact.
* **Ivy, 080EE1B0.** The first stack word at +0x2C belongs to the SDK
  zero fill. Eight script arguments follow at +0x30. Declaring the array
  in the caller pushed the fill to +0x4C. Giving the script its arguments
  in its own inline function restores the layout without a synthetic
  buffer. At 080EE416 the game ORs a register known to be zero. Two
  independent edits produce it naturally. First hide the contact, then
  clear the disabled flag with `ContactCollider_ClearFlags`. Combining
  them into one expression loses that instruction. Both Ivy and Skeleton
  now roll each angle independently from the typed random table. Ivy
  matches all 6,780 bytes.
* **Contact handlers.** Both routines use the canonical halfword flag
  component. A direct mask generated 0000B634 where the ROM loads
  FFFFB634. Only the handler releasing the previous contact needs the
  group pointer across that call. Deriving the motion target later loses
  the saved group in r8. The two units match 5,732 and 5,636 bytes.
