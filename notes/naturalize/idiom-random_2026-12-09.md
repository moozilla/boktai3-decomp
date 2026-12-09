# Random-table unions: what the ROM requires (lane idiom-random, 2026-12-09)

## Hand-off

* Result: **no union-free form that reads like ordinary C reproduces either family.** The ROM
  proves something about the original's table variable that a pointer set once from
  `gRandomTable` cannot give, whatever its spelling. The constraints, the agbcc code behind
  them, and every form tried are below.
* The one union-free form that matches is **one generic pointer variable reused for an
  unrelated second value**. It matches SceneActorReaction_BeginDefeatBurst
  (`const void *source`, set to the table and later to `&actor->base.category`) and
  SceneActorEffects_EmitRandomOffsets (`void *p`, set to the table and later to `&offset` for
  the call). It is the same thing as the two-view union already in BeginDefeatBurst, plus
  casts. In EmitRandomOffsets the reuse is invented. I applied it nowhere, so no unit
  changed. It is **ruled out** for the no-equivalence family by the ROM itself
  (Bat_UpdateDefeat, Centipede_SpawnSparkBurst: the table's register holds nothing else).
* Branch `claude/wk-idiom-random`: this note only. Drafts are in `build/scope/drafts/{ero,bat,cent,bdb}/`
  and a matchsearch store in `build/matchsearch/Centipede_SpawnSparkBurst`. Neither is committed.
* Next step (policy, not search): treat the ~13 loop sites and the ~12 table-halves sites as
  one documented original idiom. Either (a) put one shared, plausible type in a header
  (a multi-view pointer union such as `union { const u16 *h; const u8 *b; const void *v; }`,
  which the two-view sites already are) and excuse `local-union` there with a reason about the
  original source, or (b) leave them as permanent residue. More search for plain C is not
  worth it: the constraints below are what the compiler requires, not things a better
  spelling can get around.

## The two ROM shapes

1. **Loop family** (`union RandomTableView table = {gRandomTable};` at the top of a loop body):
   SceneActorEffects_EmitRandomOffsets, SolarBomb_InitParticles, the four Hresvelgr burst
   functions, Hresvelgr_PlayDefeatSequence, SceneActors_EmitRandomBursts, the two BatFlock
   loops, SceneActorRegistry_UpdateActors, SceneActorReaction_HandleColliderContact, and
   `scene_actor_part_burst.h`'s SpawnContactParts. The ROM loads the table at the top of every
   pass (EmitRandomOffsets 0807E71E: `ldr r4, =0x203B400` is the `bne` target), while
   `&gRandomIndex` and `0x3FF` are hoisted.
2. **No-equivalence family** (the table built from halves: `union HitSparkTable`,
   `union ParticleRandomTableSource`, `halves[0]/[1]`): Bat_UpdateDefeat, Centipede_SpawnSparkBurst,
   Ivy, Vorn_UpdateDefeat, SceneActorReaction_ApplyHitResponse, HealthRestoreEffect_StartParticleBurst,
   ChargedBurst_EmitSpark, VanargandHead_UpdateShakingDeparture, QuestBarrier_EmitBreakParticles
   and others (39 files mention the halves). The ROM keeps the table in a callee-saved register
   across six calls while `0x3FF` is reloaded at each draw (Centipede 080AB2C2: `ldr r7,
   =0x203B400`, then `adds r0, r0, r7` six times). Where register pressure is high it keeps the
   table in a stack slot (`str r7, [sp]` / `ldr r7, [sp]`, HealthRestoreEffect 08234868). It
   never rematerializes the constant.

## What each shape requires (agbcc source)

### Loop family: the table's set must be `may_not_optimize`

`scope.py hoist` on a direct `gRandomTable[gRandomIndex]` draft of EmitRandomOffsets:
pass 1 moves `=gRandomTable` at `7 x 1 x 23 >= 57` (after `&gRandomIndex` at 13 and `0x3FF` at
10). Pass 2 starts again at threshold 13, so a late position in pass 1 cannot keep it in either.
Lifetime and threshold are not the lever. In loop.c `scan_loop` (line ~810) a set stays only if:

* `may_not_optimize[reg]`, which `count_one_set` sets when the register has an explicit
  `CLOBBER`, is set in two basic blocks of the loop, or is set again after a use in one block;
* or `(maybe_never || loop_reg_used_before_p) && !reg_in_basic_block_p`: the set follows a
  label or jump in the body (or the value is read before it in the loop) and its uses span
  blocks. EmitRandomOffsets' body has no branch, so this cannot apply.

cse1 runs before loop and turns a second `table = gRandomTable` in the same block into a no-op,
so only these remain:

* a **CLOBBER**: in single-word code only `store_constructor` (expr.c 3219/3249/3411) emits one,
  for a union or struct initializer of a register-resident aggregate. A struct whose
  initializer is constant (`TREE_STATIC`) is zeroed instead of clobbered, and the zero and the
  set move together. The other CLOBBER sources (expr.c 602/2038/2064, expmed.c 870,
  optabs.c, stmt.c 2605) are multiword or BLKmode-return paths that would need the table in a
  DImode pair, and the ROM has it alone in r4;
* or a **second set with a different value** in the same pass, which a generic pointer reused
  for something else gives (below).

### No-equivalence family: the table's pseudo must have no REG_EQUIV

local-alloc.c `update_equiv_regs`: a single-set pseudo whose set carries a constant `REG_EQUAL`
becomes `REG_EQUIV`. That doubles REG_LIVE_LENGTH (halves global-alloc priority), and reload
rematerializes it instead of giving it a stack slot. cse.c 6958 adds the note to every
`(set (reg) ...)` whose value cse knows is constant. Two sets with the same noted constant
still get the equivalence (lines 142-147). So the ROM's table register requires one of:

* a set whose destination is not a plain REG (a SUBREG / bit-field insertion: the halves);
* a second live set with a different value (`no_equiv`);
* a CLOBBER that flow keeps. Flow deletes the CLOBBER of `union RandomTableView t = {...}`
  because the full set follows it, which is why the loop family's union does nothing here
  (EmitBurst's earlier note: 59 insns).

The second option leaves a trace: the other value is read from the same register. In
Bat_UpdateDefeat `sl` is read only as the table (0x1CE to 0x2D6), and in
Centipede_SpawnSparkBurst `r7` likewise (0x2E to 0x128). So reuse is impossible there, and the
original must have stored the address in parts (or by some construct that leaves no constant
note), not with a pointer assignment.

## Forms tried

EmitRandomOffsets (loop; differing insns, ROM / draft):

| form | result | why |
|---|---|---|
| `gRandomTable[gRandomIndex]` direct | 14/14 | table moved at pass 1 |
| `*(gRandomTable + gRandomIndex)` | 14/14 | same RTL |
| `((u16 *)RANDOM_TABLE_ADDR)[...]` (const_int) | 14/14 | const_int is just as invariant |
| `const u16 *const table = gRandomTable;` in the body | 14/14 | `decl_constant_value` folds it back to the address |
| `static inline u16 NextRandom(void)` | 14/14 | inlined to the same RTL |
| `gRandomTable[gRandomIndex = (gRandomIndex + 1) & 0x3FF]` | 21/19 | moved |
| `const u16 *table;` at function scope, `table = gRandomTable;` at the top of the body | 21/19 | one set, moved |
| the same plus `table = gRandomTable;` again before the second draw | 14/14 | cse1 deletes the repeat |
| `u32 base = RANDOM_TABLE_ADDR; *(u16 *)(base + i * 2)` | 21/19 | moved |
| `union RandomTableView t; t.samples = gRandomTable;` (assigned, not initialized) | 21/19 | no CLOBBER; the initializer is what keeps it |
| `struct { const u16 *samples; } t = {gRandomTable};` | 21/19 | constant initializer: zeroed, not clobbered |
| `const u16 *t[1] = {gRandomTable};` | 21/19 | moved |
| `while (count-- > 0)` loop | 17/19 | loop shape changes, table still moved |
| `void *p`: `p = gRandomTable;` ... `p = actor->group.effectConfig;` call with `p` | 3/3 | may_not_optimize; the 0x47C sum goes to r4 and is copied |
| `void *p`: `p = gRandomTable;` ... `p = &offset;` call with `p` | **MATCH** | may_not_optimize, combine folds the second set into `mov r3, sp` |

Earlier lanes (nat2-scene, nat2-effects and the others) also tried ParticleRandom_ReadSample /
ReadDirectSample(gRandomTable), SceneActorEffects_NextSample(table), RANDOM_NEXT() and a
block-local table with an index temporary (10 to 21). The store
`build/matchsearch/SceneActorEffects_EmitRandomOffsets` holds those.

Bat_UpdateDefeat (no-equivalence):

| form | result |
|---|---|
| `gRandomTable` passed directly to SpawnDefeatSparks / NextSparkCount | 96/100: the table is rematerialized |
| block `const u16 *table = gRandomTable;` | 96/100 |
| `const u16 *table = gRandomTable;` as a declaration at function entry (several joins before the use) | 96/100: gcse/cse still give the use a constant source |

Centipede_SpawnSparkBurst (no-equivalence, smallest site; store
`build/matchsearch/Centipede_SpawnSparkBurst`, root = the RANDOM_NEXT() draft):

| form | result |
|---|---|
| `RANDOM_NEXT()` six times, no table local | 55/63 |
| `const u16 *table = gRandomTable;` + `table[gRandomIndex = ...]` | 55/63: `vs` gives table priority 542 (7 refs / 258, live length doubled by REG_EQUIV) against the union's 1308 (7 / 107) |

SceneActorReaction_BeginDefeatBurst: `const void *source` set to the table and then to
`&actor->base.category` (casts at both reads) gives **MATCH**. This is what the existing two-view
union does.

## Why the reuse form was not applied

It is exact, but it is not more natural than what is landed. In BeginDefeatBurst it is the
same two-value variable as the union, spelled with a `void *` and two casts. In
EmitRandomOffsets nobody would pass `&offset` through the variable that held the random
table. In the no-equivalence family the ROM rules it out. The brief rules out swapping one
steering device for another, so nothing landed. Group B unchanged (no file edited).
