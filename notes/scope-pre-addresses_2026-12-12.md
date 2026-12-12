# A missing shared field address at a branch join

Tags: #compiler #scope #matching #phase3 080718D8 08105848 080938B2 080C70E6 0809BA66 0807DA26 08075D00

## Start with the missing move

In `SceneActorRegistry_RestoreActorDefaults` the ROM saves r2 into r8 just
after a signed health load, once in each arm. Both branches eventually
use r8 as the address of the behavior flags. An earlier version of the C
assigned the address to a local at those exact points. Deleting the local
and using the actor at the end produces a 996-byte function with 146/150
differing instructions and no r8 saves. Even the immediate values in the
pool move. Changing how long the actor lives misses the first difference.

Compare these initial RTL pairs for the same field at actor + 716.

| Operation | Ordinary store in caller | Store in an inlined actor operation |
|---|---|---|
| Materialize offset | p128 = 716 | p127 = 716 |
| Address | p129 = p22 + p128 | p128 = p22 + 716 |
| Next arm | p368 = p22 + p367 | same expression p22 + 716 |
| Tail through SceneActorChase_SetBehaviorFlags | p22 + 716 | p22 + 716 |

The constant is already inside the add **before jump1**. See
`integrate.c` at `try_constants` and `subst_constants`. The early pass
drops the dead constant, then partial redundancy elimination (PRE) can
see one expression across the branches. Two temporary pseudos that both
hold 716 give it two different expressions. The placement after the
health load follows from the end of each basic block. The source
requires no connection between the flags address and health.

## Reproduce a failing draft

Use a prepared checkout containing the shared response record and the
Registry change. Rebuild Scope's diagnostic compiler after updating the
patch. The ordinary build uses its own unchanged agbcc. This experiment
pastes the body of the shared restore into both callers.

```sh
P=build/venv/bin/python
F=SceneActorRegistry_RestoreActorDefaults
export F
"$P" - <<'PY'
from pathlib import Path
import os, re
name = os.environ["F"] + ".c"
s = (Path("src/scene/actor/registry") / name).read_text()
a = s.index("static inline void SceneActorRegistry_RestoreBase")
b = s.index("static inline void SceneActorRegistry_ResetResponse")
block = s[s.index("{",a)+2:s.index("}",a)].replace("actor->","actor->base.")
block = "\n".join("    " + line if line else "" for line in block.splitlines())
call = "        SceneActorRegistry_RestoreBase(&actor->base);"
assert s.count(call) == 2
Path("build/before.c").write_text((s[:a]+s[b:]).replace(call, block))
PY
SCOPE_REUSE=0 SCOPE_STATS=1 "$P" tools/scope/scope.py build/before.c "$F" inverse
```

`inverse` gets no reference or helper name. It sees missing high-register
transfers at 080719FC, 08071B16 and 08071C32. The final extra add in the
draft is one occurrence of a repeated p22 + 716. The diagnostic compiler
tests `AGBCC_FOLD_ADD=22:716:SceneActorRegistry_RestoreActorDefaults`.
Only adjacent definitions and adds, in this function, with the exact
base and offset and an accepted `validate_change` can change. Both
initial addresses now have the inliner's spelling. PRE expression 18
reaches p791 in r8. All 984 bytes match in both compile modes.

The second test extracts just the two identical runs of simple stores
through a single struct parameter. In this draft lines 61–66 and 88–93
become one inline operation on `struct ChaseActor *actor`. The tool
tests the private C change with the diagnostic override removed. Both
compiles match. The whole CLI took 0.65 s with product reuse disabled,
two full diagnostic compiles, five byte-only compiles and two prefix
setups. Extracting only the first arm left 83/92 differences. This
partial case also produced an exact diagnostic replay in 0.54 s.

The reviewed C uses the larger shared operation
`SceneActorRegistry_RestoreBase(&actor->base)` on a RoomActor, including
the health clamp and reaction reset. Its PRE removes UID 1107 in block 10
and inserts UIDs 1181 and 1182, the two r8 saves. The hit-state reset is
shared separately because the branches do different work in between.
`SceneActorRegistry_ResetResponse` now passes the diagnostic line 987
directly with the observed string. Passing it directly in the outer
function interchanges one argument setup with an address copy.
`SceneActorChase_SetBehaviorFlags(actor, 2)` retains one charged mask.
Direct OR, reversed OR and both pointer variants load the field before
the mask. Collapsing the collider subobject to a direct flags access
produces +314 instead of +308 with a halfword displacement of 6.
Stock check matched 984 bytes and 10 bytes of owned string data. The
file went from two warnings to one.

## A different project or struct

1. Look for an address rebuilt on one side of the diff and a transfer
   from a saved register on the other. A missing flag mask alone is a
   separate operand-order problem.
2. In `u.i.rtl`, group adds by base pseudo and integer offset. Count a
   register offset only when its immediate definition is right before
   the add. In `u.i.gcse`, see whether the join already has a reaching
   register. A partial match can require just one more edge.
3. Try one prediction. Scope chooses the unique address accounting for
   the most extra adds. Without extra adds, it requires a unique existing
   PRE owner in an affected register. No tie search. It checks every
   changed destination, PRE's expression and allocated register, and both
   byte streams. A miss leaves other diagnoses available.
4. Look for an existing operation on the owner object. Passing a pointer
   to a field makes the caller compute its address. Passing the object
   moves that work inside the inliner. For a repeated group of ordinary
   stores, extract their common operation. Check all other fields, calls
   and aliases, then run the independent stock whole-unit check.

A reproducible second example uses the Ice Boulder code at `3b1f5b12fc`.
This swaps one existing typed operation for a generic field-pointer API.
The test uses the original headers.

```sh
git show 3b1f5b12fc:src/objects/ice_boulders.c > build/ice.c
build/venv/bin/python - <<'PY'
from pathlib import Path
import re
p = Path("build/ice.c")
p.write_text('#include "engine/word_flags.h"\n' +
    re.sub(r'RegionActor_HasBehavior\(p, (\w+)\)',
           r'WordFlags_Has(\1, &p->behaviorFlags)', p.read_text()))
PY
SCOPE_REUSE=0 SCOPE_STATS=1 build/venv/bin/python tools/scope/scope.py \
    build/ice.c IceBoulder_ApplyContactDamage inverse
```

The four mask calls account for 20/18 differences. Scope follows a
non-inlined actual parameter past the callee's opening brace to its
caller. It compares simple operation bodies, formal types, field width
and receiver type in the preprocessed input, declines ambiguous APIs and
tests the one candidate in scratch C. All four calls to
`RegionActor_HasBehavior(p, mask)` together match 400 bytes. Wrong base
23, wrong offset 263 and wrong function in the manual replay each leave
20/18. This checks instruction selection only. A mask-parameter warning
still counts after switching to an actor operation.

## Transfer test and limits

A ROM screen for high-register saves and a read for memory returned 274
functions with a non-player C definition. With the six integrated
Registry headers temporarily present, 219 diagnostic inputs compiled,
55 did not, and 18 PRE owners in the candidate registers used offsets
above 255. This was a source of test cases, not an estimate of coverage.
I made 14 C controls outside Registry, reran them with the original
headers, and checked the unmodified functions against the ROM. These
were targeted edits, not a random sample.

The first detector found one of the three recoverable controls in the
first nine. Allowing a missing high-register **read** after a single
save recovered the other two. The next five controls were held out of
that change. One was excluded at first because of mismatched headers.
Of the other four, the detector found Bee and missed Lun and the status
change in HitResponse. Allowing two uses and ranking extra adds fixed
both. Golem with its original headers then passed as well. The final
results below include development cases. A successful replay tests a
compiler mechanism. Only Registry and Ice also produced a checked C
suggestion automatically.

| Control | ROM/draft differences | Replayed offset | Full CLI seconds |
|---|---:|---:|---:|
| IceBoulder_ApplyContactDamage, generic mask query | 20/18 | 264 | 0.56 |
| SceneActorReaction_ApplyHitResponse, local primary collider | 16/16 | 308 | 0.91 |
| SceneActorMovement_UpdateStatus, pasted reaction flags | 15/21 | 724 | 1.20 |
| Bee_FollowWanderRoute, generic mask query | 15/17 | 980 | 1.06 |
| Golem_UpdateChargeWindup, generic halfword setter | 9/7 | 724 | 0.91 |
| Lun_ApproachMovementTarget, generic word setter | 59/59 | 720 | 0.85 |
| SceneActorReaction_ApplyHitResponse, generic status setters | 80/86 | 720 | 0.95 |

These are fresh CLI processes with product reuse disabled on a shared
machine. Each runs two diagnostic compiles and three byte-only compiles,
plus two byte-only compiles when a C suggestion is tested. The other
seven controls had no exact replay, including manual substitution of
the known offset. Pasting the motion stores in Hresvelgr, the target
selection in Ratatosk, the animation application in SelectDirectionalEntry
or the primary action in CoffinBike perturbs additional expressions.
An ordinary division in OrbitEffect also changes signed rounding code.
Changing Vorn's motion query to a field pointer retains 5/5 differences
after the intervention. In IceBoulder_UpdateDamageAnimation the same
generic query substitution that worked for contact damage gets worse
after the replay, from 36/36 to 43/35. These do not produce a positive
diagnosis.
