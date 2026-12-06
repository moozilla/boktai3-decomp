# The volatile `gSceneLinkList` in the two TargetRegistry_Register* functions (2026-12-06)

Tags: #matching #compiler #alias #holdout

Lane wk-volatile. Goal: remove the last two linter errors, the local
`extern struct MotionTargets *volatile gSceneLinkList;` in
`src/player/target_registry/TargetRegistry_RegisterActor.c` (0815F6A8) and
`TargetRegistry_RegisterSceneActor.c` (0815F6F0). Result: **neither fell**. Errors are
still 2. This note gives the exact blocking decision, what was ruled out and why,
and what is left to try.

## What the volatile buys

Both functions end with (ROM, identical in the two):

```
2C  ldr r0, [r5]          @ gSceneLinkList            (entry->next = G->first)
2E  ldr r0, [r0, #0x18]
30  str r0, [r3, #0xc]    @ entry->next, entry = r3 = incoming r0
32  ldr r0, [r5]          @ gSceneLinkList again      (G->first = entry)
34  str r3, [r0, #0x18]
```

Without the volatile the draft has the same 72 bytes except that the second load is
gone (`str r3, [r1, #0x18]` reuses the first one). `scope.py FILE.c FUNC why 82`:
**cse pass 1 replaces the second load of `gSceneLinkList` with the first** (same
extended block 68..108, no path). The first post-loop load (0x2C) is natural: the loop
exit is a label, so cse starts fresh there. Only the second reload needs explaining.

## Why no store can make cse reload it (proved with probes)

cse drops a remembered memory value only when `invalidate` finds a store that
`true_dependence` says may alias it. The only store between the two loads is
`entry->next = ...`. Two independent rules in agbcc's `alias.c` each make that store
unable to alias a global:

1. **The first argument never aliases a global.** thumb.h defines
   `STRUCT_VALUE_REGNUM 0`, so `init_alias_analysis` gives r0 the base
   `ADDRESS(Pmode, r0)` (the struct-return pointer), which `base_alias_check` treats
   like a stack reference: "a stack reference can not alias a global". `entry` is
   copied from r0, so every store through it (any type, any form) is known not to
   touch `gSceneLinkList`. Probe (`agbcc -O2`): `void k1(int *ip, struct N *e) {
   e->next = G->first; *ip = 0; G->first = e; }` keeps one G load; the same with
   `ip` as the second argument (r1) reloads G.
2. **fixed_scalar_and_varying_struct_p.** A plain global's MEM is `MEM_SCALAR_P` at a
   fixed address; a `p->field` store is `MEM_IN_STRUCT_P` at a varying address; such a
   pair never aliases, whatever the bases. Probe: a store through `e->a` with `e` in
   r1 does not reload G; `*(int *)p` with `p` in r1 does.

(Type-based alias sets are not what blocks it: the global's DECL_RTL MEM has alias
set 0 in the dumps.)

So for a symbol-addressed `gSceneLinkList` and `entry` in r0, no spelling of the
`next` store kills the value. Variants compiled and recorded:

| variant | result |
|---|---|
| plain `extern struct MotionTargets *gSceneLinkList;` (draft) | 2nd load CSE'd |
| `void *gSceneLinkList` + `void *next` (same alias set) | same |
| global as `union { struct MotionTargets *list; }` member (alias 0, in-struct) | same |
| store through `((union{void*p;}*)&entry->next)->p` | same |
| extra `*(u8 *)&entry->flags = 0` (QImode store, aliases everything) | same (rule 1) |
| struct-wrapped global, 1-element array global | same |
| `struct MotionTarget **head = &G->first; ... *head` / inline `link(&e->next, v)` | same |
| `list` reassigned from G before each use (`list = G; ...; list = G;`) | CSE'd, worse allocation |
| one `list` local for every access (hoping for a spilled REG_EQUIV pseudo) | list gets r1, no reloads, 68 bytes |
| constant-address `(*(void **)0x02000598)` + `void *next` | reloads in a probe (neither rule applies) but the real function then differs at the top (no gcse-hoisted r5): 11 insns; also not the project's symbol style |

## What is left (for a later attempt)

The two reloads look exactly like **one spilled pseudo with a `REG_EQUIV (mem G)`
note, rematerialized by reload at each use**: `ldr r1,[r0]` at 0x08 would be its reload
for the null test, inherited for `[r1,#0x18]` at 0x1C, then after the loop label
(inheritance reset) reloaded from `[r5]` once per use. If that is right, the original
has a single `list` variable used at every access, and something kept it out of a hard
register (local-alloc's `update_equiv_regs` doubling its live length, or global
allocation losing it). The "list throughout" variant gets r1 here, so the missing piece
is what made the original pseudo unallocated; `AGBCC_PRI=` on that pseudo and reading
`update_equiv_regs` / `global.c` allocno priority are the next steps.

The other open mechanism is a cse block boundary (a label, or a skipped `if` block
whose in-struct store makes `invalidate_skipped_set` drop all memory) between the two
statements that a later pass removed; no natural C for that was found.

Matchsearch store: `build/matchsearch/TargetRegistry_RegisterActor` (root = draft
without the volatile; nodes `void-next`, `union-global`, `list-throughout`). The
RegisterSceneActor twin has the same tail and will fall with the same spelling.
