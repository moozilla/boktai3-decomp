# ARM sprite builder — tracing an earlier register exchange to a later argument

Tags: #compiler #matching #scope #arm #register-allocation #gcse #pre 08000430 AnimSprite_QueuePiecesArm

`AnimSprite_QueuePiecesArm` builds attributes and later queues tiles. Its
first loop was off by four bytes when the final loops used
`gObjTileCursor` directly. The final correction is the type of an inline
parameter in those later loops. Scope can now reproduce this dependency
from the failing draft alone.

## Reproduce

The source is `src/engine/iwram_code.c` at 06693401b9. Use a checkout
with its headers, the tools here and the usual prepared build. The two
drafts differ by one formal type. Both callers and the local remain
identical.

```sh
P=build/venv/bin/python
S=tools/scope/scope.py
F=AnimSprite_QueuePiecesArm
mkdir -p build/arm-pre
git show 06693401b9:src/engine/iwram_code.c > build/arm-pre/good.c
sed 's/u8 tileCount,/s32 tileCount,/' build/arm-pre/good.c > build/arm-pre/wide.c
sh tools/scope/build_agbcc_arm.sh
$P $S build/arm-pre/wide.c "$F" preorder
$P $S build/arm-pre/good.c "$F" preorder
$P $S build/arm-pre/good.c "$F" dump --diff build/arm-pre/wide.c greg
$P $S build/arm-pre/good.c "$F" why 1292
$P $S build/arm-pre/good.c "$F" why 1513
$P tools/check.py --match-only build/arm-pre/good.c
```

The first `preorder` exits 1 because the supplied draft still differs.
The command tests the suggested source in memory. It writes no C files.
`tools/check.py` independently confirms all six functions, 4,364 bytes
at 08000350. Scope's ARM report concerns only the 2,656 bytes at 08000430.

## The C decision

Both branches have a signed word local `s32 tileCount` for accumulation.
Each takes the value from `extern u8 gSpriteTileArea[]` and immediately
passes it to the helper alongside the byte width and height.

```c
tileCount = gSpriteTileArea[shape];
if (IwAllocTiles(obj, firstTile, tileCount, width, height) < 0)
    return;
```

The helper uses the argument once in
`if (gObjTileCursor + tileCount >= 0x400)`. The byte value promotes to
signed int, and both callers already supply a value in 0..255. Its
signature became

```c
static inline s32 IwAllocTiles(struct IwObj *obj, u32 tile, u8 tileCount, u8 width, u8 height)
```

| Local | Formal | Pre-GCSE instructions N | Buckets T | Differing bytes |
|---|---|---:|---:|---:|
| s32 | s32 | 639 | 319 | 4 |
| u8 | s32 | 639 | 319 | 4 |
| u8 | u8 | 639 | 319 | 4 |
| s32 | u8 | 641 | 321 | 0 |

In the last case, expansion creates a mask of the caller's word with
255 in each inline copy (UIDs 1292 and 1513). Both remain through
`addressof`, the pass before GCSE. Both disappear in `combine`. The two
word-local variants have 865 and 869 instructions at expansion, 639
and 641 before GCSE, then 542 each after combine. Counting emitted
instructions would miss the change entirely.

The older [cursor-offset explanation](arm-08000430.md) applies to the
previous formulation. On the 3b1f5b12fc unit the first branch's UID
1247 gained `REG_EQUAL` for the cursor in CSE, retained subtraction
through GCSE and became a symbol in combine. UID 1876 carried the
register copy across the guard into the first scheduler pass.
Local allocation then removed UID 1247 and gave 1876 a symbol and
`REG_EQUIV`. Even changing only the first base assignment to a direct
address produced one different RTL item and five at GCSE. That local
experiment did not settle whether both entire loops could use the
global directly. The final pair above answers this stronger question.

## How the earlier loop changed

In ARM `gcse.c`, `alloc_gcse_mem` counts actual instructions.
`alloc_expr_hash_table` takes `T = max(11, N / 2) | 1` with integer
division. `pre_delete` visits buckets in ascending order and creates the
reaching pseudo the first time a redundant expression needs one.
The index resolves ties inside a bucket. Two conflicting global values
in the earlier attribute computation have four weighted references and
live length 29 each. Their priority in `global.c` is 2758. The allocation
number breaks this tie.

| PRE index | Expression | Raw hash | Wide formal | Byte formal |
|---|---|---:|---|---|
| 184 | p251 shifted left by two, indexing `gSpriteShapeAttr` | 14037 | bucket 1, p622, r6 | bucket 234, p639, sl |
| 186 | load at p32 + 60, `obj->attr` | 13925 | bucket 208, p633, sl | bucket 122, p635, r6 |

In the wide draft, the mismatch at 08000A88 is a load into sl and the
one at 08000A8C is a shift into r6. The uses at 08000B08 and 08000B10
show the same exchange. The register pair alone explains every changed
word. The two drafts have the same canonical RTL between combine
and local allocation. Canonical comparison deliberately ignores
pseudo numbering, which breaks a real priority tie here. Comparing
just `greg` reveals the four changed register assignments directly.
The next table with reversed order has 321 buckets, corresponding
to N in 640..643.

The diagnostic ARM compiler reuses `hash_expr_1` with the expression's
actual mode and checks each remainder against the stock table. Two
independent controls hold C fixed.

* `AGBCC_ARM_PRE_SWAP=184:186:AnimSprite_QueuePiecesArm` exchanges
  visits in `pre_delete` only. The table, all other reaching pseudos,
  and the subsequent insertion traversal stay fixed. This alone
  resolves all four differences.
* `AGBCC_ARM_GCSE_T=321:AnimSprite_QueuePiecesArm` changes only the
  expression table size. Its measured buckets and order follow the
  prediction. This alone also resolves all four differences.

In reverse, applying either the pair exchange or T=319 to the final
source restores exactly the same four differing bytes, 08000A89,
08000A8D, 08000B08 and 08000B10. The unmodified diagnostic build and
forcing each draft's own T separately agree with stock across the
whole unit. These are controls on a private compiler. The normal
compiler and build rules stay unchanged.

## What the tool can infer

`preorder` maps stock ARM `-dp` UIDs to assembled addresses with
zero-size local labels and resolves PRE insertions through the real
global register dispositions. A missing UID, additional difference,
unequal priority or absent conflict prevents a pair claim. The two
replays require a private compiler and matching unmodified assembly.
A source hypothesis requires a successful table replay, an increase in
N, and exactly one suitable static inline formal. The parser checks the
preprocessed translation unit for a read-only arithmetic parameter
with every call immediately fed by the same narrower unsigned array.
It predicts one extra instruction per conversion and checks the actual
result with stock ARM GCC. It cannot prove a public API contract.

Five fresh process runs on the wide draft took 1.099–1.198 s, median
1.128 s, on the development machine with a prepared build. Each used
five compilations including stock, parity, two controls and one stock
source check. The two byte-local controls found the same pair and
passed both diagnostic replays but offered no source change. The other
five ARM functions gave their exact text without a replay. The earlier
variant with parameter `step` also recovered the correct formal, with a
different shift pseudo and hash. These are controls from one unit.
Cross-project effectiveness is unmeasured.
