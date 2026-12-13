# Following a button from the controller to the save

Tags: #input #game-state #player #coffin-bike #inventory #actors #matching #compiler #port 08219B24 0811C484 081401A0 081669E8 0815EC14 0806F2CC

For a concrete route through the C, follow one press. Input records what
changed since the previous sample. A player or bike uses that sample to
start, continue or release an action. The selected slot determines which
equipment it uses. A scene transition saves the result. Each boundary
used to describe the same memory in different ways.

## A button held over two samples

`Input_UpdatePadStates` at 08219B24 publishes two eight-byte slots.
Each slot has four halfwords. The last one remains reserved. The first
three describe separate facts. Starting with neither button down,
pressing B and keeping it down for a second sample produces this trace.

| Input | Held | Pressed | Released |
| --- | ---: | ---: | ---: |
| Empty | 0 | 0 | 0 |
| Press B | 2 | 2 | 0 |
| Keep holding | 2 | 0 | 0 |
| Let go | 0 | 0 | 2 |

A press is `keys & ~previous`. A release is `previous & ~keys`.
`ChargeMarker_TickHold` at 0811C484 consumes offset four after the
hold. Its former local structure called that bit `pressed`. Looking only
at the consumer would have left the name backwards.

The caller reads the previous buttons before passing them to
`Input_SetPad`. A draft doing the read inside the helper made the
previous sample and pad base compete for the same registers. The
first local had 5 references across 12 allocation slots, priority
8,333. The base had 6 across 18, priority 6,666. Preserving the sample
in the caller recovered the original register order.

The first integration still gave the player a pointer to the `held`
member and read `inputKeys[1]`. That takes a one-past pointer to a
scalar and dereferences it. Target equality would never have caught
this. `Player_InitActionMode` at 0813FC38, link input at 0823AD64 and
the bike now retain the whole `RuntimePadState`. The 47 changed units
all matched independently. Read `held` for movement, `pressed` for
the edge of a new action and `released` for the end of a charge.

## Where the frame slots start

The grid at 081669E8 numbers eight lenses first and twelve frames next.
Entry 8 is frame slot zero. An empty lens has ID -1, an empty frame
has ID 0 and an empty equipment slot returns 0xff. A single synthetic
halfword array through unrelated parts of the save hid those rules.
The menu now reads `lensIds[entry]` or the equivalent of
`frameIds[entry - 8]`.

`Player_RefreshActionEquipment` at 081401A0 followed the right bytes
by offsetting a pointer to the *entire* save and reading the first
element of a field. It now indexes the field itself. There is a cost
to making this look even simpler. Caching the item ID in a local
produced 160 bytes in place of 164. In that draft the address had
two references across two instructions and stayed local in r0. The
repeated reads in the checked-in version leave the address live across
blocks. Its three references span seven instructions, and it gets r1.
This preserves the extra copy. The repeated expression is still a
readability cost and belongs in a future cleanup review.

The [wireless choices](wireless-reloads_2026-12-12.md) use these same
inventory, frame and lens fields. The exchange and the in-game menus
must interpret the saved order the same way.

## Saving the right width

The scripted refill at 0815A578 copies life, energy and their maxima.
The transition snapshot at 0815EC14 also has to choose the normal or
alternate pool. The bike reset at 0806F2CC initializes signed part IDs,
unlocks and record counters. All use `GameState_Store`. It takes a
pointer to the named field before reading its value, infers the
destination width and writes through that scalar pointer. This removes
private helpers that only cleared one setting or filled one gauge.

This is a GNU C macro. A direct sequence of structure writes allowed
agbcc to reuse the saved base across writes where the cartridge reloads
it. The scalar pointer changes what it can assume about aliasing.
Using the same signed halfword inline for everything kept zero across
the calls in the bike reset and reduced the 220-byte routine to 212.
The shared store matched the 220-byte reset and the 356-byte snapshot.

A distinct case remains in `Solar_UpdateMeasurement` at 0822C824. Its
new reading is computed by a call. Capturing the destination early
keeps it across the call, and the function starts saving r8. The
halfword inline leaves argument evaluation order to the compiler.
agbcc computes the value first here. Do not rely on that order to
decide behavior if the called code can change the destination.

The daily reset at 0822CB08 writes a halfword at save offset 0x500.
Its purpose is still unknown. That makes it possible to remove a cast
on a byte array without claiming a new name.

## Checks on actor data

* The event callbacks at 08021AE8 and 08021B54 read x, y and z, then
  four actor arguments. Hresvelgr at 081A14FC passes a position instead
  of asking the consumer to index past the x coordinate. See the
  [motion and random draw analysis](hresvelgr-motion_2026-12-12.md).
* The floor trap at 08106E98 and the [actor registry](registry-actor-loop_2026-12-12.md)
  use the same debris bounds, lifetime and origin. The trap names the
  first random sample. The three actor callers draw into the first
  vector component directly. Forcing either version on all four loses
  at least one match. They share the emission code and take the same
  three draws per part.
* For an example where reversing the write matters to a player, follow
  [life and contact damage](player-vitals_2026-12-12.md) through
  `PlayerContact_ApplyTerrainDamage` at 0815E8A4 and compare the last
  two samples before the life meter changes in Studio.
