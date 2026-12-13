# How a discarded address affects two wireless draws

Tags: #matching #phase3 #compiler #scope #link #wireless #rng #08038170 #08038448 #0822E618

Both initializers now use `WirelessGameExchange`, `GameState` and
`Random_NextSample`. The equipment initializer used to contain an
unreachable call to `Mod`, arithmetic and two stores. A genuine address
calculation explains both the unused saved register and the scratch
register that the unreachable arm used to reproduce. In the adjacent
item initializer, a similar discarded calculation would spoil the match.

## Reproduce the diagnosis

With Scope's instrumented compiler built, start at the matching source.
The commands make an isolated losing draft by adding each masked random
draw to the start directly. The observed UIDs below come from 293fdb521d.
Use the UIDs printed by your checkout if an inline or line number changes.

```sh
P=build/venv/bin/python
S=tools/scope/scope.py
D=src/link/wireless/trade_menu
I=WirelessGameMenu_InitItemChoices
E=WirelessGameMenu_InitEquipmentChoices
mkdir -p build/scope/wireless
B=build/scope/wireless/direct.c
sed -e '/^    u16 step;$/d' \
    -e 's/step = Random_NextSample()/start += Random_NextSample()/' \
    -e '/^        start += step;$/d' "$D/$I.c" > "$B"
$P "$S" "$B" "$I" spill
$P "$S" "$B" "$I" hoist
$P "$S" "$D/$I.c" "$I" hoist
$P "$S" "$D/$E.c" "$E" spill
$P tools/check.py --match-only "$D/$I.c"
$P tools/check.py --match-only "$D/$E.c"
```

### The frame draw at 08038170

In the draft, the two instruction differences at 0803830A load
`gGameState` into r1 instead of r0 and copy that register into ip.
`spill` finds that rotating choice 32 once fixes both. The previous
choice is more useful. Choice 31 consumed r0 for insn 914, a SET of p151
in r10. Global allocation and reload (`greg`) delete the SET. No instruction
in the final body shows that r0 was taken.

`spill` now traces that SET to the exact hoist of insn 521 and tests
`AGBCC_NOMOVE=521` independently. That control alone matches. It also
bounds the source span to lines 73–74. Losing the previous UID had made
the old diagnostic start at the beginning of the function. `why 864`
shows the same discarded choice beside the conflicting registers.

With one direct addition, both loop passes see the following frame draw.

```c
start += Random_NextSample() & (FRAME_CHOICES - 1);
```

The first pass counts 84 real instructions, the second 78. The layout
intermediate has savings 2 and lifetime 3 in a loop with a call. The
motion threshold is 13 × 2 × 3 = 78, so the second pass hoists it on
equality. Both draws have such a hoist. The earlier p73 competes with
the live menu pointer and spills. The later p151 gets r10 after the
menu's last read. Suppressing the earlier insn 218 alone still gives 2/2.

The game uses halfword samples. Keep the masked distance in a halfword
before advancing the wider search position.

```c
u16 step;
/* ... */
step = Random_NextSample() & (FRAME_CHOICES - 1);
start += step;
```

Now the frame loop counts 86 and 80. There is no profitable movement on
either pass. The next r0 scratch goes to the game-state address. Both
draws use this spelling for consistency. Keeping only the first draw
direct still matches. Keeping only the second direct or widening
`step` to u32 each loses 2/2. Forcing movement of insn 531 on the final
source gives 4/4. The forced motion can happen earlier than the original
second-pass decision.

Two further distinctions matter here.

* The slot reset writes a literal halfword through the same
  `SelectFirstSlot` operation for item and lens selection. A direct
  `itemSlot = 0` component store expands through a word-sized zero and
  CSE keeps the word available in r1. The second zero argument to
  `Lens_Equip` then loses its explicit load. Passing the value through a
  two-argument setter has the same 2/0 failure, even with a halfword formal.
* `Inventory_GetEquippedDescriptor` writes the 32-byte record used by
  `ActionRecord_CopyFromEntry`. `PlayerActionDescriptor.kind` reads the
  relevant first byte. `Frame_GetAction` loads a byte already extended to
  a word. The word return agrees with all 15 callers and matches its own
  56 bytes. A byte prototype adds two shifts to the wireless caller.

### The unused saved sl at 08038448

In a scratch copy of the equipment source, replace the random header
include with the contents of that header and change only the initializer
`EWRAM_TABLES->randomTable` to `(const u16 *)RANDOM_TABLE_ADDR`.
This fixed-address control loses 8/8 at the same 408-byte size. It omits
the sl save and restore, rearranges the other saves and uses r3 to load
the random-index address. The historical control used an impossible
signed test on an unsigned halfword to create this register pressure.

The layout expression yields an intermediate `&gHeapHead + 0x0203B000`
and a subtraction. The loop moves the intermediate from 399 to 491.
Before combine, the address calculation uses p121 across a call.
Combine collapses the table address to 0x0203B400. Allocation still
sees p121 with one reference, one crossed call, live length 112 and
priority zero. It receives r10 (sl). The crucial choices are visible
in the allocator trace.

| Choice | Insn | Scratch | Use |
| --- | --- | --- | --- |
| 10 | 281 | r1 | Available equipment mask |
| 11 | 491 | r3 | Layout intermediate in sl, deleted during reload |
| 12 | 493 | r0 | Address of the random index in r9 |

The rotation is r0, r1, r3. Removing choice 11 lets the index address
take r3. On the exact draft `AGBCC_SPILL=12:-1` independently recreates
only the two register differences. Disabling hoist 399 alone still
matches because PRE's p149 then supplies the same sl allocation and
choice. Disabling its reaching insn 485 instead costs 11/14. Different
UIDs can provide the same register pressure. Test each candidate before
drawing a conclusion about the source.

### Costs and limits

Five warm command-line runs of the direct item draft through `spill`
took 0.273, 0.268, 0.271, 0.282 and 0.266 seconds, median 0.271.
Each requested one full baseline and two diagnostic scores, one for
rotation and one for motion. These are elapsed times with caches
available. They exclude source editing, `hoist` and stock checks.

The diagnostic requires an actual scratch choice, a matching global
allocation to r8–r12, a SET in `lreg` and an explicit deletion note in
`greg`. A hoist attribution also requires the moved UID and pseudo to
agree within the same function. The independent motion control runs
only for one successful rotation shift when the budget allows and no
motion or rotation override was requested. A separate check of all
12 other single-function, capitalized RNG source files at 293fdb521d
found no such deleted high-register SET among 452 choices. This is a
narrow diagnostic. The RNG alone does not predict this effect.

Independent stock checks matched both landed functions (728 and 408
bytes) and rejected both primary losing drafts. Source lint reports
zero warnings across these functions and the return type fix, down
three dead-code warnings. Compiler controls remain diagnostic only.
