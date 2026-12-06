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

## Second pass (same day): rematerialization, inline helpers, list lifetime

**Prior work.** `notes/hard-sites_2026-11-23.md` already records eight review rounds on
these two functions (sections "Second attempt", "registry control-flow experiment",
"Registry next-slot classification", "shared wrapper", "transfer", "head slot",
"loop condition", "inline search result reuse"; drafts in `build/hard-sites/registry/`).
It found the r0 struct-value base independently (with lldb), and it found a matching
rewrite: peel the first node and duplicate the link step, so the short-list block has
several predecessors and CSE cannot carry the head across. Review declined that rewrite.
It also covered pointer-to-pointer scans, next-slot locals, reassigned nodes (losing
`entry`'s base keeps both reads but moves the address into a register), inline
insertion helpers taking the registry, the slot or `&global`, and tail insertion.

**update_equiv_regs (local-alloc.c 658-975), read for the rematerialization
theory.** A pseudo set once from a MEM gets `REG_EQUIV` (single block: if
`validate_equiv_mem` finds no conflicting store, and the r0-based store never
conflicts). Its `REG_LIVE_LENGTH` is doubled, which lowers only the *global* priority
("does not affect the priority in local-alloc"). The only place the MEM is substituted
back before reload is `reg_equiv_replace`: a pseudo **set once and used once, live in
more than one block**, whose single use is rewritten to the MEM. A pseudo with two uses
is rematerialized only if reload finds it without a hard register. global.c denies
a register only through `REG_LIVE_LENGTH == -1` (setjmp only, flow.c 1593/1614) or when
every register conflicts. Neither can happen in a 72-byte function that leaves r1/r2
free. The ROM's two reloads into r0 look like a spilled equivalence, but nothing in
the allocator produces one here. The one-use replacement would need two separate
pseudos, each loaded from the global before the loop and used once after it. CSE turns
every later read into a copy of the first, so such pseudos never exist. I see no C that
gets there. Not confirmed with a compile: scope has no knob that forces a pseudo to
memory (`AGBCC_FORCE` only assigns a hard register).

**Coordinator shapes compiled (scope `try` against the draft without the volatile, 4 ROM /
4 draft off):**

| shape (file in `build/vtmp/v2/`, node label in the store) | result |
|---|---|
| `noloc`: no locals, every access through `gSceneLinkList` | same 4/4 (2nd read CSE'd); the most natural spelling, only the reload missing |
| `helper_list`: `MotionTargets_Push(gSceneLinkList, entry)` inline | same 4/4 |
| `helper_pp`: `MotionTargets_Push(&gSceneLinkList, entry)`, `(*list)->first` | same 4/4 |
| `helper_head`: `MotionTarget_PushFront(&gSceneLinkList->first, entry)` | same 4/4 |
| `contains_inline` / `_list`: search as an inline `Contains`, link under `if (!found)` | same 4/4 |
| `assign_in_if`: `if ((list = gSceneLinkList) == NULL)`, list for every access | 7/5: list gets r1, no reloads |
| `while_list`: while-loop, list for every access | 7/5, same reason |
| `late_list`: `list = gSceneLinkList` after the union stores | 11/7 |

(a) An inline boundary never helps. Inlining is done at RTL expansion, and the
inline's return label is deleted by jump1 before cse1, so the helper body is the same
block as its caller. (b) A new `entry` base that is still a copy of r0 (`&obj->link`,
casts) keeps the Pmode base. A second set of the pointer drops the base and does keep
both reads, but the store then goes through a separate register (prior rounds). The
ROM has `entry` in r0, so parameter-order variants do not apply. (c) `&list` would put list in
a stack slot, and the ROM has no frame. Inner-scope or reused locals give list a hard
register (`assign_in_if`, `while_list`). (d) Re-reading into the cursor or list after
the loop is CSE'd to the earlier value (first pass, `cursor_head`). (e) The ten units
never read the singleton twice across an r0-based store. `TriggerManager_InsertTrigger`
gets a natural reload because its intervening store goes through a pointer loaded from
the list, not through the first argument (prior note, "Native registry unlink").

**Exact blocking decision, unchanged:** cse1 (`cse.c` `invalidate` → `true_dependence`
→ `base_alias_check`) keeps the singleton read across `entry->next = ...`, because
`entry` carries r0's `ADDRESS(Pmode)` base. Any ordinary C that keeps `entry` as the
incoming r0 copy and reads a symbol global has this. Only three things reload it: a
CSE block boundary (the declined peeled-scan rewrite), a lost base on the store pointer
(costs a register copy), or an address with no base (integer address, not relocatable).
This bears on owner decision 1 in `docs/DONE.md`: a restructure of the declaration
across the ten units cannot help (every symbol declaration hits the same base rule), so
the choice is between the declined peeled-scan form and documented exceptions.

Matchsearch store: `build/matchsearch/TargetRegistry_RegisterActor` (root = draft
without the volatile; nodes `void-next`, `union-global`, `list-throughout`, and the nine
shapes above by label). The
RegisterSceneActor twin has the same tail and will fall with the same spelling.
