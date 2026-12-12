# scope: an agent-first workbench for matching against agbcc

This file is the spec and the working memory of the scope research thread. It
records what the project owner asked for, what we agreed, what the tool does
today, and what we have learned about agbcc with it. Read it before changing
the tool; update it when a decision or a finding changes.

## Why this exists

The project is about 71% matched (52% without register pinning). Progress has
hit diminishing returns, and most remaining effort goes into trial and error:
edit, compile, compare, repeat. That is what verifiable-reward training makes
agents good at, and it is expensive. Earlier research tools (beam search over
"spellings", a mutation-mined hint ranker, many single-purpose scripts) moved
the same way: more search, more scripts.

The goal of this thread is the opposite: make the compiler *legible*, so that
an agent (or a human) can see why agbcc produced what it did and change the C
in an informed way. The intended unit of work is "ask the compiler a precise
question, get a precise answer", not "try another variant".

Measured by: progress per token and per tool call, judged on live work (new
matches, removed hacks), never by re-solving history.

## What the owner wants (the brief)

The end state of the project:

* **100% natural C.** Byte-identical, but written the way a person would have
  written it for this game: no register pins, no `asm("")` barriers, no
  `*(u16 *)((u8 *)p + 0x172)` field access. Documented hacks are acceptable
  when nothing else works, but they should be few, explained, and ideally not
  tied to one register. Intentional assembly (crt0, SDK asm) is excluded.
* **Readable and organized.** Consistent names, systems grouped into a real
  source tree, shared headers instead of per-file struct copies, enums for
  magic constants, comments that say what code does.
* **Who it serves:** the owner's translation and modding work, a translation
  toolkit for others, later ideas (the other Boktai games and regional
  versions, native recompilation, engine swaps). And the wider GBA decomp
  community, assuming they work with agents heavily.
* **Budget:** as cheap as possible on a fixed subscription. The dream is a
  toolkit good enough that one model thread on a cheap plan can decompile a
  game in a week. Tooling plus skills should let small models do routine
  matching; large models design tools and solve new compiler behavior.
* **Visibility:** the owner wants to follow along and learn how decompilation
  works, so agents should over-explain what they are doing while working.
  Human UX is secondary to agent UX for now.

### The phases (agreed)

Work proceeds **per subsystem**, through all phases while its context is warm,
rather than one phase across the whole ROM:

1. Every function has a draft.
2. Drafts match (concessions such as register pinning allowed as interim).
3. Concessions are removed: natural C.
4. Cleanup: names, shared types and headers, file layout, comments.

Agents may hoist a type into a shared header when it is clearly global;
subsystem boundaries are soft. A possible extra concession tier: "verified
equivalent" (semcheck-proven same behavior, bytes differ), useful for
modding and porting before matching is complete.

The first subsystem is **Bosses** (160 KB of code: 42% natural, 13% pinned,
33% drafts, 12% undrafted at the start).

### Principles for the tool

* **What-if and why, together.** A knob that flips a decision proves *which*
  decision matters (what-if). The tool must also show *what in the C feeds
  that decision* (why): the quantities the compiler compared and the C lines
  they came from. Without the why, agents guess C shapes at a known target,
  which is spray-and-pray by hand.
* **Program structure, not only compiler structure.** Many register
  problems are really missing macros, inline helpers, shared variables or
  wrong types. The agent's job is to find the program the original authors
  wrote; the tool's job is to make the compiler's behavior visible enough
  that the right structure is obvious. `do {} while (0)` blocks are usually
  macros: the fix is to reify the macro, not to ban the shape.
* **Progressive disclosure.** A screenful of summary on stdout; full detail in
  files the agent can grep or jq; handles (insn uids, pass names) to drill
  into. Never thousands of lines of listing by default, never a summary so
  terse it hides what the agent needs.
* **Familiar formats.** objdump-style asm, gcc RTL as gcc prints it,
  gdb-like stepping. Standard shell tools on the artifacts. No private DSL.
* **One call for the common case.** Every tool call costs latency and resends
  cached context. The default command should answer the usual first three
  questions at once.
* **Fast.** Interactive questions in well under a second; parameterized
  searches (when a hypothesis has 20 variants) in milliseconds per variant.
  Search is fine when it tests one hypothesis; it is waste when it replaces one.
* **Knowledge lives in code and next to the code it explains.** Pointers from
  a decision to the agbcc source lines that make it, so an agent reads 30
  lines instead of searching 700k tokens. Any annotation of the compiler
  source must be curated understanding ("how this works"), not appended
  one-off notes.
* **Every match leaves the toolkit better.** When the tool's output surprised
  the agent, or it took several calls to understand something, improve the
  tool so the next agent sees it in one.
* New tool, own directory. Duplicating code from older tools is fine for now;
  old tools are retired in the project's cleanup phase, not here.

### Ideas recorded for later

* A greppable corpus: normalized asm (registers and addresses abstracted) and
  paired C for every matched function, plus draft-to-match history as patches.
  The agent greps it ("which matched function has this 6-insn window, and how
  was its C written?") instead of a tool ranking hints for it.
* Shape vs allocation split: force the ROM's register assignment on the
  draft's pre-allocation RTL. If that reproduces the ROM, only allocation is
  wrong; otherwise the shape (control flow, CSE, loops, types) is wrong. Gives
  large functions a decomposable intermediate milestone. Reload may resist.
* Refactoring as an IDE operation: extract a repeated shape into a header
  inline or macro, rewrite all call sites, recompile every affected unit,
  report matches. Same machinery serves phase 4.
* A watchable session journal (current function, diff, decisions examined)
  rendered for the owner. For now: agents narrate in chat.
* Searchable agent session logs (Claude Code keeps JSONL transcripts).
* Emulator-driven naming of constants (watch a field, see what changes).

## The tool today

```
python3 tools/scope/scope.py FILE.c [FUNC]        real differences, one call
python3 tools/scope/scope.py FILE.c KNOB=V ...    same compile with instrumented knobs (a what-if)
python3 tools/scope/scope.py insn UID [FUNC]      one RTL insn through every pass (FUNC: name, sub_ label or address)
python3 tools/scope/scope.py uses REG... [PASS...] which insns (uid@C line) use a pseudo after each pass
python3 tools/scope/scope.py FILE.c inverse [FUNC] [--against EXACT.c]   infer priority and eviction decisions
python3 tools/scope/scope.py FILE.c why UID       why insn UID has the registers it has (see below)
python3 tools/scope/scope.py FILE.c why all [RANGE]   why on the first real difference of each hunk (SCOPE_WHY_MAX=24;
                                                  RANGE: 0xLO-0xHI ROM addresses, +0x40-+0x80 offsets, 120-180 C lines)
python3 tools/scope/scope.py FILE.c spill         is the whole difference reload's spill rotation?
python3 tools/scope/scope.py FILE.c life NAME...  the insns flow counts toward a pseudo's live length, by C line
                                                  (a pseudo cse/gcse removed: its sets and uses before that pass)
python3 tools/scope/scope.py FILE.c pre           gcse's PRE replacements by expression: C names, pool values, where
                                                  it is computed and inserted, the lines replaced, AGBCC_NOPRE=k scores
python3 tools/scope/scope.py A.c vs B.c [FUNC]    two drafts' allocation side by side: rank, priority, refs/live, prefs, register
python3 tools/scope/scope.py FILE.c pins [FUNC]   FUNC's pins / barriers (and its inline helpers'): each alone, grouped, all; greedy removal;
                                                  with none, the do/while(0) statement macros FUNC uses (their loop doubles flow's refs)
python3 tools/scope/scope.py FILE.c try V.c... FUNC     score whole-file variants (or `try KNOB={a,b}`: one variant per knob value), best first (by shape distance), ~12 ms each; on a unit of several functions name FUNC (without it, try uses the last-scoped function or refuses; a MATCH row names its function)
python3 tools/scope/scope.py FILE.c insn UID      (also `FILE.c uses REG...`): compile FILE first, then show
SCOPE_TRANSFORM=tools/scope/transforms/X.py scope.py FILE.c   what-if over the preprocessed source
python3 tools/scope/scope.py FILE.c shape [FUNC]  the diff with low registers blanked: order and shape differences only
python3 tools/scope/scope.py FILE.c frame [FUNC]  stack slots, ROM against draft, with the pseudo (C variable) reload put in each;
                                                  a ROM slot holding a pool constant names the draft pseudo whose REG_EQUIV
                                                  keeps it out of memory and scores AGBCC_NOEQUIV on it (fact 32)
python3 tools/scope/scope.py FILE.c preorder [FUNC]  the ROM's order of PRE's spilled field addresses against gcse's hash table:
                                                  the model checked on the draft, the slots out of order, the table sizes
                                                  (insn counts) and pseudo renumberings that give the ROM's order, and the
                                                  body lines whose field offsets an inline helper would fold (fewer insns)
python3 tools/scope/scope.py FILE.c FUNC dump PASS [--short] [--grep RE]   FUNC's RTL after one pass (dump --list names
                                                  the passes); --short: one line per insn/label/loop note with its C line
python3 tools/scope/scope.py FILE.c FUNC dump --diff [A.c] B.c   the first pass where two drafts' RTL differs (pseudos,
                                                  labels and uids renumbered), its differing insns, and the count per pass
python3 tools/scope/scope.py FILE.c FUNC shapes LINE|TEXT [TARGET]   meaning-preserving rewrites of one statement
                                                  (and its loop or declaration), each scored; TARGET notie:A:B, pri:A>B or
                                                  reg:A:rN or pre:N ranks the rewrites that flip that compiler decision first
python3 tools/scope/scope.py FILE.c hoist [FUNC]  loop-invariant motion pass by pass: what loop.c moved out, what stayed, and why;
                                                  then for each hoisted variable it scores the dead re-set before the loop's closing brace
python3 tools/scope/scope.py todo [N] [addr|prior|size]   functions with no C yet, in ROM order (default) or by prior art/size
python3 tools/scope/scope.py twins [N] [all]     every draft (all: also no C) with its closest matched relative by like's ranking,
                                                  best first: twin >= 0.75 similarity, near >= 0.45 covering >= 40%,
                                                  * marks a relative with pins (its de-pinned C fixes both)
python3 tools/scope/scope.py new FUNC             open FUNC: build/scope/work/FUNC.c (its unit with a stub, or a like twin's C)
python3 tools/scope/scope.py land FUNC [--name N] [--rom] [--nonmatching] [--allow-pins]   put the draft into src/ and check it
python3 tools/scope/scope.py rename FUNC NEW      functions.csv plus every C spelling of the old name or sub_ label
python3 tools/scope/scope.py like FUNC|ADDR [N]   matched functions sharing the most rare 3-insn windows (helpers to reuse)
python3 tools/scope/scope.py rom FUNC|ADDR        ROM listing, literal pools as data, calls named (no draft needed)
python3 tools/scope/scope.py fields OFF... [STRUCT]   structs with members at these offsets (agbcc-measured layouts)
python3 tools/scope/scope.py census [CALLEE]      register-pinning concessions and drafts grouped by the call they serve
```

`life` takes C variable names or pseudo numbers (names survive edits, numbers
shift). It walks flow's block liveness backward with flow.c's own rule (one
per insn where the register is live before it, plus one where it is set), so
its count equals the `Register N used R times across L insns` line; compare
two drafts by name to see which C line gained or lost an insn.

`pins` (phase 3) looks only at the concessions that can change FUNC's code: those
in its definition and in the unit's inline helpers it reaches by calls (it says how
many others the unit has; earlier it offered those as free removals). It compiles
the file once per concession with that one removed, then once per group whose
members may only work together: every concession of FUNC and its helpers, each
helper's, and a pin with the barriers on the same variable. It writes
`build/scope/drafts/FUNC.no_pins.c` (all of them removed: the near-miss draft a
rematch starts from), then removes greedily (singles and groups, cheapest first,
keeping each removal that adds nothing) into `FUNC.fewer_pins.c`. It names helpers
other functions of the unit also use, and header helpers with concessions FUNC
calls (a header edit: check every unit including it). Variants stay in
`build/scope/drafts/.pins/` for `why`. It handles one-line pins
(`register T x asm("rN")`, the `register` keyword is kept) and one-line
`asm("" ...)` statements; suggested by the second Haiku trial. It supersedes
`tools/depin.py` and the earlier depinning worker's group sweeps: the free
removals are used up, and what is left is rematching from `FUNC.no_pins.c`.

`SCOPE_TRANSFORM` points at a module with `transform(text) -> text`, applied
to the preprocessed source before compiling: a what-if that leaves the file
alone. `transforms/random_table_literal.py` writes `gUnk_0203B400` as the
integer address (see the literal survey below).

`why UID` recompiles with `CSE_WHY=UID CSE_DEBUG=1 CSE_PATHS=1` and
`AGBCC_DUMPPRI`, and prints in ~10 lines (in a matched
unit with several functions and no FUNC named, the function `scope.py FILE FUNC` compiled
last; before, it fell to the file's last definition and explained an unrelated insn):

* the statement's source file and line, including inline headers. Header text comes
  from the compiled preprocessor input; a header line number never selects an
  unrelated line in the caller. Main-file text keeps the author's spelling;
* the ROM and draft instruction, and which pseudo holds the differing register
  (operands matched by position between the lreg dump and the same insn after
  reload, so local-alloc pseudos are covered). When the listing shows a pure
  register swap as a `-` row and a `+` row (the alignment counts high
  registers, so `mov ip, r2` and `mov sb, r2` do not pair), `why` on the `+`
  row finds its ROM twin by shape and explains it as one insn;
* the insn's registers after every pass that changed them, pseudos named by C
  variable (`24 (phase)`);
* for a cse change: the equivalence class at the first look (cheapest first,
  each member with its class head), each look's extended block and branch
  path with C lines, and the class-head takeover that decided it, phrased as
  "23 (result) became canonical over 24 (phase) at insn 622 (line 67): its last
  use, insn 583 (line 104), is later than ..." plus the three levers;
* for an allocation difference: the pseudo's global/local record (rank,
  priority, refs, live length, calls crossed), with flow's own live length
  when allocation sees a different one (doubled for a constant register,
  fact 10; changed by regmove), then the first of:
  * reload evicted it from global alloc's choice and re-placed it (fact 13),
    plus which value the ROM keeps in the draft's register and whether the
    two are ever live together in the draft;
  * who already held the ROM's register during its life (hard conflicts
    come from local alloc and fixed uses);
  * the rival: the conflicting pseudo the ROM keeps in the draft's register,
    which global alloc ran after this one (and whether the draft's register
    was a preference, fact 11), or an earlier-allocated pseudo that took the
    ROM's register;
  * where a preference came from: the insn where expand_preferences merged
    it in, with that insn's REG_DEAD notes in order (fact 11);
  * find_reg's own view (fact 16, from the compiler's F record): conflicts,
    the registers pass 0 may reuse, the ones a later pseudo prefers, and which
    test kept the ROM's register out. When the ROM's register was simply not
    in use yet, it names the pseudo that takes it later (preferring one the
    ROM also keeps there) and the arithmetic to allocate that one first;
  * in both rival cases the arithmetic to flip the order: refs or live length
    each side would need, live lengths in flow's units, and the
    `AGBCC_PRI`/`AGBCC_FORCE` what-if that confirms it; when the pseudo's life
    is doubled by a REG_EQUIV note (fact 20) and the undoubled life alone would
    win, it says so and gives `AGBCC_NOEQUIV=REG` (the random table in
    sub_080A34BC, sub_082335F0 and sub_08234868);
  * find_reg's takeover of a local-alloc register (fact 49). From the
    `K` and `E` records, `why` shows the actual evicted values and the
    references per live instruction on each side. When a local sees the
    eventual holder of the ROM's register, `why` also names an overlapping
    local that held the register before the global takeover. In Bat_UpdateDefeat
    the shared sampler's table initially takes r5, the burst origin evicts
    it, and the table moves to sl. The position-range pointer's initial
    allocation still reflects the table's first placement;
* for a reload register (operand not a pseudo before allocation): the reload
  choice number, the spill registers as that choice saw them (free, shared
  with another reload of the insn, holding a named pseudo, taken), the
  previous three choices, and then either the concrete `AGBCC_SPILL=K:D` that
  gives the ROM's register and the register the ROM's previous choice must
  have taken (`the ROM's r3 means its previous choice took r2, not r0`), or
  why no rotation gives it: a pseudo lives there (named), another reload of
  the insn has it, pass 0 shares a register first, or it is not in the
  function's spill set at all (SceneActorControl_UpdateWanderTarget's r3).
  Inherited reloads since the previous choice are listed (they make no
  choice); `why` on an inherited reload names the insn it reuses.

`spill` greedily shifts reload's spill rotation (`AGBCC_SPILL=K:D`) before each
reload choice from the first differing insn on, keeping shifts that shrink the
diff. Each choice tries only the shifts that give it a different register (one
per free register, from its X record), and the choices next to differing insns
go first, so the budget is not spent on early choices (Player_GetSmoothedDirection:
1 compile, was 7; NidhoggrDuel_OnDamageCollision: 2). A MATCH means the C
has the right shape and pseudos and only reload's rotation state differs.
Before searching, `spill` names any low register the ROM reloads into that is
not in the draft's spill list. `finish_spills` builds that list from every
register some insn's `find_reg` picked, so a list one register shorter shifts
nearly every later choice, and no `AGBCC_SPILL` shift can fix it. The line names
the pseudos that hold the register in the draft. In OrbitEffect_UpdateManager,
the ROM rotates over r0 to r3, but in the draft a dead field-store zero held r3
and the list was r0 to r2 (130 / 126 differing).

A high-register load can consume a scratch choice even though the load
disappears during reload. Both `why` and `spill` identify these choices by
joining the allocator record, the original SET, an actual reload choice
and the deletion note. On a match, `spill` lists the spill registers and
any such choices. When a single shift matches a failed draft and the
previous choice belongs to a deleted hoist, `spill` tests the motion
independently within its compile budget. Existing motion or rotation
overrides suppress this extra probe. See [the paired wireless
draws](../../notes/wireless-reloads_2026-12-12.md) for a case where the
first hoist is harmless and the second shifts a seemingly unrelated load.

The rotation records come from `AGBCC_DUMPPRI`: after each `R` line (choice K,
insn, register, C line, value) an `X` line gives the index the scan started
after and each spill register's code (`S` shared, `A` free, `L<n>` pseudo N
lives there, `H` a hard register lives there, `T` another reload has it, `C`
class, `M` mode); `I` lines record inherited reloads (insn, pseudo, spill
index, the insn whose reload it reuses).

It re-executes itself under `build/venv` for capstone. FUNC defaults to the
function defined in the file's `#ifdef NONMATCHING` block; the ROM side is
found by name, or by the `INCLUDE_ASM` name in the `#else` branch.

One compile with the instrumented agbcc (`-g -dp -da`) yields:

* the code, linked at the ROM address (literals and calls resolved);
* the C line of each instruction (DWARF line table of the object);
* the RTL insn uid of each instruction (`-dp` comments in `u.s`);
* the RTL after every pass (`u.i.rtl` ... `u.i.mach`).

Both sides are disassembled with capstone. Literal loads compare by value
(`ldr r0, =0x16F`), branches and jump-table words by where they land after
alignment, so offsets that moved only because code shifted are hidden and
counted. Each row in a hunk shows ROM, draft, C line, insn uid and the pass
that first produced that insn (`rtl` = expand, `gcse`, `cse2`, `combine`,
`greg/reload`, `mach` = late splits and reorg).

Artifacts in `build/scope/FUNC/`: `diff.txt` (whole aligned listing),
`diff.json` (same rows), `u.s`, `u.i.PASS`, `stderr.txt` (knob traces such as
`CSE_DEBUG` land here). ROM symbols and the function inventory are cached in
`build/scope/cache/`.

Knobs of scope's instrumented compiler (`tools/scope/build_agbcc.sh`): `AGBCC_NOGIV=U1,U2` /
`AGBCC_GIV=U1,U2` (loop.c: keep the giv set by insn U unreduced / reduce it anyway;
`AGBCC_LOOP_TRACE=1` lists each giv with `fn=`, type, benefit and decision; added after
sub_0803D430's worker asked for a strength-reduction explainer, where NOGIV=66 alone takes
26 to 23 ROM insns; no-knob output identical on 400 loop units and 458 NONMATCHING files; caveat from that worker's second round: the NOGIV=66 hit was the player-slot
address, which the ROM *does* step, so the gain came from allocation side effects; a probe hit on
a giv says the decision matters, not which side the ROM is on: check the ROM listing for a
post-increment or a stepped register before writing C; it reached 24/25 by C, not a match),
`AGBCC_NOMOVE=U1,U2` (loop.c: leave the invariant set by insn U in the loop; `AGBCC_MOVE=U`
is the reverse). Either accepts `UID:LOOP` to target one loop start, so a
different loop can still move the instruction. `probe` tests the scoped
alternative when multiple loops evaluated one UID. With
`AGBCC_LOOP_TRACE=1` the trace also prints `loopopt fn=` once per loop pass, a `cand` line
for every pseudo set in each loop (may_not_optimize, maybe_never, used_before, in_block,
set_in_loop, invariant), a `move` line with the threshold arithmetic and a `match` line
for each equal invariant combine_movables folds into an earlier one (its savings and
lifetime join that one's test); `probe` flips each hoist and `hoist` prints the table),
reload1.c `S` lines in names.txt (each stack slot:
pseudo, sp offset, size, allocation order; `frame` reads them),
`CSE_NOCANON=N`
(new reg N never becomes a class head), `CSE_KEEP=N,...` (keep N canonical),
`CSE_DEBUG=N` (trace `make_regs_eqv` for new >= N), `CSE_PATH=1` (trace each
jump cse follows), `CSE_NOFOLLOW=K` (refuse the K-th follow),
`AGBCC_GCSE_T=N` (gcse hash table size), `AGBCC_PRI`, `AGBCC_FORCE`,
`AGBCC_DUMPPRI`, `AGBCC_SPILL` (local-alloc / reload; see the sources for
syntax). Added in this thread (in `tools/scope/agbcc.patch`):

Pseudo knobs accept unambiguous C variable names as well as numbers:
`AGBCC_PRI=table:+214`, `AGBCC_FORCE=table:ip`, `AGBCC_COMBKEEP=base,resource`,
`AGBCC_NOEQUIV=table`, `CSE_KEEP=value`, and `CSE_NOCANON=value`.
`AGBCC_COMBKEEP` prevents combine from substituting instructions that set the
selected pseudos; it diagnoses a lost set or copy, rather than changing the
ordinary build. A name optimized away or shared by several pseudos is an error;
use the number from the relevant RTL dump in that case.
Keep the full `AGBCC_` prefix: abbreviated keys such as `FORCE` or `NOTIE`
are rejected because the compiler otherwise ignores them silently.

* `AGBCC_REGCLASS=1`: regclass.c prints, for each pseudo and pass, its
  preferred and alternate class and the cost of every class
  (`R func pseudo passN pref=... alt=... mem=... LO_REGS=... STACK_REG=...`).
  `AGBCC_REGCLASS_TRACE=N` prints what each insn adds to pseudo N's costs
  (`RI N passN uid U ...`). A pointer whose `pref` is STACK_REG is allocated
  from its alternate class, which includes ip: on Thumb `p + imm` with imm a
  multiple of 4 votes for STACK_REG (`add rd, sp, #imm`), any other imm and
  `p + reg` vote for LO_REGS (fact 92).
* `CSE_WHY_ALL=1` records the same candidates for all instructions in one
  diagnostic compile. `why all` uses that trace to answer each hunk, keeping
  both passes and repeated visits. It falls back to individual compiles if
  the instrumented compiler predates this option or debug bytes differ.
* `CSE_WHY=UID`: for each SET of insn UID, every time cse processes it, print
  the candidates (`src`, `src_folded`, `src_eqv`, `src_related`) with costs
  and the equivalence class in order, each member tagged with the insn at
  which it entered the table. This is the "why" for a cse substitution.
* `CSE_NOFOLLOW_JUMP=UID[:PASS],...`: refuse every follow of those jumps,
  optionally only in cse pass 1 or 2. Only the follow across an unconditional
  jump (the BARRIER case) is refused; conditional branches on a path and
  skips around a block are path enumeration, which this knob does not touch.
* `CSE_PATHS=1`: print every extended block cse processes, as
  `path pass=P from=UID to=UID cuid=A..B branches=N: 21A 102A 620N 623T`
  (T taken, N not taken, A skipped around).
* Trace markers: `cse pass 1 FUNC` / `cse pass 2 FUNC` separate the passes in
  stderr whenever a cse knob is set; `eqv` lines (CSE_DEBUG) carry `at=` (insn
  being processed), `newlastuid=`/`firstlastuid=` (the last-use insns
  compared) and `head=` (the class head after the decision); `CSE_WHY` class
  rows carry `canon N`, the member's current class head.
* `AGBCC_NOREG=REG,...`: local and global allocation leave those pseudos
  without a hard register. Reload then gives each one a stack slot, or
  substitutes its REG_EQUIV value (a constant or a memory read) at every use.
  A ROM operand that is read from memory straight into a reload register, with
  no allocated register of its own, looks like this (`mov r3, r8; ldrh r3,
  [r3]; adds r0, r1, r3` in ActorMarker_LaunchFragments).
* `AGBCC_NOEQUIV=REG,...`: update_equiv_regs gives those pseudos no
  equivalence, as a second, different set would. A spilled one then gets a
  stack slot instead of being rematerialized at each use. It is the what-if for
  a ROM that stores a constant to the stack right after loading it
  (`ldr r5, =0x203B400; str r5, [sp, #4]`) and reloads it from there. It also
  skips update_equiv_regs' doubling of the live length. On
  ChargedBurst_EmitSpark (082335F0), `AGBCC_NOEQUIV=36` (the random table)
  turns the best draft into an exact `-g` compile; see
  `notes/opus-charged-burst-spark_2026-10-31.md`.
* `AGBCC_COMBKEEP=REG,...`: combine never merges an insn that sets one of
  those pseudos into another insn (the what-if for a load or copy the ROM
  keeps).
* `AGBCC_RTRACE=1`: a reload trace in stderr: pseudos kicked out of spill
  registers (`RT kick`), each spill register chosen for an insn (`RT insn U
  spill rN`), the spill cost order at each insn with reloads (`RT order`,
  ascending uses), and the output-reload deletion decisions (`try
  delete_output_reload`, `inherit rN store=UID`, `dor ...`).
* `AGBCC_ALIAS_TRACE=1` or `=SYMBOL` (2026-12-09): every alias.c
  `true_dependence` query (may a store kill an earlier read?) prints
  `alias: PASS insn UID in FUNC: CONFLICT|no conflict (RULE)` followed by the store
  and the read MEMs. Each MEM line gives its alias set, `in-struct`/`scalar`
  flags, `volatile`, whether its address is fixed or varies, and its base term.
  PASS is `cse invalidate` (UID is the store cse is scanning), `gcse ...`
  or `loop invariance`. RULE names the test that decided it: different alias
  sets, base_alias_check, memrefs_conflict_p, fixed_scalar_and_varying_struct_p,
  QImode/AND/BLKmode, or "no rule separates them". With a symbol name, only
  queries whose store or read address mentions it are printed. In cse that
  includes a register cse knows holds the symbol's address. Use it when the
  ROM reloads a global after a store and the draft reuses the first load, or
  the reverse. Run it as `AGBCC_ALIAS_TRACE=gMotionTargetRegistry scope.py FILE.c FUNC`;
  the lines are in `build/scope/FUNC/stderr.txt`. Fact 265 is the first finding.

With no knobs set the instrumented compiler emits the same code as agbcc
(checked on 62 files, default and NONMATCHING, after these additions; again
on 80 compiles after the trace markers and `CSE_PATHS`).

**scope has its own compiler.** `tools/scope/agbcc.patch`, built by
`sh tools/scope/build_agbcc.sh` (20 s) into `build/scope/agbcc/gcc/agbcc`. It
began as a copy of the shared `tools/patches/agbcc-instr.patch` (rasolve,
agbserve), which other threads keep extending. When both lived in one file,
merging main into this branch meant re-merging and re-verifying a compiler
(2026-10-24), so they were split: changes on either side never touch the
other. Ideas from the shared patch (e.g. `AGBCC_WHYREG`, `AGBCC_PREF`) can be
ported here deliberately. Incremental rebuild after editing one file:
`make -s normal BASE_CFLAGS="-O2 -std=gnu11 -Werror-implicit-function-declaration
-Wno-error=incompatible-pointer-types -Wno-everything"` in
`build/scope/agbcc/gcc` (2.5 s); then regenerate that file's section of
`tools/scope/agbcc.patch` (`diff -u --label a/F --label b/F`).

### Inverting register and address decisions

For a register rotation or a field load that changed address form, start with

```sh
build/venv/bin/python tools/scope/scope.py build/plain.c FUNC inverse
build/venv/bin/python tools/scope/scope.py build/plain.c FUNC inverse --against src/unit.c
```

The second form also measures a matching source such as the current code before
a cleanup. Rebuild the diagnostic compiler once with `tools/scope/build_agbcc.sh`
if the inverse trace is missing. No diagnostic settings go into a matching build.

* A constant held high can disappear from every aligned use. Look for
  a ROM low-register copy opposite a draft move to a high register, or
  a ROM literal load opposite a load and a high-register move.
  `equiv_origin.py` checks the defining UID and tests a single
  `REG_EQUIV` doubling only if removing it would beat the unique global
  blocker. A local occupant also requires a measured eviction. For one
  direct random-table assignment, it checks the typed layout in a
  temporary draft. See [SpiralBurst and controls](../../notes/spiral-burst_2026-12-12.md).
* An isolated high-register difference can come from the order of the
  initial **low** allocations. `why` prints the registers available
  when reload actually retried the value. `inverse` compares those
  against the initial `regs_used_so_far`. If a single conflicting
  constant could win the last low slot by losing its equivalence,
  it tests that prediction. The replay has to change who retried and
  reproduce both high placements. See Hresvelgr_UpdateBoundaryBarrage
  at 081A0BC8. Another use of the same high register in the ROM does
  not establish that an extra live-range conflict is needed.
* A ROM load through a computed address can correspond to a draft load
  with a small immediate offset, or vice versa. `field_address.py` uses
  this operand difference, one uniquely defined pointer to a nested
  struct and the actual expanded memory references to predict one C edit.
  It can select a store and a later test or a comparison and update of
  the same member. Expansion preserves comparisons CSE already removed.
  The private test file must preprocess to precisely the proposed changes.
  Only an exact match with and without `-g` supersedes the register report.
  The diagnostic also checks for an address shared by CSE or PRE. When
  it finds a PRE event at the relevant use, it tries suppressing only
  that event and compares the complete result with the other version.
  This needs no matching reference. Ambiguous load pairs and unsuccessful
  edits fall through to ordinary allocation analysis. See
  [the worked Tutorial and SolarBomb cases](../../notes/scope-inverse_2026-12-12.md).
* Repeated ROM increments and extra draft multiplies can expose a missed
  loop strength reduction. `loop_stride.py` finds the multiply through a
  typed array, checks the equal constants merged by `combine_movables`
  and estimates how many more one-use multiplies would cross the first
  loop pass's threshold. It tries the existing array expression on simple
  element stores only if their count accounts for that deficit. To make
  a recommendation it needs both exact compiles, the same source lines
  in the new merge, the actual move in the edited loop and new increments
  at local allocation. It reports the effect of moving just that constant
  in the original loop separately. This case and the field case leave the
  draft untouched. Check the source for equivalence and validate the final
  unit with the stock toolchain.
* A pseudo that needs two registers in different instructions is a reason to
  inspect its tie, lifetime or reload. The tool includes already matching uses
  in this test. It discards ambiguous operands and whole-register guesses for
  multiword values. Check the alignment if instruction shapes differ.
* High registers count toward scope's shape distance. An isolated delete
  and insert that differ only in high-register names can still be a pure
  allocation change. For a new transfer to a high register, the previous
  result must be its input. For a transfer out, the next operation must
  agree across reload after the substitution. Ambiguous alignments among
  repeated operations provide no evidence, even on a single paired row.
  See `transfers` in the JSON for the binding and the neighboring UID.
* A missing high-register transfer and repeated large address adds can
  mean that the inliner exposed a common field offset before jump1.
  `pre_fold.py` predicts one repeated address. The diagnostic compiler
  tests `AGBCC_FOLD_ADD=BASE:OFFSET:FUNCTION` on adjacent constant/add
  pairs using target validation. A diagnosis requires all predicted
  substitutions, an actual PRE owner in the needed register and matching
  plain and debug bytes. For simple duplicated stores or a known typed
  flag operation it also checks a scratch C change. See the
  [Registry and Ice Boulder examples](../../notes/scope-pre-addresses_2026-12-12.md).
* A **pure stack-slot permutation** can come from the number of pseudos
  a helper consumes at expansion. `pre_shift.py` solves the suffix shifts
  that satisfy all modeled PRE bucket inequalities at the observed table
  size. `AGBCC_GCSE_SHIFT=FIRST:DELTA:FUNCTION` replays a proposed change
  to the hash input of field addresses using base FIRST or later. With a
  call to a simple inline setter, `inline_effects.py` can find an existing
  setter making exactly the same ordered field writes and use its saved
  pseudo limit to predict the shift. Printing the C edits requires both
  compile modes to match, the measured bucket changes to agree, and an
  inverse hash experiment to reproduce the full failed draft. Check the
  whole translation unit for any other callers. See
  [the Skeleton and Golem cases](PRE_STACK_ORDER.md#predicting-an-inline-substitution).
* A cycle of global owners can be a single priority change across multiple
  competitors. The mover can be either the first or last by rank. The hard
  numbers themselves may wrap around after evicting a local. `priority_chain.py`
  requires a closed cycle of unambiguous operand demands with all owners
  conflicting. It replays each distinct tie and strict crossing and checks
  the new ranks and registers. When unit weights would clear the final
  threshold, look at the printed uses inside loops. For simple field stores
  wrapped in one or more one-shot macros, the tool tries the corresponding
  plain C assignments in an isolated file. A suggested edit matched both
  modes. A second trace can confirm the post-edit references and priority.
  Check the whole unit separately. See the
  [Ghost example](../../notes/scope-inverse_2026-12-12.md#ghost-at-08096d38).
* One priority reversal per conflicting owner pair is replayed on the plain
  compiler path. The strict crossing thresholds hold other quantities fixed.
  Local spans count two slots per instruction. The listed vanished instructions
  were counted in one span alone. Check whether a normal C expression changes
  those instructions before the relevant allocation pass.
* The pass that emits a copy matters. A destructive Thumb immediate add can
  gain an operand copy during reload. Inserting that copy before allocation
  may change a local span by two slots or change a global destination's
  reference count and live length together. The tool pairs the same add UID
  across lreg and greg, checks the physical operands and predicts strict
  crossings. Only those candidates get a trial with
  `AGBCC_TRYCOPY=DEST:SRC:IMM:FUNC` in regmove. Confirmation requires both
  the copy marker and the predicted counters. An exact trial identifies a
  sensitive source expression. A C temporary there can disappear in CSE.
* A call ending a block may retain a non-emitting `USE (const_int 0)`
  after CSE folds an inline guard. This costs two slots. Inverse tests
  adding or removing it with `AGBCC_CALL_USE=+FUNCTION:CALLEE` or
  `-FUNCTION:CALLEE` when exactly one local span would change enough to
  win. A reference can establish the original jump and label and reverse
  the edit to recover the draft bytes. Look for a real optional call in
  related routines. For a worked example and signed argument controls,
  see [the Otenko exercise](../../notes/scope-call-use_2026-12-12.md).
* A literal in the final argument register can hide a missing instruction.
  If computing it before the hard argument moves would reverse a local
  priority pair, `AGBCC_TRYARG=PREV:H:K:FUNC` models a constant formed after
  CSE. PREV is the preceding argument's pseudo, H the last register r1-r3
  and K the immediate. The post-CSE probe creates one pseudo. Combine,
  allocation and reload run normally. In Otenko, a mask placed in a byte
  field for a control experiment becomes 0x10 in combine. Its hard argument
  copy vanishes at reload but contributes two slots to the projection's
  span. A scalar literal gets propagated too early. Evidence for a timing
  change says nothing about whether a made-up field belongs in the source.
* A global field address can win **without** a priority change. For two
  stores separated by a conditional call, `AGBCC_TRYFIELD=P:FUNC` splits
  the address at a single field overwrite. Between CSE2 and flow, it
  copies P just before the call and uses the new pseudo in the following
  store. A local copy crossing the call can reserve the desired saved
  register before global allocation runs. Inverse checks that P crosses
  no calls afterwards, the new local crosses one, both get the same hard
  register and the owner gets the ROM's other register. The result tests
  a lifetime hypothesis.
* Once the preceding split is exact, inverse also checks where the
  destination first formed and why CSE removed it. An address formed
  after the fallback call cannot span it. For an earlier address whose
  last use beats the old representative but stays within the current
  path, `AGBCC_CSE_EXTEND=UID:NEW:FIRST:MASK:FUNC` treats just this
  comparison in `make_regs_eqv` as outside. MASK selects pass 1, 2 or
  both (3). No live range or instruction is added. Inverse checks the
  actual CSE markers, the local and global placements and the output
  bytes. A pass with no copy left is reported separately. CSE counts
  every mention of that pseudo including later assignments, even ones
  flow will drop. Check the next real use of the destination. Dead
  assignments, unused return values and artificial aliases are controls
  only. See the [DarkLoan experiment](../../notes/scope-grouping_2026-12-12.md).
* A pre-call copy can also survive CSE1 and lose its last use in CSE2.
  In that case inverse compares the CSE, loop and CSE2 dumps, then
  requests a plain trace with `AGBCC_CSE_LOCATE=NEW:FIRST:FUNC`.
  The instruction UIDs can differ even when both builds agree on bytes.
  Only a unique decision with matching visits in both passes is replayed.
  Check the source lines for the earlier uses lost before CSE2.
  See the [second-pass example](../../notes/scope-cse-copies_2026-12-12.md).
* CSE1 can itself reverse its choice. The same copy wins on a short
  path and loses when a later visit reaches another store through the
  same name. Inverse checks the actual store destinations in the jump
  and CSE dumps, then reports the source statement for the later store
  removed in CSE1. A shared setter may place a conditional correction
  after the paths join if another caller really needs that correction.
  The [three-source rate example](../../notes/scope-cse-copies_2026-12-12.md#a-later-path-reverses-the-cse1-choice)
  reproduces this difference by moving a single brace.
* A rotation ending at r7 can also come from an early **local**. The model
  requires a complete conflicting suffix of r4 through r7. It looks for a later
  high-register resident with lower references per live instruction than the
  last contender, overlapping every rotating global. `AGBCC_TRYLOCAL=P:H:FUNC`
  presents only that provisional occupancy to global allocation. A real
  eviction record naming the victim and all matching target bytes are required
  for an exact trial. Global priority multiplies density by floor(log2(refs)).
  Eviction compares plain density, so increasing priority can be a distraction.
* `AGBCC_INVERSE=1` records inlined argument bindings, actual weighted uses and
  definitions from flow.c after regmove, local-alloc quantity membership and
  instruction slots. `--against` pairs unambiguous owners by ROM address and
  operand, even when pseudo numbers changed between sources. A comparison can
  distinguish one more reference from the same references counted in a loop.

The evidence is in `build/scope/FUNC/inverse.json` beside the **draft** dumps.
An exact trial is a diagnostic hypothesis. Test the source change without any
knobs and check the complete unit with `tools/check.py`. For example, removing
Skeleton's axis macro made the speed look too low in global priority. Evaluating
the random-table base independently on each draw let the speed evict the first
base. Its priority actually decreased in the matching source.

### The workspace: new, land, rename

`new FUNC` finds where FUNC's C will live: an `INCLUDE_ASM` line in a unit,
or nowhere yet (a new single-function file in the subsystem directory). It writes `build/scope/work/FUNC.c`: the whole unit with
FUNC's `INCLUDE_ASM` replaced by a stub (signature from the first
declaration in the unit or its headers), plus `FUNC.base.c`, the unit as it
was. Outside a unit, the draft is a like twin's file (coverage >= 0.5) with
the twin renamed, or a stub. Every scope command run on the workspace file
defaults to FUNC, not the unit's last function. The unit suffix is cut at
FUNC's closing brace, so a variant in a 30-function unit compiles in ~38 ms.

`land FUNC` requires a match, and refuses one that adds register pins or
asm barriers to the compiled code (drafts don't count) unless given
`--allow-pins`; the refusal points at `pins` and docs/WORKER.md. It three-way merges the draft into the unit
(`git merge-file` against `FUNC.base.c`, so edits made to the unit since
`new` survive) or writes the new file and the hidden function's replacement
end. Then it adds or removes the concession marker, runs clang-format, and
checks every C function in the landed file (restoring everything on a
failure). With `--name` it renames, and with `--rom` it builds the ROM.
A function that matches already (a phase-3 depin: `land FUNC unit-copy.c`, a copy of its unit with
FUNC rewritten) lands back in the unit that defines it, replacing its current C; outside FUNC the copy
must equal the unit as it is now. Before 2026-11-01 such a rewrite went to a new src/fn file.
`--nonmatching` lands an unfinished draft for phase 1: the definition goes
under `#ifdef NONMATCHING` with its `// fuzzy:` line (check.py's figure,
which progress.py reads) and scope's shape distance, and `INCLUDE_ASM` stays
in the `#else`. A hidden function cannot land this way (it has no
`INCLUDE_ASM` to fall back on).

`rename FUNC NEW` writes or updates the functions.csv row and rewrites every
whole-word spelling of the old name, of `sub_ADDR` and of any `#define X
sub_ADDR` alias (the define is dropped) across `src/` and `include/`. It
refuses a name that is already in use. A hidden function can take a name:
disasm.py and split.py read it from the csv.

### ARM units

For `// COMPILER: agbcc_arm`, keep the compiler marker and the complete
translation unit in both drafts. The commands below select stock ARM GCC,
including both scheduler passes. ARM hard registers extend through 26.
The Thumb compiler, Thumb allocation rules and its overrides cannot be
used on these units.

```sh
P=build/venv/bin/python
S=tools/scope/scope.py
C=src/engine/iwram_code.c
F=AnimSprite_QueuePiecesArm
$P $S "$C" "$F" dump --list
$P $S "$C" "$F" dump sched --short --grep gObjTileCursor
$P $S "$C" "$F" dump --diff build/draft.c
$P $S "$C" "$F" dump --diff build/draft.c greg
$P $S "$C" "$F" why 1292
sh tools/scope/build_agbcc_arm.sh
$P $S build/draft.c "$F" preorder
```

`dump` and `why UID` use stock `-da -dp` without `-g`. UIDs belong to that
draft only. Diff counts compare canonical RTL streams. They include
renumbering effects and are independent of the final ROM byte distance.

ARM `preorder` checks the selected function's linked text and prints its
PRE expressions, buckets, reaching pseudos and allocation decisions.
For a two-register exchange, it requires two PRE insertions at real
differing ARM instructions, a global allocation tie, mutual conflicts,
and the same substitution at every differing word. Earlier functions
must still place this one at its measured address.

The optional build command above relinks a private diagnostic compiler
from the ARM objects in `build/tools/agbcc`. With the compiler installed,
`preorder` first checks unmodified assembly and PRE table parity. Then it
can reverse only those two visits to `pre_delete`, and independently test
the nearest table size predicted to reverse their order. A narrow class
of table-fed inline arguments also gets one in-memory stock C check.
The exit code still describes the original draft. Check the complete
unit with `tools/check.py --match-only` before landing. See
[the measured ARM example](../../notes/scope-arm-pre_2026-12-12.md).

### Speed (measured on an M-series Mac)

The target agreed for the tool: interactive questions well under a second,
and milliseconds per variant when a hypothesis has many variants.

| Stage | Time |
|---|---|
| agbcc, plain / with all 14 RTL dumps | 7 ms / 19 ms |
| agbcc fork-server child (declarations parsed once) | ~3 ms |
| preprocess (the driver's own cpp command, run directly; memoised per file mtime) | 9 ms (`cc -E`: 23 ms) |
| a draft's C after its `#include` block (fast path: cached include block, body passed through) | <1 ms |
| one search variant, a new file (fork server, `as`, Python placement, align) | ~12 ms (was 51 ms; ~120 ms before that) |
| one search variant, same file and a knob | ~10 ms |
| a diff with all dumps, through the resident server | 0.12 s (was 0.30 s; 0.7 s before that) |
| `probe` (25 variants) / `spill` (42 variants) | 0.36 s / 0.60 s (were 2.6 s / 4.9 s) |

How (2026-10-24):

* **Resident server** (`scope.py serve`, started automatically by the first
  call; `SCOPE_SERVER=0` opts out). It keeps the ROM, ELF symbols, inventory
  and capstone loaded, and forks one child per command, so commands from
  several workers run side by side. The client is the top of scope.py:
  stdlib only, it forwards argv, cwd and the `SCOPE_`/`AGBCC_`/`CSE_`
  environment and prints what comes back. The server restarts itself when
  scope, its compiler, or its fast-path implementation changes and exits after 30 idle minutes
  (`SCOPE_SERVE_IDLE`). Log: `build/scope/serve.log`.
* **Fork server** (`fast.py`, scope's own copy of the idea in
  tools/agbserve.py): the instrumented agbcc parses everything before FUNC's
  definition once and forks a child per variant with that variant's knobs.
  It gives bytes only (children share the parent's dump files), so `score()`
  uses it for every variant of `probe`, `pins` and `spill`, and the
  commands that read dumps or traces compile once the old way (`full=True`).
* **No ld, objcopy, readelf or objdump**: `fast.place` resolves the
  object's relocations (BL, ABS32, Thumb b/b<cond>) at FUNC's ROM address
  and reads its `$d`/`$t` mapping symbols; `fast.dwarf_lines` decodes the
  DWARF 2 line program. `SCOPE_LINK=1` runs the linker path.
* **Owned data**. For references into this unit's `.rodata` or `.data`,
  both paths use the section addresses in `symbols/c_rodata.csv`.
  `fast.place` applies ABS32 relocations in reachable data, including
  function tables, and checks the contents against the ROM. The dump
  compile retries without trimming if earlier functions could have
  contributed data. Use the original source path for multi-function
  units. A draft outside `src/` inherits the ranges of a unique
  `FUNC.c` owner only. See [the placement test](../../notes/scope-data_2026-12-12.md).
* **No cpp on a variant**: `fast_preprocess` caches cpp's output for a
  draft's `#include` block (keyed by its text and the headers' mtimes) and
  passes the C after it through with comments blanked, when that C has no
  directive, line splice, trigraph or name of a macro the headers define
  (anything else runs cpp). Checked token by token, with line numbers,
  against cpp on every unit in src/.
* **One server per unit, not per draft**: the fork-server prefix ends where
  the last header ends (the unit's own structs and inline helpers go with
  each request, up to 12 KB), and the main file's name in cpp's line
  markers is canonical. Before this, every variant that edited a helper, or
  was saved under another path, parsed all headers again; past 8 prefixes the
  servers were flushed. Set `SCOPE_PREFIX_SERVERS=1` to keep one compiler prefix
  resident per target in memory-limited parallel searches. The default is 8.
  The least recently used prefix is evicted when the cache is full.
* **Sharing a parsed prefix after an edit**. On Unix with descriptor
  passing, `prefix_pool.py` keeps up to four compilers for the resident
  service. An exact prefix, flags and compiler version can reuse an idle
  parser across independent commands. One client owns the request and
  response pipes until it confirms a clean return. A busy compiler costs
  another private startup. If a client disappears, its parser is discarded
  before the next use. After two minutes without requests the owner
  releases idle compilers. It exits with the service. Set
  `SCOPE_SHARE_PREFIX=0` for private parsers, or specify
  `SCOPE_PREFIX_SERVERS` for a private per-target limit. `SCOPE_REUSE=0`
  also opts out.
* **Byte-only replays** keep the debug line notes and UIDs when `-g` is
  requested, but skip writing DWARF sections once code generation is complete.
  Replays requesting a separate trace always run the compiler. Within one
  process identical assembly can reuse an object (up to 96 entries and 8
  MiB per target), then relocation runs with the current target, symbols
  and address. External includes and binary data bypass reuse. Scoring
  distinguishes data ranges even when the bytes are identical. Set
  `SCOPE_REUSE=0` to compare the original byte path. For short commands,
  `python -m tools.scope.scope` from the repository root saves parsing
  the CLI script on each invocation.
* **Overlap during `probe` and `pre`**. A run of independent decisions
  on a single draft uses `Fast.variants`. It sends one request to the
  existing compiler while the client assembles and scores the preceding
  result. There is only one unread reply per compiler. An interrupted
  iterator discards the outstanding server. Callers need the same source
  and flags for the whole batch and must exhaust or close the iterator.
  A change in debug mode begins a new batch. Set `SCOPE_PIPELINE=0`
  to turn off overlap. The score uses the ordinary alignment and branch
  checks, skipping the fuzzy percentage when the caller only needs counts.
  See [the throughput measurements](../../notes/scope-throughput_2026-12-12.md).
* **Reuse between commands** starts after preprocessing. A new command
  sees header edits, including a replacement with the same text length and
  mtime. `artifacts.py` fingerprints the exact cpp result, line markers,
  flags, compiler binary, environment knobs, implementation and selected
  group. A diagnostic hit restores the complete pass set, names, assembly
  and stderr, removing any stale dumps. A separate assembler check sees
  the final text after local branch targets and macros have been fixed up.
  Byte-only products include the assembler and `asm/macros.inc` identities.
  Every result still uses live symbols and recomputes placement, literal
  ranges and the ROM comparison. There is no saved match verdict.
* **Bypass** with `SCOPE_REUSE=0`. Custom compilers via `SCOPE_AGBCC`,
  `SCOPE_LINK=1`, separate DUMPPRI trace paths, and unknown compiler
  flags bypass the relevant persistent products. Missing entries, damaged
  checksums or a busy database cost a fresh compile. The local SQLite
  store in `build/scope/cache/products.sqlite3` targets 128 MiB of live
  data. Standard builds and independent stock verification do not read it.
* **Measure** with `SCOPE_STATS=1` for per-command counts, or run
  `build/venv/bin/python -m tools.scope.benchmark`. Its default pair edits
  the same file twice and restores the matching spelling. For your own
  cases pass `FUNC draft1.c draft2.c --commands diff probe` (files must
  still find their includes when copied under `build/scope`). Each row
  runs fresh CLI processes. `off` disables reuse, `first` enables it on
  that command for the first time, and `warm` repeats the command.
  Success requires the same status, report apart from the compile timer,
  pass dumps, assembly, object, diagnostic stderr and allocator records.
  Counts separate full compilations, trace compilations, byte-only forks
  and assembler runs. `new` counts new prefix parsers, and `shared` counts
  previously parsed prefixes reused by that process. Commands in the sequence
  can share products of earlier commands on the same draft.
* **Checked**: `scope.py fastcheck N` compiles N units both ways and compares
  each path's bytes with ld's (148/148 identical; the full report was
  identical on 40 drafts). Run it after changing fast.py or the patch.

What remains in a 0.12 s diff: the client's Python startup (~30 ms), cpp
on an edited file, agbcc with dumps, `as`, and reading the dumps for the
listing. A diff through the fork server would need per-request dump files
in the patch.

### Pass dumps (`dump`, 2026-12-06)

`dump PASS` prints FUNC's section of one `-da` dump (the compile scope already makes), so a
question like "which insns sit between the AND and the multiply when regmove runs" is one
command: `scope.py FILE.c FUNC dump regmove --short` lists every insn, label and loop note
with its C line and its REG_DEAD/REG_EQUAL notes. `dump --diff A.c B.c` compiles both and
walks the passes in order; pseudo numbers, labels and uids are renumbered by first
appearance, so the first pass it names is the first whose output really differs (two
spellings that expand alike first differ where a pass decided differently). Code:
`tools/scope/passdump.py`; test: `tests/test_scope_passdump.py`. It replaces the third
wrapper-macro pass's `build/w3/dump.py`.

### Loop counts in `hoist` (2026-12-06)

`hoist` now reads loop.c's own dump next to its trace and prints, for every loop of each loop
pass (also when nothing moves): the real insn count loop.c compares against, whether a call is
in the loop, the two thresholds that apply (invariant motion `26 x savings x lifetime >= N`, 13
with a call, minus 3 per hoist; strength reduction `lifetime x 30 x benefit >= N`, 15 with a
call), every movable with its verdict and numbers (`kept ... (26 x 1 x 1 < 27)`), each giv the
dump names as kept or reduced, and the reversal verdict (no counter; not reversible, with
check_dbra_loop's conditions; reversible but not reversed; reversed). In
StatusScreen_FadeAndExit this shows in one call what the third wrapper-macro pass measured by
hand: the inner loop is 27 insns, so `bank * 16` (insn 53) stays at `26 x 1 x 1 < 27`; at 26
insns it moves and the loop is strength-reduced and reversed. Code: `tools/scope/loopdump.py`;
test: `tests/test_scope_loopdump.py`.

### Regmove ties in `why` (2026-12-06)

For a tie regmove made (`Fixed operand ...`) or only considered (`Could fix` with no `Fixed`),
`why` now replays fixup_match_1's forward scan on regmove's input (the combine dump) and says
what it reached or what stopped it: the output's death (tie made, with the insns between), or a
code label, a jump, a `NOTE_INSN_LOOP_BEG`/`LOOP_END` note (any loop's start or end, including a
do-while(0)'s), a set of either register, a read of the output that is not its death, or a call.
On StatusScreen_FadeAndExit's `pa2_blue.c`: "regmove's tie of 43 (output) to 39 (color) (dying
input) at insn 87 (line 27) was made; its forward scan reached the output's death at insn 89
(line 28) with nothing between". With the wrapper macro, the scan stops at the loop-end note.
Code: `tools/scope/regmovescan.py`; test: `tests/test_scope_regmove_scan.py`.

### What-if search over natural shapes (`shapes`, 2026-12-06)

Once a knob has proved which decision blocks a match (`AGBCC_NOTIE=87`, `AGBCC_PRI=x:+N`), the
question is which ordinary C makes that decision. `shapes LINE [TARGET]` writes every rewrite of
the statement at LINE from a fixed catalog, compiles each and reports whether TARGET flipped and
how close the function gets (differing insns, then shape). The catalog only holds rewrites that
keep the C's meaning and read like C a person writes: swap a commutative operand pair, split
`x = a OP b` into `x = a; x OP= b` or join the reverse, compound vs plain assignment, the left
operand in its own block-local `t`, inline a temp read once, separate a reused variable into its
own (`x2`, until x's next plain assignment), declaration in the innermost block holding every use
or at the top, the enclosing loop as while/for/guarded do, the statement up or down past an
independent neighbor (dependences on locals, and memory: globals, `->`, `[]`, `*`, calls), and the
assigned local's type among u8/s8/u16/s16/u32/s32 (marked "check the range": the tool cannot prove
the values fit). No pins, barriers, empty or one-pass loops, volatile. Targets: `notie:A:B` (no
regmove tie of output A to input B), `pri:A>B` (A's global-alloc priority above B's), `reg:A:rN`,
`pre:N` (PRE replacement N gone).
A and B are C names or pseudo numbers; quote a `>` for the shell. Variants are kept in
`build/scope/work/FILE.shapeK-NAME.c` to stack by hand. Added by the grouping-loop pass (2026-12-06): `branches`
(the statement after an if/else copied into each arm that reaches it, and `branches=`, which assigns
the arm's value straight to the tail's left side; it matched NidhoggrDuelBurst_OnContact without its
grouping loop, flipping `pri:effectInput>otherInput`), `postinc` (`a[i]; ... i++;` folded to `a[i++]`
and back), and the target `pre:N` (holds when the variant makes fewer PRE replacements of the
expression of the as-written compile's replacement N, as `pre` numbers them; on NavMesh_FindRoute's
plain `i++` form, `pre:9` is flipped by `postinc`, 50/52 to 1/1). Code: `tools/scope/shapes.py`; test:
`tests/test_scope_shapes.py`. On `pa2_blue.c` line 27 with `notie:blue:color`, `u16`/`s16 blue`
flip the tie (still 3/1: another decision then differs) and nothing else does.

### Gaps (next work on the tool)

* **Largest-function run (2026-10-29), `080C9C04`**: an isolated private compiler
  experiment suppressing `REG_EQUIV(gRandomTable)` restores the target's `0x150`
  frame, shared `sp+0x14C` table slot, and RNG register roles together. The normal
  source still matches neither that decision nor the whole function. Mutable
  helper inputs, local table forms, shared pointer/union values, and helper
  input/result reuse retain the equivalence. Recovering the source value boundary
  is the concrete remaining gap; the diagnostic patch is not in the normal build.
  A separate audit traces unwanted whole-tail sharing to identical physical
  sequences and `jump2` cross-jumping. `explain_move2add` now treats an extra
  label as one possible cause, alongside different register allocation/history.
  The run also produced `tools/matchsearch` stack transport and explicit
  call-region obligations, with uncertainty retained
  ([evidence and continuation](../../notes/matching-search-scale_2026-10-29.md)).
* **From the first subsystem run (2026-10-25)**: 16 Codex workers' reports, grouped by how many
  hit each (reload/spill causes, PRE source expressions, repeated-block alignment, `why all`'s
  eight-hunk cap, fast-cache races, `-g` knob runs, `land` formatting the whole tree):
  [notes/subsystem-run_2026-10-25.md](../../notes/subsystem-run_2026-10-25.md).
  Done (2026-10-26):
  * Concurrent commands under one `SCOPE_RUN`: the assembler's `f.s`/`f.o`, the include-block
    `head.c` and the pickle caches are per process (writes are atomic renames), and a function's
    work directory is locked for the length of a command, so a second command on the same
    function waits instead of reading the first one's dumps. Fork-server directories are removed
    when their server closes.
  * Knobs compile without `-g` unless they name insn uids (`UID_KNOBS`: NOMOVE, GIV, NOGIV, NOTIE,
    CSE_WHY, CSE_NOFOLLOW_JUMP); 190 knob compiles over 40 drafts gave the same bytes both ways.
    When `-g` changes the function's code (Storage_RefreshConsumableSlots: the `-g` compile
    MATCHES, the build's is 13/13), uid-knob results are marked `[-g compile]` in the listing,
    `try` (mark `-g`, not a MATCH exit) and `probe` (scored against the `-g` count, with a note).
    The main listing's `-g` note says when the `-g` compile itself matches.
  * `pins` keeps a barrier that is the only definition of a variable read later (an output-only
    `"=r"(x)`; PlayerCue_UpdateRecoilSlide's `scratch`) and says so, instead of offering a
    removal that leaves C reading an unset value.
  * The `-g` compile runs with `-Wuninitialized` (same code on 150 units); scope prints agbcc's
    "might be used uninitialized" warnings for FUNC (Count_ApplyPendingDamage's `t1`).
    A pinned register variable gets no such warning (it is not a pseudo).
  * `campaign.py land` formats only the landed file (it ran `make format` over the tree).
  * `why all` analyzes up to `SCOPE_WHY_MAX` hunks (24; was a fixed 8) and takes a range of ROM
    addresses, offsets or C lines; the summary names the first hunk left out and the range that
    reaches it. Speed: the dump compile (`compile_draft_g`) now compiles FUNC with the unit cut
    after its body and earlier non-inline functions reduced to prototypes (`diagnostic_source`;
    `SCOPE_TRIM=0` compiles the whole unit). FUNC's code, dumps, names.txt records and lines were
    the same on 199 random units (global label numbers aside). The dump readers (`uid_lines`,
    `insn_list`, `pseudo_names`, `dump_func`, `born_passes`) are memoised on the dump files'
    stamps. Nidhoggr_ApplyPartDamage (4,000-line unit): 10.5 s -> 1.4 s; sub_08193874: over 120 s
    (the workers' "minutes") -> 3.3 s for 24 hunks.
  * Repeated blocks: `align` was difflib's greedy longest block on full instruction text, which in a
    function of repeated blocks anchors on the wrong copy, then paired whatever was left by position
    (`ldr r4, [r7, #0x24]` beside an unrelated `adds r0, r0, r1`). It is now an exact LCS (numpy,
    ~2 ms for 400 insns, 10 ms for 1,000) that pairs the most same-shape insns (low registers
    blanked) and, among those, the most identical ones; leftover insns pair only with the same
    operation and operand form (`sub sp, #0x1c` / `sub sp, #0x20`) and otherwise stay one-sided.
    Same-shape first rather than identical first: identical first gives the lowest count but pairs
    an insn with a coincidentally identical one of the next statement instead of its twin
    (PaletteFade_StartFromScript). Over 149 drafts the differing insns fell 3% against the old
    alignment; some functions count a few more (Storage_RefreshConsumableSlots 13+13 -> 15+15).
    `SCOPE_ALIGN=difflib` gives the old alignment; listings over 6M cells use it. `frame`'s
    slot votes and the order explainer read these rows.
  * PRE in C terms: `pre_records` reads gcse's own dump (expression table, insertions, copies,
    replacements); `pre` prints one block per expression (pseudos named, a literal-pool load named
    by cse's REG_EQUAL note: HealthRestoreEffect_StartParticleBurst's `FlickerParticle_UpdateMotion`),
    where gcse inserted its own computation (end of a block, fact 1), the C lines it replaced and
    each replacement's `AGBCC_NOPRE=k` score. `probe` describes NOPRE candidates the same way, and
    `why` on an insn gcse replaced or created names the PRE decision. `AGBCC_NOPRE` takes a list
    (`AGBCC_NOPRE=1,2` keeps both computations). Until 2026-11-01 the compiler read only the first
    number, so a hand-written list, and `pre` run under an `AGBCC_NOPRE=` knob, silently tested the
    first one alone; rebuild an older scope compiler with `tools/scope/build_agbcc.sh`. `pre` also
    says when a replacement moved a computation above a whole loop (fact 50).
  * `why all` scores each concrete what-if it suggests (`-> 312 ROM / 319 draft (no change: not
    this decision, or not alone)`); Hud_InitMenuGraphics's suggested CSE_NOCANON knobs did nothing, which
    the worker found by hand. Reload what-ifs are concrete now (below), so they are scored too.
  * Reload rotation (the most-hit gap): `why` on a reload register prints the spill set as the
    choice saw it and the concrete `AGBCC_SPILL=K:D` with the register the ROM's previous choice
    must have taken, or names what rules the ROM's register out (a live pseudo, another reload,
    pass-0 sharing, not a spill register: the "secondary scratch" case where 10:3 "did nothing"
    because D is mod the spill count). sub_081C6780's `15:D`, where 15:1 did nothing, now reads
    `15:2 ... previous choice took r0 or r4, not r2`. `spill` tries one shift per distinct
    register, differing choices first, counts like the listing and lists only this function's
    pins. Inheritance is logged (`I` records) and shown in `why` and `spill`.
  * `life` on a pseudo flow never sees (an alias cse or gcse removed) prints its sets, uses and
    last use after each pass up to the one that removed it, and what replaced it in each use. Such
    pseudos have no allocation record, so they are named from the C line of their first set, or as
    an inline helper's parameter (`p@FlagFour`, `mode@IsMode`).
  * `why all`'s summary lists causes first, then order differences of insns that occur once in the
    ROM listing, and counts (does not list) moves of insns that occur several times (`movs rN, #0`,
    stack stores), which can be paired with another copy; cse substitutions into one register are
    one line (Hud_InitMenuGraphics: eleven copies replaced by pseudo 63). why-all.json is in that order,
    with `unique_insn` on order items.

* Done: trace summarizer and pseudo names (`why`). On RepeatedPairAttack it
  reproduces in one call what took ~15 calls of raw trace reading.
* Done: order. `why all` compares each hunk with low registers blanked; an
  insn both sides have elsewhere is a move. It names the ROM's anchor, says
  whether expansion order or a pass set the draft's order, and for a constant
  follows it to the C use cse placed it at (e.g. a bitfield store's `and 0`
  mask) and the lines where the ROM's first use must be. Passes without an
  explainer say what the removed pseudo held and whether its set was folded.
  On sub_0808B264 this states in one call what took five variants by hand.
* Done: shape distance (register-blind insertions + deletions). `try` ranks by
  it; insn counts ranked the step that led to sub_0808B264's match as worse.
* The allocation explainer's "who held the register" scan is linear over
  the pseudo's insn span, not true liveness (`life` has the true liveness;
  use it there next).
* Done: a `vs OTHER.c` mode: allocation order, priorities and lives of named
  pseudos in two drafts side by side. Done by hand twice this session; it is
  the usual question after an edit fixes one thing and breaks another.
* Done: `why all`. It skips branches that only land elsewhere and says when an
  insn exists only in the final assembly or differs in shape, not registers.
* The `spill` result says which register the ROM's previous choice took, not
  which C adds or removes the reload choices in between: next is a search over
  that span's C (the values in high registers it lists, pins there) for the
  edit that changes the count by the needed amount.
* For gcse-born differences, automatically test bucket order with a few
  `AGBCC_GCSE_T` values (see below) and say whether order alone explains it.
* Done: `try` (whole-file variants or one knob each, through the fork server; sub_0801A6D0's 32
  historical drafts score in 1.3 s, a 13-value knob sweep in 0.23 s).
* Pointers from each decision to the agbcc source function that makes it.
* Global allocation in big functions (sub_080070D0, 564 bytes, landed
  NONMATCHING at shape 58): `why` names the register each pseudo lost, but
  which C change moves a whole allocation order is still a manual search.
  Next: a lever search that tries the known allocation levers (declaration
  order, hoisted pointers, block-scoped temporaries) and ranks them by shape.
* `tools/check.py` run under the venv python (scope re-execs into it) skips
  the per-draft fuzzy score; land calls it with the system `python3`.

* `frame` pairs ROM and draft stack slots by voting over aligned rows (the LCS alignment
  above, 2026-10-26); where whole blocks differ a slot can still pair with the wrong
  draft offset (sub_0821C8F8's quadrant objects). The ROM has no uids, so a better
  pairing needs the accesses' C objects on the draft side matched to the ROM's
  access pattern (which offsets each block reads), not row votes.
* `hoist` explains the draft side only. When the ROM keeps an invariant in the
  loop, the tool cannot tell which "stays" reason the original source used.
  The one-basic-block case (a table used in one block, where cse deletes a repeated
  set) now has a lever: the union initializer of fact 21. sub_081A0EA4 and the other
  register-pinned random-table loops are the next place to try it.

## agbcc facts established with scope

Each was read from the compiler source and confirmed on a live draft.

1. **gcse inserts at the end of a block, directly before the cc0 setter.**
   `insert_insn_end_bb` (gcse.c) puts a PRE insertion before the jump, and
   before the `cmp` that sets cc0 for it. So a gcse-made copy always lands
   after any C-written copy in the same block. Seen in
   Vanargand_UpdatePartGroundStrike (`adds r4, r1, #0` born in gcse, after the
   draft's explicit `enter = &p->enter`; the ROM has the opposite order).
2. **gcse never treats a constant as an expression.** `want_to_gcse_p`
   rejects REG, SUBREG, CONST_INT, CONST_DOUBLE, CALL. A struct offset that a
   Thumb add cannot encode is loaded into a fresh pseudo at each use
   (`(plus p (reg K))`), so two `p->field` accesses with a pool-loaded offset
   (e.g. 0x16F) are different expressions to gcse and are not shared; an
   offset built by `movs; lsls` (e.g. 0x160 = 0xB0 << 1) stays inline as
   `(plus p (const_int 352))` and is shared. combine folds the constant back
   only after gcse. This explains the `register u32 off asm("r2") = 0x168`
   pins across the Vanargand part family.
3. **PRE insertion order is expression index order**; PRE reaching registers
   are numbered in hash-bucket order, `hash % T` with
   `T = (insns at gcse / 2) | 1` (docs/BIG_FUNCTIONS.md, "PRE numbering").
   T depends on the size of the whole function before gcse, so a change
   anywhere can reorder PRE temporaries everywhere. `AGBCC_GCSE_T` forces T to
   test whether a residual is bucket order alone; it is a diagnostic, not a
   build setting (the ROM was built with the stock rule).
4. **cse makes the longest-lived register canonical.** `make_regs_eqv`
   (cse.c): a new pseudo becomes the class head if it lives past the current
   extended basic block and its last use is later than the head's. In
   Vanargand_UpdateRepeatedPairAttack the draft reuses the variable `result`
   as "zero" in four stores, so on the path through `if (p->pending)` cse ties
   the `p->timer` load to `result`, and `result` (last use cuid 303) wins over
   the load (182). Writing literal zeros instead removes that tie but makes
   things worse (5 hunks), so the ROM's `str r5` really stores `phase`.

5. **Byte stores into struct fields expand as a bitfield read-modify-write.**
   `p->phase = 1` (u8 member) becomes `t = *addr; t = (t & 0) | 1; *addr = t`
   at expand, even for `struct { u8 phase; }`; an array element store
   (`p[0xA2] = 1`) does not. combine reduces it to a plain `strb` later, but
   cse1/cse2 see `t & 0` as a known zero and enter a fresh register into the
   zero class at every such store. Expect u8 field stores to perturb which
   register cse uses for 0 nearby.
6. **cse's equivalence classes: order decides substitution.** `insert` keeps a
   class in cost order and puts a new member *before* existing members of
   equal cost (only strictly cheaper members precede it). `cse_insn` prunes
   the written source if it is already in the class, then takes the first
   valid member of the cheapest cost ("prefer items not in the hash table" only
   applies to sources not in the class). `record_jump_cond` on `x == C` calls
   `merge_equiv_classes(class(x), class(C))`, re-inserting C's members into
   x's class, so they land in front of x. A register merged at a jump almost
   never wins against registers already known equal to the constant.
7. **Canonicity is re-decided in cse2.** After cse1 substitutes a known-zero
   register for literal zeros further down, that register lives longer, so in
   cse2 `make_regs_eqv` can make it head over a variable cse1 kept. A fix that
   makes cse1 right can be undone by cse1's own substitutions elsewhere.

8. **Reload hands out spill registers round-robin, per function.**
   `reload()` resets `last_spill_reg` to -1 for each function; nothing
   carries over between functions. The spill list is every hard register
   reload uses anywhere in the function, ascending (e.g. r0 r1 r2 r3 r7).
   `allocate_reload_reg` (reload1.c) searches from the position after the
   previous choice, skips registers live there or taken by another reload of
   the same insn (a first pass prefers sharing a register already reloaded in
   this insn), and sets `last_spill_reg` to its pick. Inherited reloads (value
   already in a register) and reloads that reuse the insn's own output
   register make no choice. So the register a reload gets depends on the
   previous choice anywhere earlier in the function. The C-level nudges add
   or remove reloads before that point:
   * a value in a high register (r8-r10) used by a low-register insn: one
     reload per use;
   * a variable that gets no register (long-lived and low priority, e.g. a
     constant set before a loop and used in it): reload rematerializes the
     constant at each use, one choice each;
   * an integer address or a large offset written as a constant
     (`0x0203B400`, `RANDOM_TABLE_ADDR`): Thumb `add` cannot encode it, so
     reload loads it, one choice; the same address as a symbol
     (`gUnk_0203B400`) becomes its own pseudo at expand and needs none;
   * a `register asm` pin: removes the reload of that value.
   `AGBCC_SPILL=K:D` reproduces a shift; `scope spill` searches for one and
   lists the pins, high-register values and register-less values between the
   two choices.
9. **cse's extended blocks skip around blocks without labels.** With
   `-fcse-skip-blocks` (on at -O2), `cse_end_of_basic_block` treats a
   conditional branch over a block with no CODE_LABEL inside as AROUND, so
   knowledge from before the block (e.g. `result == 0` after
   `if (result) return;`) survives past it, into the switch cases. Paths hold
   at most 9 branches (`PATHLENGTH` 10). Each insn is looked at once per
   extended block containing it; the first look that substitutes rewrites the
   insn, so later looks see the substituted form. Unused labels are deleted
   before cse1, so an empty label or `do {} while (0)` does not stop a skip.

* **Solved: Vanargand_UpdateFacingPairAttack** (plain C, no pins). Depinning
  `RandomValue` left the table base in r1 (ROM r2) plus the same one-step
  rotation. One fact explains both: in the ROM the table address is a
  reload. Written as the integer `RANDOM_TABLE_ADDR` (as other matched files
  do), reload loads it as choice #10 -> r2, and `&p->pair`'s constant moves to
  #11 -> r0, as in the ROM.

10. **Constant registers get half priority.** `update_equiv_regs`
   (local-alloc.c) turns a REG_EQUAL note on the single set of a register
   into REG_EQUIV when the value is a constant (a symbol address or a number)
   and doubles that register's `REG_LIVE_LENGTH`; its comment says this is to
   lower its priority. Global priority is
   `floor_log2(refs) * refs / live * 10000`, so every pointer to a table, a
   constant mask or an address constant enters allocation at half the
   priority its uses suggest. cse gives such registers the REG_EQUAL note even
   through copies (a gcse copy of a symbol load, a local `table = gSym`, an
   inline parameter), so writing the pointer differently does not escape it.
11. **Register preferences spread along value chains.** `expand_preferences`
   (global.c) merges preferences across every insn where one pseudo dies and
   another is set (and they do not conflict). In
   Hresvelgr_SetCosineScaledVelocity the table copy's copy-preference for r3
   flows 97 -> address -> loaded value -> product, and at the last multiply
   into `speed`, which is allocated first and takes r3.
   **The REG_DEAD note order decides who receives it.** The loop walks an
   insn's notes in order and each dying value swaps preferences with the set
   value, so a value whose note comes after another's also receives what that
   one brought in. At `(set 84 (mult 82 48))` with notes `82, 48`, `speed`
   (48) gets the r3 that 82 brought; with notes `48, 82` it gets nothing.
   flow writes the notes in operand order (it walks operands last to first and
   prepends), so `radius * table` instead of `table * radius` reorders them;
   combine rewrites the notes of an insn it changes (`distribute_notes`), which
   is why the s16 variant (an extension folded into the multiply) had no leak.
   The source operand order survives to RTL here because neither operand is a
   constant (`expand_binop` only swaps a constant or a non-register first
   operand).
12. **A modulo or division hands its destination to the quotient.**
   `expand_divmod` (expmed.c) uses the assignment's destination as the
   quotient's register unless the destination appears in an operand or has
   another mode. `x = t % 512;` computes the quotient in `x`, then the
   remainder into `x` again; as a subexpression (`t - t / 512 * 512`, or a
   `%` inside a call's arguments) the quotient gets a fresh register. An
   inline helper also avoids it, but integration substitutes known constants
   into their uses (`subst_constants`, integrate.c), so the 511 rounding
   constant is no longer loaded into a register first: one RTL insn shorter,
   which changes the lives of everything live across it.
13. **Reload evicts and re-places pseudos.** When reload needs a register for
   its spills it evicts the pseudos global alloc put there and re-places
   them with `retry_global_alloc` -> `find_reg`. Pass 0 only reuses a
   register already in use that no conflicting pseudo prefers; pass 1 takes
   the first free register from r0 to r15 (Thumb has no `REG_ALLOC_ORDER`).
   The G record shows global alloc's choice and the dispositions show the
   final one; when they differ, the free register set at that point decides.
14. **`regs_may_share` only comes from loop.c**: an invariant moved out of a
   loop may share an allocno with the register it replaced. Outside loops
   every pseudo is its own allocno.
15. **Inline parameters are copied unless read-only.** `expand_inline_function`
   copies each argument into a new pseudo unless the parameter is `const`
   and the argument a register; the copies of `v`, `angle`, `radius` are what
   gives an inlined `polar(&actor->velocity, ...)` its late-born `radius`.
   (In the cosine twin, `const` changed nothing: the argument is a ternary's
   result, which is copied anyway.)

16. **Pass 0 of `find_reg` only reuses registers already in use.** With no
   preference of its own, a pseudo first looks at `regs_used_so_far` (the
   call-clobbered r0-r3, registers live in the RTL, local alloc's choices and
   everything global alloc gave out before it) minus its conflicts and minus
   `regs_someone_prefers` (preferences of conflicting pseudos allocated
   later). Only if that is empty does pass 1 take the lowest free register.
   So a pseudo's register depends on pseudos it does not conflict with: r5
   is reachable in pass 0 only after some earlier pseudo got r5. In the
   cosine twin, `actor` (r5 early) and `speed` (r5 later) never overlap; the
   ROM allocated `actor` first, the draft allocates `speed` first (1250 vs
   1153), finds {} in pass 0 and takes r3 in pass 1. The instrumented
   compiler's F record (one per `find_reg` call, in the AGBCC_DUMPPRI file)
   logs these sets; `why` explains from it.

17. **flow measures lives before combine.** The pass order is cse2, flow,
   combine, regmove, lreg: REG_LIVE_LENGTH and REG_BASIC_BLOCK come from the RTL
   as expand and cse left it. REG_N_SETS and REG_N_REFS do not: toplev.c calls
   recompute_reg_usage (flow.c) right before regclass and local-alloc, which
   recounts them from the RTL combine and regmove left, by loop depth, so a set
   or use that combine removes counts nowhere (the flow and lreg dumps' `used N
   times` differ). RTL that combine later folds away (a type
   conversion's extension whose result is known narrow, a copy combine
   merges) still lengthens every value live across it. That makes parameter
   and variable types a lever on allocation order that leaves the
   instructions unchanged: in the cosine twins an `s16` parameter added 6 insns
   to `speed`'s life and 2 to `actor`'s, which flipped their order.

18. **combine drops a redundant mask only for a register set once.**
   `nonzero_bits` of a pseudo is tracked only when it has a single set, so
   `angle = (a + b) & 255;` lets combine delete a later `angle & 255` (an
   inline's index), while `angle = a + b; angle &= 255;` keeps it. In
   Hresvelgr_GetTravelTarget the ROM masks twice, so the original used the
   second form.
19. **fold reassociates constants within one expression.**
   `(x << 6) + (y % 32 + 112)` is computed as `((x << 6) + 112) + y % 32`;
   a variable (`s32 offset = y % 32 + 112;`) is a boundary fold cannot see
   through. Keep statement order as the ROM's evaluation order when you split.

20. **Constant registers and a second set: order matters.** update_equiv_regs
   (local-alloc.c) walks the insns in order. At a set whose value is an
   invariant (REG_EQUAL constant) it accepts a multiply-set pseudo, turns
   the note into REG_EQUIV and doubles its live length on the spot (half
   priority, fact 10). A later set to a non-constant drops the equivalence
   (`no_equiv`) but does not undo the doubling; a non-constant set *first*
   marks the pseudo `const0_rtx` and the constant set is then refused before
   doubling. Checked on a two-line file: constant then `t = p + 9`, 7 -> 14
   insns; `t = p + 9` then the constant, 7 -> 7. In
   Hresvelgr_SetRandomTravelTarget `u32 t = (u32)gUnk_0203B400; ... t = base
   + offset; t &= 255;` matches with no pin although the constant set comes
   first: what reusing the variable bought there is the refs of both values
   on one pseudo (more refs, higher priority), not the end of the doubling.
   `why` reports which case applies (it checks the REG_EQUIV note after
   local-alloc) and asks for the non-constant set before the constant one.
   ContactActorPool_Start's worker showed the earlier version of this fact
   (and of `why`) wrong: `table` set twice, no REG_EQUIV note, life doubled.

21. **Loop-invariant motion (loop.c) and how to keep a set in the loop.** An invariant
   set moves when `threshold x savings x lifetime >= insns in the loop`. The threshold
   starts at 13 in a loop with a call (26 without) and drops by 3 after each hoist, and
   loop.c runs twice (rerun-loop-opt), starting again at 13. Being late in the first pass
   does not keep a long-lived invariant in: the second pass moves it. A set never moves
   if it is set in two blocks of the loop or again after a use (may_not_optimize), or if
   it follows a branch in the body (or is read before it) while its uses span blocks.
   EffectManager_SpawnParticles: the ROM loads the random table at the top of each pass
   and keeps it in r4 through seven draws. `table = gUnk_0203B400;` at the top, plus the
   same store again, dead, at the end of the body (past the join labels, where cse
   cannot prove it redundant), makes it may_not_optimize. Flow deletes the dead store,
   and the function matches with no pins. In one basic block cse deletes the repeat, and
   the lever does nothing. `probe` found it (`AGBCC_NOMOVE=271: MATCH`); `hoist` shows
   the arithmetic and the reasons. EffectManager_SpawnParticlesAt (the twin, whose table
   uses sit in one block of a multi-block body) matched with the same line on its first
   try. `hoist` now writes and scores that variant for every hoisted variable
   (`lever: ... MATCH`). It needs a C variable to re-set: when the hoisted value is an
   unnamed constant inside an inline, name it at the top of the body first.
   **One basic block: set it through a union.** A union initializer
   (`union RandomTableView table = {gRandomTable};`, ram.h) expands to a CLOBBER of the
   union's register and then the set (expr.c `store_constructor`); loop.c counts the
   clobber as a second set, so the value is may_not_optimize and stays in the loop, and
   nothing extra reaches the output. A struct does not do it: a constant struct
   initializer zeroes the register first, and the zero and the set are consecutive
   invariant sets that move together. SceneActorEffects_EmitRandomOffsets (pinned table,
   index and count) matched with no pins this way on the first try, and
   SceneActorRegistry_UpdateActors' SpawnContactParts loop got its table load back
   (`AGBCC_NOMOVE` on the table gives the same output). `hoist` writes and scores this
   variant too (`lever: set NAME through a one-member union`).
   **Equal constants add up.** combine_movables folds later sets of the same invariant
   into the first (same constant, same mode or the first wider, not used outside the
   loop), summing savings and lifetime. HealthRestoreEffect_StartParticleBurst's two
   `& 255` masks (cosine and sine) moved together at 26 x 2 x 2 >= 77; alone each scores
   26 < 77. A variable for the later mask, set before the loop and again before its use
   (`u32 byteMask = 255;` ... `byteMask = 255;` after the cosine's branch), is no
   movable at all: its in-loop set follows a branch, and its first appearance is
   outside the loop (reg_in_basic_block_p fails). The cosine's mask then scores alone,
   and both stay `movs r0, #0xff` as in the ROM. On the cosine side instead the
   variable's set comes before the branch, so it moves (25 / 21). Flow deletes the dead
   set before the loop. `hoist` marks a folded set `+ equal set insn U line L` and adds
   the first set's own score to the test (`26 x 2 x 2 >= 77; alone 26 x 1 x 1 < 77`).
22. **Stack slot order is pseudo order.** Reload gives each spilled pseudo a slot in
   pseudo-number order (alter_reg), at rising offsets; pseudos it evicts later come
   after. Pseudo numbers follow first appearance, so declaration order is a frame lever.
   `frame` prints the order the ROM needs.
23. **Small forms seen in EffectManager_SpawnParticles.** `if (x) f = 1; else f = 0;`
   gives the store-flag `(x | -x) >> 31`; `f = x != 0` branches. `p->s8 = v | -128`
   folds to a QImode constant; computing it in an `s32` temporary keeps it SImode, so
   reload's move2add reuses -128 for the next `adds r1, #0x7e`. A QImode subreg operand
   goes first in an AND, and a `(u8)` cast narrows it. For a mask-first `ands`, write
   `1 & a->flags`. A local pointer variable (`sprite = &p->sprite`) creates the
   DEST_REG giv that strength reduction steps; the same address written inline does not.
24. **A pointer used only in adds of sp-encodable offsets prefers STACK_REG.** Thumb's
   addsi3 has an `add rd, sp, #imm` alternative (multiples of 4 up to 1020), so regclass can
   price sp cheapest for a pseudo whose only uses are `p + 0x1E0` and `p + 0x5C`. STACK_REG is
   sp alone, so find_reg falls to the alternate class and a value that does not cross a call
   lands in ip (r12, call-clobbered, first free). `why all` now reports such a pseudo when the
   ROM never uses its high register ("class: ... prefers STACK_REG and sits in ip"). Fix in
   Slime_EmitDeathDebris: one `u8 *base` that is the actor and then, after `base += 0x5C`,
   the position, so the in-place add and the call arguments give it a low class.
25. **Zeros between a halfword AND and its store come from a bitfield store.** ROM
   signature: `ands rA, rB; movs rX, #0; [movs rY, #0;] strh rA, [..]`. Later byte and word
   zero stores reuse rX/rY, and the second zero often takes r4 and moves a pointer up one
   register. Typed zero locals cannot give two zeros: cse1's `make_regs_eqv` merges every
   pair (128 type and order variants tried). Clearing through a bitfield view does:
   `struct ChaseFlags40 *f = (void *)&x->flags; s32 mask = ~0x40; f->bits &= mask;`; its
   store expands with the zeros exactly there. A `u16 value : 16` view does the same for
   `++timer->value`. This depinned Vorn_UpdateApproachRange, Vorn_UpdatePursuitWait and
   Vorn_RestoreRouteMovement; about 110 functions show the signature, and a pinned one should
   try this first.
26. **A statement macro doubles the refs inside it.** flow adds the loop depth to REG_N_REFS
   per mention, and a `do { ... } while (0)` with a body emits loop notes, so every mention
   inside counts twice. Armor_UpdateAlignedAttackDecision's pins on dz (r5) and az (r2) were a
   priority swap (dz 12 refs/131 lost r5 to the mode bit's 10/76); one macro around the
   delta, grid rounding and magnitude statements gave dz 18 and az 8 refs and matched. `why`
   now names the narrowest line run that would flip such a swap ("a statement macro ...
   around lines A-B"). The macro must be one the original plausibly had, shared by several
   functions (the Armor twins' ARMOR_PLAYER_DELTAS); a wrapper used at one site, written
   only to double its statement's refs, is a priority knob and counts as a barrier
   (tools/statement_macros.py; progress, land and matchsearch count it). Its reload rotation was a separate fix: a tail that cross-jumping
   later merges still takes its reload choices first, so writing out the duplicated
   `p->decision = 1; ...; break;` tails the ROM merged set the rotation.
27. **A goto into a shared tail hides the tail's reload choices.** jump2 cross-jumps after
   reload, so the ROM's `b shared_tail` may come from a tail the original wrote out on that
   path: the copy makes its reload choices (constants, addresses) and only then is merged.
   A decompiled `goto` skips those choices and shifts the rotation for everything after it.
   Writing the tails out removed rotation barriers from sub_0818911C (the mode branch's
   fastMode/secondaryCooldown choices) and Armor_ApplySceneCommands (each case's own
   Trigger_ConsumePending). `why` on a rotation difference now lists the gotos before it.
   The other direction matters for allocation: a duplicate tail's refs count toward its
   pseudos' priority although jump2 deletes the code, so a source that shares the tail has
   fewer refs and the same instructions. `why`'s ref lever now says how many of the refs it
   lists sit in tails jump2 cross-jumps away, and on which lines (sub_080BF0E4: 4 of the
   actor's 97, in category 6's directional tail).
28. **The ref lever needs a macro the original shared.** A `do { ... } while (0)` that
   wraps one statement only to double its refs is a priority knob in disguise and counts as
   a barrier, like an empty one; a statement macro counts as ordinary C when there is
   evidence the original had it, usually several functions sharing it. sub_080A34BC (the
   spider recovery tick) needed its random table allocated before the 0x3FF mask (ip and
   sb): 3 refs each, the table's life longer, so the mask won (348 against 300). Reading the
   delay samples through `ParticleRandom_ReadSample`, whose `PARTICLE_RANDOM_READ_SAMPLE`
   eight matched functions share (include/engine/math/monster_particle_random.h), counts that read at
   depth 2: 4 refs, 800, and an exact match with no concession. `why`'s macro lever now
   lists each line that flips the order alone and the shared statement macros in include/
   (two or more src files, directly or through an inline of the same header), preferring
   ones that read through an index when the line does.

28. **`movs rA, #1; rsbs rA, rA, #0; adds rB, rA, #0` is -1 reloaded into a QImode pseudo.**
   movqi takes only constants 0..255, so reload puts -1 in a SImode spill register and copies
   it. A local s8/u8 is promoted to SImode (a direct -1, or #0xff), so the pseudo is the
   temporary store_field makes for `p->field = c ? 1 : -1;`. The same conditional stored
   through a cast pointer, `*(s8 *)(p + 0x1DA) = ...`, takes store_expr's COND_EXPR-into-MEM
   path and stores in each arm. Armor_InitPartStretch, Armor_BeginPartTravelToPlayer and
   Armor_RetractPartStretch matched or moved this way; `why all` now names the pattern.

29. **PRE numbers its field-address pseudos in hash-table order.** pre_delete (gcse.c) makes
   one reaching pseudo per replaced expression while it walks the expression table bucket by
   bucket, each chain in first-discovery (index) order, and reload gives the spilled ones
   slots in pseudo order (fact 22). For `(plus:SI (reg R) (const_int O))` the bucket is
   (13772 + R + O) % T, T = max(11, N // 2) | 1, N the real insns into gcse (u.i.addressof;
   copy propagation's SET table has N // 4 | 1). So these slots move with the insn count
   and the base pseudos' numbers, not with declarations. `preorder`, and `frame` when the
   slots are out of order, check the model against the draft's own table, list the slots
   out of (bucket, index) order, and search the table sizes and one renumbering cut (every
   base pseudo from one on moved by d) that give the ROM's order.
   Golem_ResumeBehaviorAfterDisplacement: a draft with N 1696, T 849 had 3 pairs out of
   order; no table size alone gave the order, a cut before `actor#7` of +35..+55 at T 851
   or +43..+57 at T 853 did. The match has N 1705, T 853, and its bases from `actor#7` on
   are 38 to 51 pseudos later (the Dog-style displacement helpers and the Golem_Drift
   inline). The search knows one cut; when none fits, the order needs two changes or a
   different expression index order.

30. **Identical case bodies that the ROM keeps apart each end in their own copy of the tail.**
   When a switch's cases share a `break` to one tail, jump2 cross-jumps identical case
   bodies together (sub_08022EA4's cases 3/4/5 call Path_SnapToRandomFarPoint alike).
   The ROM's separate copies, each ending `b tail`, came from cases that each wrote the tail
   and returned: jump2 merges those tails into one copy first, and the bodies before them
   stay apart. This replaced `asm("" : : "i"(N))` barriers in SceneActorState_SnapReactionPosition
   (`*(u16 *)(p + 0x354) = 64; return;` per case) and SceneActorState_SelectReactionPhase
   (an inline that stores the phase, called and returned from at each choice, which also kept
   its repeated `movs r0, #14; b tail` pairs apart).

31. **An inline helper folds field offsets: one insn each, where the body takes two.**
   expand_binop (optabs.c) forces a constant outside -255..255 into a register when
   expensive optimizations are on (`preserve_subexpressions_p`), so `p->field` at a large
   offset reaches gcse as `(set (reg c) (const_int K))` and `(plus (reg p) (reg c))`, and
   cse1 keeps them (the constant costs more than the register). In an inline copy,
   integrate.c's `try_constants` substitutes the known constant into the add,
   `(plus (reg p) (const_int K))`, and the load dies before gcse. The final code is the same,
   since reload splits the add again, but N falls by one per access moved into a helper,
   and N sets PRE's table size (fact 29). Golem_UpdateChargePursuit: the three identical
   turn-away blocks as `Golem_TurnAway(body)`, with a `Golem_SetBehavior(body, n)` commit,
   took N from 1902 to 1869 and T from 951 to 935. The ROM's slot order needed T 927..939,
   and the function matched; its stop blocks keep their own commit and `return` for the
   reason fact 30 gives. `preorder` now lists the body lines that load an offset when
   the order needs fewer insns. A `do { } while (0)` costs two insns into gcse (and is a
   barrier).
32. **Reload evicts by refs times the number of usable registers at or above it.**
   order_regs_for_reload (reload1.c) resets `hard_reg_n_uses[i]` at iteration i and
   then adds every live pseudo's REG_N_REFS to its own register's count, so register
   r ends with refs x (usable registers numbered r or higher: not fixed, not live as
   a hard register across the insn). In a Thumb body r0 counts 12, r1 11, r4 8, r5 7.
   A pseudo in a high-numbered register is cheaper to evict at equal refs.
   ChargedBurst_EmitSpark: at the x jitter's add (insn 178, `AGBCC_RTRACE=1`) reload
   needs two low registers. r3 is free, then r5 (the table, 4 refs: 28) beats r4 (the
   0x3FF mask, 4 refs: 32) and r1 (the position address, 3 refs: 33). With the table
   at 5 refs (35), reload takes r4 and rematerializes the mask instead. So a lever
   that removes the table's equivalence by giving its variable another set (fact 20,
   or a live CLOBBER) only works when the competitors' counts leave room for the
   extra ref. `frame` now names ROM slots that hold a pool constant (stored once,
   right after its `ldr rN, =C`), the draft pseudo whose REG_EQUIV keeps it out of
   memory, and the score with `AGBCC_NOEQUIV` on it.

33. **An and is tied to its first operand: write the constant first to keep it.** Thumb's
   `ands` is two-operand, and regmove ties the result to operand 1 of the `and` RTL. C's
   `x = v & K` (or `K & v`, which fold canonicalizes the same way) puts the value first, so
   the draft's `ands rValue, rConst` writes the value's register; the ROM's
   `ands rConst, rValue` keeps the constant's. `u32 m = K; m &= v; x = m;` makes the
   constant's pseudo operand 1 and the tie follows it, with no barrier. It replaced empty
   `asm("" : "+r"(m))` barriers in Hresvelgr_RefreshTarget (the facing masks 3 and 7), and
   pins in SceneActorTarget_TryBeginRouteReaction (`s32 bits = ~0x20; bits &= *flagsp;`, a negated constant through
   `rsbs`), and a pin and two barriers each in SceneActorAnimation_UpdateDirectionalCallback
   and UpdateEightDirectionCallback (the same facing masks in their setFacing helper). scope's default diff
   now prints the lever on each aligned `ands` pair whose tied operand differs (a constant
   in one, the value in the other), also when both read `ands r0, r1` with the registers'
   roles swapped (Vanargand_UpdatePartLeap's terrain mask); the opposite case asks for the
   value first. The same holds for `orrs` (the hint covers it too): VanargandHead_UpdatePeriodicEffectAction's hold
   flag matched as `u32 value = *flags; u32 mask = 4; mask |= value; *flags = mask;`. Reading
   the value first also matters there: with `mask = 4` declared before the load, the
   `movs` came ahead of the `ldrb` (the ROM loads first, then the constant).
34. **A struct halfword `|=` is a field insertion; through a `u16 *` it is not.**
   `s->f |= mask` on a `u16` struct member expands to 21 RTL insns: the ior, then a store
   as `(old & 0) | new` with a `(set (reg:HI) (const_int 0))`; through a pointer
   (`static inline void SetHalfFlags(u16 *flags, u32 input) { u32 mask = input; *flags |= mask; }`)
   it is 11. Both compile to the same code, but the insertion's zero and second ior reach
   flow and only combine deletes them, so they count toward every live length that spans
   them. In SceneActorTarget_TryStimulusRoute two such insns in the tail made `object`'s
   life 371 against `group`'s 345 (15 vs 14 refs), so group won sb; the helper form made
   it 369 and the function matched. The same function wanted its masks loaded first
   (`ldr r1, =0xFFFEBE3F` before the word load, `movs r0, #0x80; lsls` before the halfword
   load), which a mask that reaches the store as a helper parameter or a block-scoped
   `u32 mask` set before the call gives: `ClearFlags(&a->flags2CC, ~0x141C0)` and
   `{ u32 mask = 0x200; SetHalfFlags(&a->flags2D4, mask); }`. `life NAME` flags a
   halfword field insertion it counted ("deleted by combine").

35. **An argument that needs converting is computed before the others.** expand_call
   precomputes an argument whose value has to change type for its parameter, then loads the
   argument registers in order, so that argument's register is set first. In
   SceneActorReaction_SettleDisplacement the ROM sets `adds r3, r4, #0` (category) before
   `r0, r1, r2` for `SceneActorAttachment_ReplaceResponseSlot`; the draft's u32 prototype set it
   last. Declaring the parameters `u8` (the callee zero-extends all three) or casting the
   argument `(u8)category` matched it. scope prints "the ROM sets rN first" for such a call.

36. **A set then a clear of the same struct halfword: flow drops the first store, cse keeps its
   zeros.** `SetFlagComponent(f, 2); ClearFlagComponent(f, 0x17A9);` compiles to one
   `ldrh; orrs; ands; strh`, like the single-store form, but the first store's field insertion
   (fact 34) sets an HI and an SI zero pseudo before the ior. Flow deletes the dead first store;
   cse has already made later zero stores (a `u8` field through the HI zero's lowpart, halfword
   and word fields through the SI zero) use those pseudos, so they live on. SettleDisplacement's
   ROM has them as `movs r5, #0; mov sl, r5; movs r3, #0; mov r8, r3` between the `ldrh` and the
   `orrs`; a single `u16 value = set | f->value; ... f->value = result;` gives one pair after the
   and, and the u8 zero, used once, is moved next to its use by local-alloc. Zeros parked in high
   registers in the middle of a halfword update point here.

37. **u16 masks narrow to HImode, and `x & K` and `(x >> n) & K` get different constants.**
   c-typeck narrows `&` and `>>` on a u16 operand to HImode. expand_binop forces an expensive
   constant (any K in an and) into an HImode pseudo and widens the operation to SImode, because
   Thumb has no `andhi3`. In `(x >> n) & K` the HImode operand 0 is a SUBREG of the shift, so
   expand_binop swaps the operands and the and reads `(subreg:SI (reg:HI K))` directly. In
   `x & K`, x is a register (a promoted variable, or a load under `-fforce-mem`), so nothing
   swaps and the andsi3 expander copies the constant into an SImode pseudo. cse keeps the two
   modes in separate classes.

   In LinkPlayer_BlendPalette (08239848) the four shifted channels share the HImode 31 (r7),
   and the two unshifted reds share the SImode copy. Global alloc leaves the copy unallocated,
   so reload rematerializes it into each and's output (`movs r0, #0x1f; ands r0, r2`, the
   commutative swap). The draft that shifted a u32 (`packed = color << 16;
   g = (packed >> 21) & 31`) made g and b SImode. That merged them into the reds' constant, which
   then lived past every and, so regmove tied each and to a copy of the color. Reading each
   channel through the u16 (`(*source >> 5) & 31`) matched it, and its twin Player_BlendVisualPalette lost 13
   pins.

   Fact 33's constant-first lever needs a constant that dies at the and. When the draft's
   constant lives on (a later and reads it, or reload loads it there as a spilled pseudo),
   scope's hint names this fact instead.

   The same lever works the other way round, when the ROM copies the constant
   (`adds r0, r2, #0; ands r0, r1`, the 15 kept in r2 for a later test) and the draft ties the
   dying load. In TutorialOtenkoPalette_UpdateReverseFade, `u32 raw = *field; u32 mask = 15;
   (mask & raw)` gave cse a variable known to hold 15, which fold_rtx moves to operand 2; regmove
   then tied the and to the load in operand 1. Writing `(*field & 15) | 0xd0` and
   `(*(u8 *)field & 15) == 3` keeps the 15 an HImode pseudo read through a subreg in both ands;
   regmove ties neither operand, so reload copies the constant, and three pins went. `why`'s
   regmove lever says so.

38. **Exactly three local quantities in a block are not sorted by priority.** block_alloc
   (local-alloc.c) sorts two or three qtys by hand, but its `qty_compare (0, 1)` and
   `qty_compare (1, 2)` compare qty numbers (birth order), not the `qty_order` entries it
   exchanges. With three, only the orders 0-1-2, 0-2-1 and 2-1-0 are reachable: when qty 1
   outranks qty 0 the two swaps of 0 and 1 cancel, and the first-born value takes r0 ahead of
   a higher-priority one. Two qtys, or four and more (qsort), go by priority. In
   PlayerCue_UpdateFacingPose's branches the dir load, the `8 - dir` chain and the facing
   address were three qtys, so dir got r0 and the chain r1 (the ROM: chain r0); AGBCC_PRI on
   the chain does nothing, AGBCC_FORCE matches. Storing facing through a block-local pointer
   and flip through a plain field store left four qtys per branch and the function matched with
   no pin. `why` prints the order used and the order by priority for such a block.
   For strictly rising priorities, either adjacent tie puts the first quantity first.
   In SceneActorRegistry_UpdateActors with a direct gGameState read, quantities
   p99/p102/p103 start at 3000/10000/13333. The hand sort produces 2-1-0.
   Raising p99 to 10000 yields 0-2-1. Lowering p103 to 10000 yields 0-1-2.
   Both give the same exact code because the last two spans never intersect.
   `why` shows the adjacent ties. In this shared-register case `inverse` checks
   each, including the actual byte comparison and the non-strict thresholds.
   The same sort works the other way: in a block with two local qtys where the later-born one
   outranks the first, adding a third (lower-priority) local value makes the first-born allocate
   first. SceneActorBehavior_AccelerateTowardDescriptor's sine-table pointer took r0 once the
   table value was multiplied at the call (`Scale(table[i] * speed)`), leaving the load as its own
   temp; `why` notes the two-qty case too.

39. **Two natural walls against cross-jumping: a return, and a call that falls into a label.**
   jump2 (jump.c) tries each simple jump against the code that falls into its label first
   (one shared insn is enough), then against the other jumps to that label, the last one
   first; the first that shares at least two insns wins. A `return 0` in a tail is
   `r0 = 0; use r0; jump return_label`: the first try shares the `r0 = 0` with the
   function's last return, and the jump then targets a label put before that insn. When no
   label stood there, the new label's uid is past the jump chain table, so that tail is never
   cross-jumped again. And find_basic_blocks (flow.c) puts a `(use (const_int 0))` nop after
   a call that falls into a label (the last branch of an if/else chain or a switch, ahead of
   shared code); cross-jumping compares USE insns, so no tail whose call is followed by a jump
   can share that call. ScenePool_StateTrackAdaptive and _StateTrackFast matched with no pin
   once each Enter tail returned and the direction chain fell into one shared `return 0`:
   its last branch carries the nop, and the random paths jump to that return and merge into
   the direction>0 copy (the last jump to it), as in the ROM. The pinned twin had kept the
   tails apart with `asm volatile("")` and an operand asm. scope compiles with
   AGBCC_CROSS_TRACE on and prints, next to a difference, which tail jump2 cross-jumped into
   which, and for a tail the draft keeps whole where the ROM's is shorter, whether a nop
   blocked the first try.

40. **A loop that leaves through `break` can be reversed; one that leaves through `goto` is
   not. Under `-g`, a `break;` on its own line is not reversed either.** check_dbra_loop and
   loop_iterations (loop.c) need the conditional jump to be the insn just before
   NOTE_INSN_LOOP_END. expand_end_loop (stmt.c, the Cygnus "loop test" code) scans from the
   start label for exit tests (jumps to the loop's end label: a `break`, a `while` or `for`
   condition). It moves everything from the start label through the last one it finds to
   the bottom of the loop; block notes stay where they are. In
   `do { ...; if (col > 3) break; } while (1);`, jump1 then leaves the inverted test right
   before LOOP_END, so a counter that nothing else reads counts down (`subs #1; cmp #0; bge`).
   A `goto` to a label after the loop is not an exit test, so the loop is not rotated.
   jump1 threads the test back to the start, and the LOOP_CONT note stays between the test
   and LOOP_END. loop.c reports "No final conditional branch found" and the counter counts
   up (`adds #1; cmp #3; ble`). With `-g`, the line note of the `break;` statement follows
   the test, and on its own line it blocks the reversal the same way. `if (c) break;` on one
   line does not: emit_note drops the repeated line. All 10,094 matched units compile to the
   same `.text` with and without `-g` (35 of them assemble only with `-ffix-debug-line`), so
   among matched code `-g` changes only this pattern. A whole `-g` build still failed to
   assemble a few units with `asm/macros.inc:1: junk at end of line, first unrecognized
   character is '@'`. gas reads a .s in 32 KiB buffers, and when its first buffer ends at
   certain points inside a quoted string, it does not take the `@` that starts an
   `.include`d file (macros.inc's first-line comment) as a comment. `-g` output is big and
   full of .debug_info strings whose length depends on the checkout path (DW_AT_comp_dir),
   so which units failed changed with the path: sub_080332B0 assembles in one worktree and
   fails when the path is 44, 102, 158 or 217 characters longer. build_c now inlines
   asm/macros.inc (`build.inline_macros`), as scope already did, so no unit includes a file
   at its top. The project builds without `-g`.
   Changing that would make matches depend on line breaks, so loops leave through `goto`
   (accepted until phase 4). Storage_RefreshEquipmentSlots matched pin-free this way, and its
   twin Storage_RefreshConsumableSlots lost the two `asm("" : : "r"(row))` barriers that had
   stopped the reversal by giving the counter a use. Scope's note "-g changes agbcc's code
   ... the -g compile MATCHES" is the sign of this pattern.

41. **Setting a value again stops regmove's forward tie, so the and copies its other operand.**
   When `x = a & b` and `a` dies there, fixup_match_1 (regmove.c, forward pass) scans ahead
   to the insn where `x` dies and renames `x` to `a`. It stops when a later insn sets `x`
   again (`reg_set_p (dst, p)`). The backward pass then finds no insn setting `a` in the
   block. Its first operand that is still live afterwards (`copy_src`, here the 255 register,
   needed again for the second and) is copied into the result. In
   ProjectileEffect_CreateFromProfile the ROM has `movs r2, #0xff; adds r1, r2, #0; mov r3, sb;
   ands r1, r3` for the second group id. `id = (group & 255) | ((frame & 255) << 8)` ties the
   and to the dying group (`mov r2, sb; ands r2, r1`). `u32 id = group & 255;
   id |= (frame & 255) << 8;` matched. A `mask & group` operand order cannot do it, because
   cse puts the operand it knows is constant second (fold_rtx).

42. **A variable assigned in two branches is not local, so local-alloc does not tie into it.**
   local-alloc's combine_regs ties the dying input of `(set y (op x ...))` to `y` only when
   `y` is local to one block (`reg_qty[sreg] != -1`). With `s32 damage = profile->damage * 2;`
   in one branch and another `s32 damage = profile->damage;` in the other, each is local.
   The ldrh pseudo ties into the shift, and both take the argument's r2 (`ldrh r2; lsls r2,
   r2, #1`). The ROM's `ldrh r0, [r6, #6]; lsls r2, r0, #1` comes from one `s32 damage;`
   declared before the `if` and assigned in both branches. That pseudo lives in two blocks,
   so global alloc gets it (r2 through the copy), and the load takes the lowest free
   register. This also moved ProjectileEffect_CreateFromProfile's case-2 offset from r4 to r3.

43. **A constant variable is reloaded from its reload register; a 16-bit literal from its
   home.** A pseudo set once to a constant gets a REG_EQUIV note, and reload replaces every
   use of it by the constant (find_reloads), even when global alloc gave it a register.
   When that register is high (`movs r3, #0x3f; mov sl, r3`), an and right after the set
   needs a low register, and find_equiv_reg (reload.c) finds the reload insn that put 63 in
   r3, so the draft's `ands r0, r3` copies nothing. The ROM's `mov r2, sl; ands r0, r2`
   came from a constant made in another mode: a `& 63` narrowed by a 16-bit store or
   bitfield is an HImode and, its literal becomes an HImode pseudo that cse shares among the
   ands, and find_equiv_reg rejects the SImode copy of an HImode set, so each use reloads sl
   afresh. NidhoggrDuelMinion_UpdateDying matched once its `u32 xzMask = 63` became
   literal `& 63`s, each store narrowed (`(u16)(... & 63)` for the u32 temporaries); the
   127 masks stayed in the `u16 mask` helper. `why` names this inheritance when a reload
   register the draft reused held an operand's REG_EQUIV constant.

44. **A two-case switch is a linear chain; a third case label next to `default` gives the
   tree.** balance_case_nodes (stmt.c) splits the sorted case list only when it has more than
   two nodes. With cases 0 and K, emit_case_nodes tests them in order (`cmp 0; beq; cmp K;
   beq`). The ROM's `cmp K; beq LK; cmp K; bgt default; cmp 0; bne default` is a three-node
   list split at K, with the third node above K. When that node's label is the default code,
   its own test folds into the `bgt`. sub_081C0CE4 matched with `case 0: ... case 1: ...
   case 2: default: ...` and `case 0: ... case 4: ... case 5: default: ...`. Casting the index
   to an enum type (no cost table) does not change a two-node list.

45. **Loops that share one counter in the ROM share one variable in the C.** Each inlined copy
   of a helper gets its own counter pseudo. A counter first set to a constant has its
   priority doubled (update_equiv_regs), so a short loop's counter is allocated early and
   takes the lowest free register. One function-level `i` used by every loop lives across
   all of them and lands in a callee-saved register, the same one in each loop.
   StrikeTrap_UpdateAll's two idle resets and its slot loop all count in r6. Writing
   the resets out with the function's `i`, instead of calling a `resetIdle` helper twice,
   matched it. The pin-free helper version gave i r2 and pushed manager from r7 to r6.
   Related: a loop over `&manager->slots[i]` gets its pointers from loop.c (givs, created
   after gcse). Explicit `p = manager->slots` initialisations exist before gcse, and PRE
   hoists them into the reset paths.

46. **Reload keeps what a register holds across a conditional branch, but not across a
   label.** reload_as_needed forgets its inheritance only at a CODE_LABEL. Tests chained by
   `goto no` or `||` fall through from one `bne` to the next test with no label between, so
   reload builds the next field offset from the last one (`adds r2, #0x76`, `subs r3, #0x28`)
   where the ROM loads it fresh (`ldr r2, =0x472`). Each `if (x) return 0;`, or each arm of an
   else-if chain, starts the next test at the label of the skipped arm; jump2 deletes the label
   after reload, so the layout is the same. TetherActor_CanStartInteraction lost three `r2`
   clobbers this way. TetherActor_SelectInteractionState (`!enabled || statusFlags`) lost one by
   testing the two fields in separate ifs that both set state 0 (cross-jumped into one call).
47. **When the ROM copies a loaded field into a second register, the C reads the field again.**
   A pinned draft that loads `*frame` into one variable and uses it in each test and update
   (`current = *frame; if (current <= 27) ...; phase = current - 28;`) fights the ROM's
   `ldrh r0, [r4]` / `adds r6, r0, #0`. Plain `actor->stateFrame` in every test and in the
   arithmetic matches: cse turns the second read into a copy of the first load, and the copy
   is the ROM's second register. The same goes for `++actor->stateFrame <= 5` followed by
   `actor->stateFrame == 1`, which gives the ROM's repeated `lsls`/`lsrs` zero-extends of the
   incremented register. Matched this way: TetherActor_SetEntry (`base + actor->kind` in each
   arm), UpdateInteractionCooldown, UpdateSecondaryLock, UpdateDisplayDeparture,
   UpdateDisplayReturn, UpdateDescendingState, UpdateRapidDescendingState. A related case: a
   pinned `table` local for `gSineTable[...]` swaps r2/r3 with the angle. Indexing the
   global directly, with only the angle in a local, matched UpdateKindNineRecoil and both
   UpdateDirectedMovement functions.

48. **A pointer assembled from its two halves has no equivalence, so when it spills it gets a
   stack slot.** The ROM's `ldr rN, =0x203B400; str rN, [sp, #K]`, read back only from
   `[sp, #K]`, is a spilled pseudo that reload could not rematerialize. update_equiv_regs
   (local-alloc.c) makes a REG_EQUIV only from a REG_EQUAL note or a memory source, and cse1
   puts `REG_EQUAL (symbol_ref)` on every plain `table = gRandomTable` set (fact 21's union
   initializer included). A local `union { const u16 *table; u16 halves[2]; }` avoids the
   note: store the halves separately (`source.halves[0] = (u16)RANDOM_TABLE_ADDR;
   source.halves[1] = RANDOM_TABLE_ADDR >> 16;`) and read the pointer through an inline that
   takes `&source` (`return source->table;`). purge_addressof makes the union an SImode pseudo
   and the half stores bit-field insertions. cse cannot fold those, and combine folds them into
   the constant without adding a note. Write the halves directly: storing them through a
   pointer helper keeps the union in memory (the offset-2 store keeps the pointer pseudo), and
   so does `source.table` with the address never taken (u6 in ChargedBurst: 54 / 62). Matched
   this way: VanargandHead_UpdateShakingDeparture (081EEECC), ChargedBurst_EmitSpark
   (082335F0, with fact 49) and HealthRestoreEffect_StartParticleBurst (08234868, where this
   was the only difference). `frame` suggests it when it finds the pattern. It names instead a
   copy of the equivalent pseudo that has no equivalence of its own (an inline's parameter):
   in 080BF0E4 the ROM's slot is that copy's, evicted by reload with the constant
   rematerialized into it, so the slot follows from register pressure. There the union adds a
   second slot. Its first half store reads the uninitialized union, and when combine folds
   that read away, distribute_notes finds no earlier use before the turn's label and leaves
   a `(use (reg))` there, which keeps the union live from the function's entry.

49. **A pointer sum keeps the C's operand order, and the order decides local-alloc's tie.**
   `&table[index]` and `table + index` expand to `(plus table (index*2))`: c-typeck puts the
   pointer first, and expand_binop swaps commutative operands only when the first is a
   constant, or a non-register while the second is a register. At -O2, flag_force_mem loads a
   memory operand into a register before that test, so a `source->table` read does not swap
   either. Integer arithmetic keeps the written order: `(const u16 *)(index * sizeof(*table) +
   (u32)table)` gives `(plus (index*2) table)`. When both operands die at the add,
   local-alloc's combine_regs ties the sum to the first. In ChargedBurst_EmitSpark,
   pointer-first tied the z sample address to the table. That made the table's register,
   r6, just too dense (6 refs over 58 insns, 0.103) for p (11 over 108, 0.102) to take it over
   in global.c's find_reg, which hands a pseudo that finds no free register the highest local
   register used more sparsely than itself (`local_reg_n_refs / local_reg_live_length`). So p
   took r5 (63 / 59). Index first, the sum ties to the shifted index, the table sits alone in
   r6 at 4 refs over 50, and p evicts it there, as in the ROM. The sign in a listing is the ROM's `adds rD, rD, rT`
   for a sample address where the draft has `adds rD, rT, rD`. An array read used directly as
   a memory operand (`samples_[index_]`) is index first already (expand_expr's EXPAND_SUM
   path puts a multiplication first).
50. **gcse moves a computation that follows an inner loop to before that loop.** agbcc's PRE
   uses the old block-based lazy code motion (lcm.c: EARLY, DELAY, LATE, ISOLATED). DELAY is
   a minimal fixpoint (DELAYOUT starts at zero), so the delay of an insertion stops at every
   loop header. An `x += c` after an inner loop that does not set x is anticipatable before
   the loop. Unless the original computation is "isolated", gcse computes it into a new
   pseudo at the end of the block before the loop and turns the original into a copy. Spilled,
   that pseudo takes another stack slot. In Shop_PopulateConsumableGrid's goto draft,
   `saveByteOffset += 8` and `slotBase += 4` at the end of each row moved above the column
   loop (frame 0x1c for 0x18): 67 differing, 37 with `AGBCC_NOPRE=2`, 25 with both kept
   (`AGBCC_NOPRE=1,2`). The computation stays after the loop when:
   * c is not an add immediate. The constant is loaded into a register first, so the add is
     not anticipatable at its block's start: `rowBytes += 0x180` in both inventory grids.
   * the same expression is computed again on every later path, so the original computation
     is isolated. The item grid's first-section `++row` stays because the second section
     computes `row + 1` again. A second-section `row++` with nothing after it moves (the item
     grid as `for (...; row++)`: 43 / 47, against a match with an explicit `nextRow = row + 1`
     that the ROM computes earlier in the block than gcse would).
   * x is set inside the inner loop (on any path), or in the block that ends just before its
     header. Checked on sub_081384A0's bubble sort: the outer `i++` stays after the inner
     loop with `i = i + index - index;` in the swap branch. cse1 does not fold `(a + b) - b`,
     so gcse sees a set of i, and combine folds it to nothing. A kill one block earlier (an
     `if` before the inner loop's top test) only moves the insertion down to that block. A
     copy kill (`i = pass;` at the top, `pass = i + 1;` at the end) also stops PRE, but
     leaves two pseudos: global.c ties copies only through hard-register preferences, so
     the short-lived one takes r0 instead of sharing the counter's r8 (`AGBCC_FORCE=pass:8`
     matches). `(i + j) - j` with the loop counter j leaves code; the loaded `index` folds.
   `pre` flags each such move ("moved above a loop").
   The same insertion serves two paths when both arms of an if compute an expression:
   EffectGroup_Spawn's kind == 2 arm and its else arm each loop over `group->parts[i].flags`,
   so `group + 0x1c` is anticipatable above the if and PRE computed it once before the spawn
   loop (an asm barrier on `group` in one arm had kept the arms apart; `AGBCC_NOPRE=1,2`
   matches). `parts = group->parts; parts[i].flags` in one arm makes the two expressions
   different and matched without the barrier. `why` on such an insertion names the shared
   replacements and this lever.
51. **A 0/1 flag survives only when its test reads a different REG from its sets.** For
   `if (c) x = 1; else x = 0; if (x) ...` jump.c (the cc0 branch of jump_optimize, in both jump
   passes) redirects a simple jump whose previous insn sets a register to a constant past a
   following `tst` of the same register rtx, to wherever that constant sends it; cse's path
   following then removes the fall-through test too, and the listing loses `movs rX, #1; b;
   movs rX, #0; cmp rX, #0`. The test must be a pointer-equal REG, so a copy at the join is no
   cure: combine folds it back, and after reload a pseudo's hard REG is still its own rtx. A
   predicate inline returning u8 (`static inline u8 IsX(...) { if (c) return 1; return 0; }`,
   used as `if (IsX(...))`) keeps the ROM's blocks: the caller tests a QImode subreg, which
   combine reduces with nonzero_bits but which after reload is a fresh `(reg:QI)`, so neither
   pass sees the same register. A wider return (u32, s32) threads like the plain variable.
   SceneActorMovement_UpdateHeight has two such flags (category in a set, and a status bit),
   both formerly kept by empty asm barriers.
52. **A value that both arms of an if compute can be gcse's copy, not a variable.** When the
   ROM keeps one register for an address from an if/else to a later use, and one arm ends in
   `adds rX, rY, #0` while the other computes it into rX directly, the original likely wrote
   the address in each arm (in that arm's own variable) and again at the use. gcse's PRE sees
   it available on both paths and makes a new pseudo, copied in each arm; it is ranked with its
   own refs and life. One C variable assigned in both arms is a single pseudo with every mention
   and the whole life, and can rank below a rival: MuspellHead_UpdateState's collider
   pointer (6 refs over 53 insns, against dp's 2941) needed a pin until the arms took
   `&p->col` separately and the damage-number call named `&p->col` again. `why` prints this
   lever for a pseudo with two or more sets, one a register copy.
   Two related levers from the same run: in Player_SelectNearestMotionTarget, a dead
   `ands rX, rFlags` before shared code was what remained of `if (flags & 16) A else A'`
   whose arms jump2 cross-jumped; giving the arms back (each re-reading `&entry->body->pos`)
   also made the pointer arrive through a join, so cse stopped folding its first load into
   `body + 12`. Writing `distance = square; best = entry;` in both the flag-set branch and
   the on-screen branch (jump2 shares the tails) gave square the refs a barrier had supplied.

53. **`ldr r0; adds r1, r0, #0; adds r0, #1` is a post-increment of a temp that outlives the
   copy.** The ROM loads a counter, keeps the old value in another register and increments the
   loaded one in place. Two passes stand in the way. cse makes the copy's destination the class
   head when its last use is later than the loaded temp's (make_regs_eqv), so `t + 1` reads
   `matrix`; `why` names that takeover and its lever. Then regmove's optimize_reg_copy_1
   (which does not log) sees `matrix = t` with t dying at the add and no label, jump or set
   between, and rewrites the add to read `matrix` too. SpriteOam_QueueProjectedSprites and its
   two siblings needed `tmp = *count; matrix = tmp++; *count = tmp;` with `tmp` a loop temp
   reused later for the halved depth: the later use keeps tmp the head, the in-place `tmp++`
   is a set between the copy and the death, which stops optimize_reg_copy_1. `why` now finds
   the coalesced copy from the dumps and prints this lever. The same functions' r4/r5 swap
   (attr 42 refs over 154 against p's 62 over 280) went away by writing the skip test's tail
   out as `p = p->next; continue;`: jump2 merges it into the loop's tail, and p gets 66 refs.

54. **A constant the ROM copies before a byte or comes from a `u8` local.** In
   `movs r1, #1; ldrb r2, [r3]; adds r0, r1, #0; orrs r0, r2; strb r0, [r3]; ... orrs r1, r0`
   the 1 stays in r1 for a second or, and the first or copies it instead of tying to the dying
   load. `p->flags |= 1` gives `ldrb r0; movs r1, #1; orrs r0, r1`: the load ties into the result.
   A `u32 one` does no better, because c-typeck's convert_to_integer narrows `(u8)(one | f)` to
   `(u8)one | f`, the `(u8)one` goes through a QImode pseudo, and cse turns that into the constant.
   `u8 one = 1;` is a promoted variable (PROMOTE_MODE makes it an SImode register whose QImode
   reads are `SUBREG_PROMOTED_VAR_P`). widen_operand (optabs.c) widens such an operand by returning
   the SImode register itself, so the widened QImode or reads `one` directly, and cse leaves the
   register alone. The byte load is a subreg there, which regmove does not tie, so the or copies
   `one` (fact 41's backward pass) and the second or ties into it. With the callback stored through
   a local in between (`void (*fn)(void *, void *) = F; q->fn = fn;`, whose literal then loads
   first), TutorialOtenko_TryInteraction matched as `u8 one = 1; p->flags |= one; ...; q->flags |= one;`,
   and so did seven more 0xf5a state changes in src/ui/title/tutorial_otenko.c whose
   `register s32 mask asm("r0") = 1` flag pins went. The original's inline had the same spelling.
   `why` on such a tie prints this lever when the op's other operand is a small constant that is read
   again later. A related form: `lsls #24; ands #0x07000000; lsrs #24` is a masked u8 local,
   `u8 d = value; d &= 7;` (TutorialOtenko_SetFacingAndIdle, where a pin on the shifted value went).

55. **cse does not merge a field address computed in an inline with the same address in the body.**
   The body reaches gcse with `(plus (reg p) (reg K))` for a large offset, but integrate.c folds the
   constant in an inline copy (fact 31), giving `(plus (reg p) (const_int K))`. cse does not
   treat the two as one value, so a field read in the body and written in an inline helper (or
   the reverse) computes `p + K` twice, as the ROM may show (`ldr r1, =0xF5A; adds r0, r4, r1`, then
   later `ldr r0, =0xF5A; adds r2, r4, r0`). Written out in the body, the second use reads the
   first address, which stays live in a low register between them, so reload takes another spill
   register and later literal reloads rotate (TutorialOtenko_UpdateIdleWait: r3 joined the spill set, 24
   insns). `p->savedPhase = p->phase; Actor_SetPhase(p, 5);` matched. The same inline also
   reorders global allocation: in TutorialOtenko_BeginScriptedAnimationPhaseNine the body's address pseudo
   (7 refs over 26 insns) outranked the controller g for r4, and with `Actor_SetState(g, 3, 9)` it
   did not.

56. **A call's result in r8 while r6/r7 are free means it was global: an inline's parameter copy
   can make the other pointer local.** local-alloc (one basic block, one death) runs before
   global-alloc and gives its qtys the first call-saved registers (r4, r5, r6, then r8; r7 comes
   last). In sub_0801A218 the ROM keeps ScriptProc_Start's result in r8 across three calls and the
   panel pointer `&m->panel` in r6, which it also uses for the frame and flip stores after them.
   Written as one variable `s` the pointer spans blocks and is global, so the local result took
   r6 first (`vs` shows `res  local pri 588 -> r6`), and only a pin on s fixed it. Moving the
   playback into `static inline void SelectionMenu_StepPanel(s, st)` called as
   `Sprite_Init(&m->panel, ...); SelectionMenu_StepPanel(&m->panel, &a);` matched without pins:
   cse reuses the first `&m->panel` for the argument, so that pseudo dies at the parameter copy
   inside the first block and becomes local. It outranks the result (more refs), takes r6, the
   result gets r8, and the global parameter pseudo is tied to r6 through the copy. When `vs`
   shows a value `local` in the draft where the ROM gives it a high register, look for a pointer
   that should die at an inline's parameter copy.

57. **A test whose result is never used is an if whose two identical arms jump2 merged.** The ROM
   of SpriteEffectController_FadeAndDestroy computes `ldrh r1, [r7]; movs r0, #8; ands r0, r1`
   and then overwrites r0 with `ldr r0, [r6]` (the drawable). flow deletes dead sets, so the and
   was live when flow ran: it fed a branch. jump2 runs after reload and flow, cross-jumps two
   identical arms into one, deletes the branch and its compare, and nothing deletes the and.
   `if (*flags & 8) blink = (struct SpriteEffectSequenceDrawable *)c->drawable; else blink =
   (struct SpriteEffectTileDrawable *)c->drawable;` matched, replacing an `asm volatile` that
   kept the test alive. When the ROM tests a value it never uses, write an if whose arms differ
   only in type.

58. **A store through a pointer local stays `[rN]` only after a join; the arms that feed it need
   two statements.** cse prefers `(plus p K)` to a register as an address (ARM's ADDRESS_COST
   rates PLUS cheaper than REG), so `*angle = ...` with `u8 *angle = &p->angle` becomes
   `strb r0, [r5, #2]` wherever cse's path from the definition reaches it. The three homing
   drifts store `[r6]`, and both arms of the turn cross-jump into one store, so the original stored
   once after the clamp's if/else, in a block whose label has two predecessors, where cse starts
   with an empty table. `u32 next; if (...) next = p->angle + d; else next = p->angle + 4;` is
   turned by jump.c into `next = p->angle + 4; if (...) next = p->angle + d;` (the
   conditional-move rewrite of a single set in each arm, born "jump" in scope). A `u8 next`
   blocks that but adds `lsls/lsrs #24`. `next -= d` after `next = p->angle` keeps a copy. What
   matched in EffectParticle_UpdateDriftAroundActor, DriftBeforeHoming and Dissipating (8 + 5 + 1
   pins out) was `if (|d| <= 4) { next = p->angle; next += d; } else next = p->angle + 4;
   *angle = next;`. A two-insn arm is not a single set, so jump.c leaves the if alone, and combine
   folds the copy inside its block.
59. **Reload's spill choices come before jump2's cross-jumping, so a merged tail still counts.**
   Reload hands out spill registers round-robin (fact 8) and jump2 cross-jumps identical tails
   only afterwards. A tail the C writes in two branches leaves one copy in the ROM, but reload
   made the first copy's choices too. In Shop_HandlePageKeys the ROM's R branch takes r2
   for `ldr =0x1AB0` where one shared tail after both branches gives r0 (`spill`: one choice
   missing between the L branch and the R branch). `return SceneInventory_TurnPage(panel);` at
   the end of each branch, a static inline for the sound, the 0x40 flag and the catalog update,
   matched: the first copy's `ldr =0x1AA4` is the missing choice, and jump2 merges the copies
   into the ROM's one tail. Written out twice in the body, the first copy reused the first
   test's flag address (cse follows the fall-through path), so the copies differed and did not
   merge; the inline's address is its own (fact 55). When `spill` reports a missing choice and
   the ROM has a tail that several branches jump to, try the tail in each branch.

60. **A store through a field keeps a loaded global pointer; a store through a pointer drops it.**
   cse forgets the memory a store may alias (cse.c `invalidate`, alias.c `true_dependence`), and
   alias.c's `fixed_scalar_and_varying_struct_p` rules out an in-struct MEM at a varying address
   (`gGameState->unk7B0 += value`, `/s` in the dumps) against a scalar at a fixed address (the
   `gGameState` load, `/f`). So the next `gGameState->...` reuses the pointer and the stored value.
   A store through a pointer (`s16 *funds = &gGameState->unk7B0; *funds += value;`) has neither
   flag and may alias the global, so the next access loads gGameState and the field again. The ROM
   of Shop_TickSaleTransition loads gGameState again for its 9999 clamp, which the pinned
   version forced with a volatile read. Two more things decided its registers. The update is
   written out in each case: in an inline helper, try_constants folds 0x7B0 into both adds
   (fact 31), no pseudo holds it, and gGameState took r2 and value r3. And `funds` is declared per
   case, so local-alloc ties it to the loaded pointer (r1); the constant's pseudo then takes r2,
   gGameState r3, and value moves to r5. `spellings.sp_store_via_ptr` makes the edit at one site
   or at all of them; fix.py tries it for cse reuse and allocation differences.

61. **Byte stores share the first zero, the halfword store the second: give the halfword an HImode
   zero; a constant argument loaded before a register copy wants an inline wrapper.** Every u8 field
   store in a GroupPiece-like struct expands as an insertion (load, `and` with a QI 0 copied to an SI
   pseudo, `ior`, fact 34). For a QImode store of a constant, cse_insn looks for a register holding it
   in the wider modes (HI, then SI) and prefers that `src_related` over a same-mode register on a cost
   tie. So `p->state = 0; p->active = 1; p->timer = 0; p->direction = 0;` always compiles to
   `movs r2, #0; strb r2; ...; movs r1, #0; strh r2; strb r1`: state takes the SI zero, direction
   the timer's own HI pseudo. BatFlockBat_Initialize's ROM stores state and direction from one zero and
   the timer (and ZeroFill8's word) from the insertion's mask. Its twin ContactActor_InitializeSlot
   matched with `u16 initialFrame[] = {0}; ... slot->stateFrame = initialFrame[0];`, and so did
   BatFlockBat_Initialize (two barriers out): the element read is an HImode register, found first for
   both byte stores. The same pair has `adds r0, r4, #0` before `ldr r1, =0x2D3` for
   AnimData_SelectPaletteBank. expand_call copies each argument into a pseudo in order (r0 then the
   constant), but cse folds the r0 copy into the live r4, so the constant pseudo's set comes first and
   takes r1. `static inline void SelectSlotPalette(void *graphics) { AnimData_SelectPaletteBank(graphics,
   0x2D3); }` gives the argument a copy of its own ahead of the constant. scope's default diff names
   this case ("in argument order; the draft loads a constant argument ahead of it"), separately from
   fact 35's precomputed conversion.

62. **A register argument goes into an inline uncopied; an address expression comes back as gcse's
   copy.** expand_inline_function uses a pseudo argument as the parameter itself when the parameter
   is never assigned, so `Step(savedSprite, state)` reads savedSprite (sb) at every use. The ROM of
   DisplayTrack_AddFromScript copies it first (`mov r6, sb`) and works on r6. Passing `&track->sprite`
   instead computes the address again; gcse finds it available from the earlier `sprite =
   &track->sprite` and turns it into a copy of that pseudo, which the step's uses read and local-alloc
   puts in r6 (DisplayTrack_StepSequence in display_track.h; four pins and barriers out). When the ROM
   copies a long-lived pointer into a low register just before an inline's body, pass the expression,
   not the saved variable.

63. **A byte or halfword member store reads the old value first; a store through pointer arithmetic
   does not.** Before reload, Thumb accepts no QImode or HImode address based on sp or the frame
   pointer (thumb.h GO_IF_LEGITIMATE_ADDRESS), so init_expr_once's probe leaves direct_store[QImode]
   and [HImode] at 0. store_field (expr.c) therefore sends every `p->a = v` and `p->arr[i] = v` on a
   byte or halfword member through store_bit_field, which loads the old value, ands it and ors v in
   (for an all-ones constant it only ors). combine folds this back to a plain store when the
   constant is set in the same block, which is why an s8 member's -1 is `movs #0xff; strb`, never the
   `movs #1; rsbs` of a store through a pointer. In a small loop, loop.c hoists the 0xFF before
   combine runs, so `p->catalog[page * 8 + i] = -1;` stays `ldrb r0, [r1]; orrs r0, r3; strb r0, [r1]`
   with `movs r3, #0xff` before the loop (Shop_BuildUnlockedEquipmentCatalog and
   BuildUnlockedItemCatalog, whose `u32 value | mask` temporaries this replaced). The extra load and
   and/or also count in loop.c's giv analysis and insn counts: in Shop_ReadScriptCatalog
   the member form gave 32 differing instructions, and the script loops lost the pointer giv the ROM
   steps. `*(p->catalog + n) = -1` and `*(p->catalog + n) = Script_GetValue()` are ordinary MEM
   stores, the -1 a QImode pseudo reloaded as in fact 28, and match. spellings.sp_member_index
   rewrites one form into the other (fix.py tries it when a difference shows the and/or of a byte
   subreg); `agbccsrc.py member-store` has the source.

64. **A loop the compiler reversed sets its new count after the hoisted invariants and before its
   reduced pointers.** strength_reduce calls check_dbra_loop before it reduces the givs, so a
   reversed counter's start value (`movs r5, #0x37` for `n < 56`) is emitted at the loop start after
   what move_movables put there, and each reduced giv's start (`p + 0x1AEA`) follows it. A counter
   initialized in the C comes before the hoisted invariants instead. So a ROM whose preheader reads
   hoisted constant, count, pointer was written counting up over an index, not with a pointer and a
   count-down: Shop_ReadScriptCatalog's `for (n = 0; n < 56; n++) *(p->catalog + n) = -1;`
   becomes a count-down from 55 with a pointer stepping down from p->catalog + 55, in the ROM's order.

65. **A constant kept in a call-saved register for one use in a merged tail was written in every
   branch.** In ActorAttachment_NotifySourceState the ROM sets `movs r5, #1` between the flag test's
   `ldrb` and its own `movs r0, #1; ands r0, r1`, keeps r5 across three calls, and reads it once,
   in the tail after the switch (`ldrb r0, [r4]; orrs r0, r5; strb r0, [r4]`). No C variable gives
   that: cse ties a `one = 1` set before the test to the test's constant (one class per mode), and
   update_equiv_regs moves a constant set once and used once in another block down to its use. The
   original set the flag in each case: `case 4: Sound_PlaySong(0xEE); slot->flags32 |= 1; break;`
   and so on. The byte test `slot->flags32 & 1` and each case's byte `|= 1` force their 1 into a
   QImode pseudo (expand_binop under preserve_subexpressions_p, since an and or or with a constant
   costs more than 2). cse follows the switch's compare jumps into each case (each case label has one
   use and a barrier before it, agbccsrc cse-follow), still knowing the test's QImode pseudo holds 1,
   and makes each case's constant use it: the test's register now lives into every case, across the
   calls, so global alloc gives it r5, and the test's and copies it into an SImode pseudo that cse
   folds back to `movs r0, #1`. jump2 then finds three identical `ldrb; orrs r0, r5; strb` tails
   and merges them into one. Written once after the switch, the tail is a join cse never enters,
   and it builds its 1 again. scope prints this when a ROM insn reads a constant from r4-r7 set before
   a call and the draft builds the same constant next to it; spellings.sp_tail_into_branches moves a
   statement after a switch (or an if/else) into each branch, and fix.py tries it for cse-follow
   and cross-jump differences.

66. **Read a byte into `union DisplaySequenceControl` to stop regmove tying a u8 AND/OR result to
   the loaded value.** `s32 v = c->control; if (v & 1) c->control = v & ~1;` gives `ands r1, r0;
   strb r1`: v dies at the AND, so regmove (fixup_match_1) ties the output to it, while the ROM
   writes the constant's register (`ands r0, r1; strb r0`). Reading through the union
   (`control.raw = c->control; ... c->control = control.raw & ~mask;`) keeps the result in the
   constant's register, with no other change. Type and operand-order sweeps of the plain local
   don't. It matched child_take (four callers) and TutorialOtenko_HideAndResetChildren's
   `child->flags = reset | control.raw` (src/ui/title/tutorial_otenko.c), both pins removed.

67. **The reverse of fact 61: a `u16 x[] = {0}` set first keeps the SI zero for a later byte
   store.** With `s32 a = 0, b = 0;`, a halfword store of b and a byte store of a after a call,
   cse merges the two zeros. The byte store's wider-mode lookup then finds the halfword store's
   HImode copy (HI before SI), which is set late and lives across the call. The ROM sets the
   long-lived zero first (r4) and the halfword's zero second (r2). Declaring
   `u16 initialPhase[] = {0};` first (a one-element u16 array is an HImode register) gives the
   halfword store its own HImode zero, and the byte store keeps the SI one. This matched
   TutorialOtenko_UpdateProjectedEntryAnimation and its Silent twin without pins. Declaring the array
   second doesn't help, and neither does a u8 array.
68. **cse's `(set REG0 REG1)` rewrite, and how a Thumb two-operand subtract undoes it.** When an
   insn copies REG1 into REG0 and REG0 is the head of its equivalence class, cse.c (about line
   7617) rewrites the previous insn to set REG0 directly and deletes the copy. A label or another
   insn between the two blocks it, and so does REG0 not being the class head. In
   Background_Update the ROM keeps the copy: writing `x = sum - 120;` in each arm of the
   `rateX == 128` test makes each arm end in a three-operand subtract that Thumb only has as
   `subs rd, #imm8`, so reload copies first, and jump2 then cross-jumps the identical tails.
   (`why` reported "no class-head takeover found" for this; it doesn't model the rewrite yet.)
69. **A call in each if/else arm computes its argument straight into the argument register.**
   `if (c) r = f(p, a); else r = f(p, g(b));` lets jump2 merge the call tails, and each arm
   computes its last argument into r1 directly, where one call after the if goes through a
   pseudo. TerrainOverlay_Initialize matched this way (with `String_Hash` returning u16).
70. **`p++` at each `continue` adds refs to a hoisted stride constant.** loop.c's
   combine_movables merges equal hoisted constants, so every increment site counts as a ref of
   the one hoisted register. A REG_EQUIV constant's priority is halved (fact on global.c), and
   the extra refs bring it back up to the ROM's rank. PuzzleBlock_StopSelectedObject matched with
   `p++` before each of its three `continue`s and once after the id test.
71. **A `u32 f:16` bitfield store is an SImode read-modify-write only while the struct is
   ADDRESSOF.** With a struct of `u32 x:16, z:16` in a local, `pt.x = t;` compiles to
   `ldr; and; orr; str` as long as the struct's address is never stored in a pointer variable;
   once `q = &pt` exists the store is a plain `strh`. Writing `pt.x = pt.x op ...` directly also
   narrows to `strh`, while going through a temp (`t = pt.x op ...; pt.x = t;`) keeps the RMW.
   A struct of u16 fields always gives `strh`. (Probed for PuzzleBlock_SpawnDirectionalDust.)
72. **Read a pad word fresh at each test to keep regmove from tying it.** `u16 held = gPadState[0];`
   then `held & K` in several tests makes held die in the AND, and regmove's fixup_match_1 ties the
   AND's output to it, so one register holds both. Writing `gPadState[0] & K` at each test gives
   each AND its own load and the ROM's separate registers; gcse's PRE then copies the shared
   address (`adds r3, r1, #0`). This matched ChoiceMenu_HandleInput without pins.

73. **A store in each arm of an if keeps flow from making a post-increment.** flow's find_auto_inc
   joins `*p = v; p++;` into `stmia`/post-increment only when the store and the increment are in
   the same basic block. `if (c) { ...; *p = x; } else *p = x; p++;` puts the store in both arms;
   jump2's cross-jumping merges the two stores back into one, so the ROM shows a plain `str` and a
   separate `adds`. ChoiceMenu_CreateFromScript.

74. **`*(&value) = f();` keeps a loop invariant inside the loop.** Taking the address makes value an
   ADDRESSOF during cse1; purge_addressof turns it back into a register but leaves extra insns, which
   raise the loop's insn_count past loop.c's `threshold * savings * lifetime` test, so the invariant
   stays where the ROM computes it. The same spelling matched InteractionPrompt_ScriptCreate
   and ChoiceMenu_CreateFromScript.

75. **update_equiv_regs doubles a constant register's live length once per set.** local-alloc.c does
   `REG_LIVE_LENGTH (regno) *= 2` for each insn whose set carries a REG_EQUIV note, so a pointer set
   to the same symbol in two places is weighted x4 (StatusScreen_DrawClock: 48 -> 192, priority 625
   against 833 for the gBgRecords constants). One set doubles it once. `life_note` names this case.
   When a parser returns its text pointer from every path (`text = ...; return text;`), text and the
   scan cursor stay in separate registers (ChoiceMenu_ParseTag).
76. **A copy loop whose stores may alias the load keeps that load after the loop (no PRE
   hoist).** agbcc has strict aliasing on (c_get_alias_set). Fact 50's gcse PRE moves a load that
   follows a loop above it only when no store in the loop can alias it. A store through a union
   member (alias set 0), a char or a struct element of the load's type may alias it, so the load
   stays after the loop. SlidingDoors_Append matched once its argument words were stored into
   `union SceneObjArgs { s32 words[4]; u8 bytes[16]; }` instead of a plain `s32[4]` member.
77. **A value pinned to r1-r3 across a call is often a missing argument.** Actor_InitDrawable
   pinned `p + 0x100` to r1 before `SceneBody_SetKeyframeDisplay(p->motion)`. The callee
   (`str r1, [r0, #0x30]`) takes two arguments. Passing the pointer as the second one keeps it in
   r1 with no pin, since local-alloc prefers the argument register for a value copied into it.
   `calls` and `pins` now name every callee that reads more argument registers at its entry than
   the draft declares it with. A ROM-only scan of all pinned units found no other case.
78. **Write a join's first statement in each branch to make its variable a global pseudo.**
   local-alloc takes a pseudo used in one basic block and gives it the lowest free register
   before global-alloc runs, so a long-lived global value that spans that block then conflicts with
   r0/r1 and moves up. In sub_0802F298 (UpdateTargetFacing) `octant = value + 112;` after the
   turn if/else was local (r0), pushing value to r2. Writing the store, zero-extend and
   `octant = value + 112;` at the end of every branch (jump2 cross-jumps the copies back into one
   tail) makes octant global: value takes r1 first, octant r2, as in the ROM. The extra
   `*current = value;` mentions also raised current's refs (7 -> 8, priority 7368 -> 12631) above
   diff. When `why` says a global pseudo conflicts with r0/r1 that only block-local pseudos hold,
   try this.
79. **Plan the returns to place each cross-jump: jump2 tries other jumps last first, and a label
   lowers the minimum.** For a jump, find_cross_jump first tries the code that falls into its
   label (one shared insn is enough), then every other jump to that label, starting with the last
   one in insn order (jump_chain is built by prepending). Two shared insns are needed; `use` insns
   don't count. A label in the jumping tail ends the compare and lowers the minimum by one, so a
   call that falls into a `return 1` label (the else arm of an if/else followed by one return)
   keeps its call (flow's nop) and gives only its `r0 = 1` to a later return. In
   ScenePool_SelectDirectionOrRepeat the four states are written in full: both forward copies and
   the direction-2 state end in `return 1`, so both forward tails merge into the last one (the
   direction-2 copy) at its stateEntered store, while the random branch's if/else + return keeps
   state 4's call. ScenePool_SelectRepeatOrExit used the same return-after-inner-if/else. Both
   replaced a barrier and an r0 pin.
110. **Read a field fresh at each range test to get gcse's copy before the compare; a sampler's
   statement macro lifts the random table above the masks.** ScenePool_StateScheduleMotion's ROM
   loads `entry->direction` into r0 for the first folded range test and copies it to r3
   (`adds r3, r0, #0`) between the bound's load and the `cmp`, then tests r3 twice more. A
   `metric` local gives one register and no copy; writing `entry->direction` in all three tests
   (and in the `-0x50000 < d < 0x50000` test above) lets gcse make the later reads a copy inserted
   at the end of the first block, before the cc0 setter, so the first read stays block-local
   (r0). In the same function the table pseudo (`=gRandomTable`, 3 refs, live doubled by its
   REG_EQUIV) ranks below the 255 mask (1176) and lands in ip; drawing the first sample through
   the shared `ParticleRandom_ReadSample` (monster_particle_random.h), whose
   `PARTICLE_RANDOM_READ_SAMPLE` do/while counts the table's use twice, gives it 4 refs (2000)
   and r3. Both draws through that sampler overshoot (gRandomIndex's 1818 loses r2); one is
   enough. `why all` names the shared macro when it flips an order.
111. **A cross-jump strips the kept copy's REG_EQUAL/REG_EQUIV notes unless the deleted copy
   carries the same rtx, so a later jump can no longer match it through the notes.**
   find_cross_jump lets two sets with different sources match when both carry an equal constant
   note (the "G++ cleanups" branch): reload's move2add `adds r1, #0xff` (REG_EQUIV 256, because r1
   held 1) matches a plain `movs r1, #0x80; lsls r1, #1` (REG_EQUIV 256). But do_cross_jump then
   removes every note of the kept insn that `find_reg_note` can't find on the deleted one, and
   find_reg_note compares pointers. Only const_ints in -64..64 are shared rtx (MAX_SAVED_CONST_INT),
   so a 256 note always goes. In ScenePool_StateLaunchArc (own Memory_Clear calls, case 3's state
   1 ending in its own `return 0`, the final `return 0` after an if/else) case 1's plain
   `r1 = 256` cross-jumps into case 3 state 2's call first and drops its note; case 2 state 1,
   processed next, has the `adds r1, #0xff` form and keeps its call, where the ROM shares it. Its
   jump2 dump shows the kept `(set r1 256)` without its note. So a ROM that shares a call between a
   plain copy and a move2add copy did the move2add copy first, or shared that call in source.

112. **The order of a loop's reduced givs follows their insns: a pointer local at the loop top
   can reorder them.** record_giv prepends, so loop.c's giv list runs in reverse insn order.
   combine_givs picks the rep with the highest total_benefit, and a tie goes to the earliest list
   entry, which is the latest insn. Reduction, the init in the preheader and the increment after
   the body then follow list order: reps reduced first get the lower pseudo numbers and come
   first. In ActorAttachment_TickDetachedParts a `sprite = &parts[i]` local at the top of the body
   put the ROM's two increments the other way round. Writing `parts[i]` at each use gave the
   ROM's order. In a counted loop with a pointer step, `i--, position++` against
   `position++` at the end of the body (ActorAttachment_CreateValueSpriteSlot's burst loop) is the
   same lever. `giv` lists each value's benefit and the rep chosen.

113. **A while/for/do loop that starts an else arm keeps a separate else block before gcse; a
   label/goto loop does not.** jump1's mark_jump_label redirects a jump to a following label
   only across plain notes, and stops at NOTE_INSN_LOOP_BEG (when not cross-jumping). So in
   `if (a) x; else while (--i > 0) ...` the else label and the loop label stay two blocks through
   gcse. LCM delays its insertions into that empty else block and the then arm, rather than the
   compare block, and loop.c hoists the loop's constants into it. A ROM whose PRE copies all sit
   before the compare, and whose loop keeps `movs r0, #4` inside, had no loop notes there:
   `loop: if (--i > 0) { if (v < t * i) goto loop; ... }` matched both
   (ActorAttachment_CreateValueSpriteSlot, from 110 to 94 differing insns). `pre` reports the
   else-block insertion as "moved above a loop", and `hoist` lists what loop.c took.

80. **A multi-set variable whose first set (in insn order) is a constant gets its live length
   doubled, even though the equivalence is dropped at the next set.** cse puts a REG_EQUAL note on
   every constant set. update_equiv_regs (local-alloc.c) accepts the first one it meets (no
   replacement recorded yet), turns the note into REG_EQUIV and does `REG_LIVE_LENGTH *= 2`. The
   next set with another constant calls no_equiv, which deletes the REG_EQUIV note but leaves the
   length doubled. In the lreg dump the first set shows no note at all and
   `Register N used R times across 2L insns` has twice flow's length. A `switch` that sets a
   count to 1/2/3 before a `for (; count != 0; count--)` is the common shape (jump puts the
   default arm first). Copying into a loop counter (`i = count; for (; i != 0; i--)`) makes the
   counter's first set a register copy, so no_equiv runs first and nothing is doubled.
   AGBCC_NOEQUIV=PSEUDO confirms it. Matched Mummy_FireAcceleratingVolley (a count pin).

81. **A copy that repeats a value already in the other register survives only after a label, and
   cross-jumping can supply one.** jump2 starts with delete_noop_moves, which deletes `r0 = r4`
   when find_equiv_reg finds an earlier `r4 = r0` with neither register changed in between.
   find_equiv_reg stops at a CODE_LABEL, so the ROM's `bl Div; adds r4, r0, #0; adds r0, r4, #0`
   (a call result, then `absolute = speed`) has a label between the two moves. Calling the
   function in both arms (`if (ax > az) speed = Div(x, d); else speed = Div(z, d);`) gives the
   label: delete_noop_moves runs before cross-jumping merges the two calls, so the join label is
   still there and the copy stays. This replaced an `asm("" : "+r")` barrier.

82. **Global-alloc priority ties go to the lower pseudo number, so declare the variable early and
   assign it in the loop.** allocno_compare returns `v1 - v2` when the priorities are equal. A
   pointer declared inside a loop body (`T *p = &local;`, hoisted by loop.c) is numbered after
   every function-scope variable and loses a tie to one of them. Declaring it with the other
   locals and assigning it at the top of the loop body keeps the hoist (and its order: the first
   movable is hoisted first) and gives it the lower number.

83. **An inlined `if (*flag) { *flag = 0; return 1; } return 0;` adds a join that keeps a struct
   pointer computed at entry.** With a plain `if (a->f) a->f = 0;`, a group pointer
   `&actor->group.common` used once later is folded into `actor + 0x418`. Written as the helper
   (`if (Chase_TakeArrived(actor)) { DEBUG_PRINT(); }`, as the matched relatives do), the pointer
   stays in a call-saved register from entry and the compare reads `[r6 + 0x44]`. That matched
   Mummy_WaitReplaceResponse without its `asm("" : "+r"(group))` barrier.

84. **A ROM countdown `3..0` with `bge` may be a count-up `for (i = 0; i < 4; i++)` that loop.c
   reversed, and the reversed counter's init comes after the hoisted invariants.** With
   `i = 3; do { ... } while (--i >= 0);` the `i = 3` set precedes the preheader movables, so i
   lives through them. In Hresvelgr_UpdateAlternatingVolley that made it 6 insns longer than
   the hoisted 1023 mask (priority 1111 vs 1166). The mask then took sl and i went to the stack.
   Written as a count-up loop whose body never reads i, loop.c's dbra reversal emits the new
   `i = 3` after the movables, as the ROM orders it (`mov r8, &gRandomIndex` before
   `movs r1, #3; mov sl, r1`). The counter's life shortens, it outranks the mask (which then
   gets no register and is rematerialized at each use), and the function matches with no pins.
   When the ROM sets a countdown counter after the loop's hoisted values, try the count-up loop.

85. **Take a field's address before the statements that name the other pointer, so a copy
   `q = p` stays out of the class head.** make_regs_eqv (fact 4) compares last mentions in
   reg_scan's insn order. Hresvelgr_UpdateRisingProjectile copies `saved = actor`; the ROM keeps
   actor (r6) for the motion stores and saved (r7) for the final `flags |= 12`, so saved's
   mention came last and cse1 made it head (`CSE_NOCANON=23` matched). The tail
   `{ u32 *flags = &saved->flags; actor->motion[0..3] = 0; { u32 mask = 12; *flags |= mask; } }`
   mentions saved before the motion stores, which leaves actor as head. The RMW still runs last,
   and gcse's PRE still turns the address into the copy of case 1's address. Neither the dead
   trailing mentions tried (an unused local, an inline's ignored return value) nor returning
   the value changes reg_scan's order. `return actor;` matches up to one `adds r0` and is a quick
   way to test this lever. A bare `*flags |= 12` loads the 12 before the `ldr`; the
   `mask` local loads it after.

86. **A count copied into a second register before a down-counting do-while (`ldrh r2, [count];
   cmp r2, #0; beq; ... adds r1, r2, #0; loop: ... subs r1, #1; bne`) is loop.c reversing
   `for (i = 0; i < gCount; i++)`.** sub_0821537C's draft wrote the shape the ROM shows
   (`n = gQueuedObjSlotCount; if (n) { i = n; do ... while (--i); }`) and needed a barrier.
   Without the barrier, global-alloc ranked the three hoisted global addresses differently:
   `&gDynamicTileSum` took r7, where the ROM has it in ip. The plain count-up loop
   (`for (i = 0; i < gQueuedObjSlotCount; i++)` with `DmaCopy32(3, src, dest, bytes)` inside)
   matches. The entry test and the count copy come from the reversal, which leaves the address
   pseudos with the ROM's lives. Together with fact 84: a down counter that the body never reads
   is usually a count-up `for` in the source.

87. **cse puts an operand known to equal a constant second in a commutative op.** In
   GameState_SelectRamBase, `u8 *base = gGameStateStorage; base += (timer & 127) * 8;` becomes
   `(plus off base)` in cse1, because base is equivalent to the symbol. The add prints as
   `adds r1, r0, r1`; the ROM has `adds r1, r1, r0`, and only a hard-register pin of base
   (which cse doesn't track) gives the ROM order. Writing the symbol straight into the sum
   (`gGameStateStorage + off`) moves the literal load late instead. When an `adds rD, rA, rB`
   has its operands swapped and one of them was set from a constant (a symbol address), this
   is the swap. The C still has to keep base out of the constant's equivalence (open).

90. **In a two-value block, local-alloc goes by priority; a pointer variable set in each arm leaves
   the value alone in the block.** An arm `UpdateFn callback = F; p->update = callback;` at offset
   0x1A4 holds two local qtys: the callback (load, add, store: life 4, priority 5000) and the
   address `p + 420` (life 2, 10000). The address takes r0 and the callback r1; the ROM has the
   callback in r0. With three qtys fact 38's quirk would give the first-born callback r0, but here
   there are only two. Declaring `UpdateFn *slot;` at function scope and writing
   `slot = &p->update; *slot = callback;` in each arm makes the address a two-set, non-local pseudo
   (fact 42): local-alloc places only the callback (r0), global then gives the slot r1, and
   reload's 420 lands in r2. That matched PuzzleBlock_CreateObject. Two more levers in the same
   function: `draw->mode = drawMode;` (not `s16 *mode = &draw->mode`, which cse folds to `p + 0xA0`)
   gives draw its fourth ref, and a function-scope `u16 *table = gRandomTable;` is a REG_EQUIV
   pseudo left without a register, so reload loads the table at its use and the reload rotation
   moves one step.

91. **A statement after a join, written again at the end of each arm, adds refs that jump2 later
   removes.** flow counts refs and live length before jump2 cross-jumps identical tails (fact 27), so
   `if (c) { ...; entry = a->data + a->frame; } else { ...; entry = a->data + a->frame; }` compiles to
   the same code as one copy after the if, but `a` gets two more refs. In
   EffectParticle_UpdateDissipating that lifted the anim pointer `a` (24 refs, live 150, 6400) over
   the particle `p` (40 refs, live 306, 6535), which had taken r4 first. Duplicate only what the
   priority needs: the rate line that reads `entry` stayed after the join, since copying it too
   raised `entry` over `o` and swapped those two. `why` now lists such statements among the ways to
   flip an order (join_lever in scope.py).

92. **A pointer's register class is a vote of its adds, and a STACK_REG winner lands in ip.**
   regclass sums, over every insn, what each class would cost. On Thumb `p + imm` with imm a
   multiple of 4 (up to 1020) costs nothing in STACK_REG (`add rd, sp, #imm`) and 2 in LO_REGS;
   any other imm costs LO_REGS 2 and STACK_REG 4; `p + reg` costs LO_REGS 0 and STACK_REG 2;
   insns in a loop count four times. When STACK_REG wins, global alloc uses the alternate class,
   all registers, and find_reg's pass 0 takes ip: call-clobbered registers count as already used,
   so it never reaches the first free r4. In ScanlinePresentation_UpdateNoise the pin-free draft
   scored LO_REGS 26 against STACK_REG 24 for p and put it in ip. The ROM has one more odd-offset
   add (`p + 726`, hoisted out of the noise loop), and with it the tie gives BASE_REGS and then
   LO_REGS: in the draft cse2 had turned that hoisted add into a copy of `amplitude = &p->amplitude`.
   `AGBCC_REGCLASS=1` and `AGBCC_REGCLASS_TRACE=N` show the votes.

100. **A label before a constant load stops move2add from deriving it from a known register; a
   then-arm with its own exit makes that label.** reload's move2add rewrites `movs r0, #K` as
   `subs r0, #d` when r0 is known to hold K + d, but only after the last label. In
   TextState_MeasureTextColumns, `if (code != 0xFFFF) { if (code & 0xFF00) ... }` falls straight
   from `ldr r0, =0xFFFF; cmp` into the mask test and gives `subs r0, #0xff`. Written as
   `if (code == 0xFFFF) { n++; goto next; }` followed by the mask test, the test starts after the
   if's end label, and the ROM's `movs r0, #0xff; lsls r0, #8` comes back. Then
   `if ((u16)(code & 0xFF00))` gave its two copies (the mask into r1, code into r0, `ands r0, r1`),
   where `if (code & 0xFF00)` ties the and to the constant.

101. **Tails cross-jumped into code before a label end on a new label that has no jump chain,
   so they don't merge with each other; a jump to an existing user label lets them merge.**
   jump2's cross-jumping first matches an unconditional jump's tail against the code just before
   its target label (a 1-insn minimum). When that succeeds, do_cross_jump reuses the label right
   before the matched code, or creates a new one. Later passes look for other jumps to the same
   label only when `INSN_UID (label) < max_uid`, so jumps to a label created in this pass are
   never compared. With a user label, the next pass compares `movs r0, #2; b L` against another
   `movs r0, #2; b L`. That is only one insn, but the jump-around rule (the insn before is a
   conditional jump around this one) lowers the minimum, and they merge. TextState_ProcessTag
   went from 21 to 3 differing insns once each arm got its own `p->palette = N;
   end = Text_FindChar(...)` and `goto done` instead of `paletteValue = N; goto palette;`.
   `AGBCC_CROSS_TRACE=1` lists every merge (`jump J target T: share A with B`).

102. **expand_end_loop rotates the loop's first part, through the last `break` it finds, to the
   bottom; a `return` is not a loop exit, so it marks where rotation stops.** It scans from the
   loop top and records each conditional jump to the loop's end label, stopping 30 counted insns
   after the first one; everything up to the last recorded exit moves to the bottom test (calls
   don't count). In TextState_RenderNextGlyph, `while (1) { classify; if (c == '<') { s++;
   if (!*s) break; s = TextState_ProcessTag(p, s); if (p->padE) break; ... } }` rotated the
   tag call to the bottom too. Writing the later exits as `return s;` kept the ROM's split: the
   bottom test is only the classification, and the tag, plain and wide code follow in source order.
   The old draft needed gotos and three memory barriers for the same layout.

103. **An `orrs rX, rZero` between the or and the and of a u16 field update, with rZero a `movs #0`
   from an earlier block, is two statements: `f |= A; f &= ~B;` (or `f = f | A; f = f & ~B;`).**
   agbcc expands each store to a u16 struct field as a field insert, `f = (f & 0) | value`, with
   the 0 a fresh HImode register. One combined `f = (f | A) & ~B;` keeps that insert in one block,
   and combine folds it away. With two statements, cse carries the first stored value into the
   second, folds `old & 0` to 0 and hands it the zero register held since the entry block. The or
   reads it as a paradoxical subreg, which `equiv_constant` does not look through, so cse keeps it.
   combine has no LOG_LINK back to the entry block, so the `orrs` survives. flow drops the first
   store. WirelessController_BuildPeerRosterPacket (`mask |= 8; mask &= ~0x100;`, after a
   `CpuFill16(0, ...)` that set the zero register) had needed an opaque `"+r"(zero)` barrier.
   Hresvelgr_UpdateCollisionPresentation (`c->flags |= 4; c->flags &= ~8;`) and Ivy_UpdateDefeat
   show the same `orr 8/4; orr zero; and` shape. A second update after a join (cse knows nothing
   there) loses the zero: the same two statements give a plain `orr; and`.
93. **A union local's initializer keeps its load inside a loop.**
   `union U u = {x};` expands to `(clobber (reg u))` and then the set. loop.c's
   count_loop_regs_set counts the clobber as a set, so the pseudo is set twice in the loop and
   is marked may_not_optimize: it is never hoisted, however long it lives. A plain
   `T *t = x;` with the same uses is a single set, and when its life is long enough
   (threshold x savings x lifetime >= insns) loop.c moves it to the preheader. In
   BatFlockBats_StartConvergence the ROM loads gRandomTable in the loop and keeps it for two
   samples; the plain local lived 25 insns and was hoisted at threshold 7, while
   `union RandomTableView table = {gRandomTable};` (the matched sibling sub_08010298's form)
   stayed in place and matched. `scope.py FILE.c FUNC hoist` reports it as `set 2 times in the
   loop ... (may_not_optimize)`. Use it when a loop-invariant load must stay in the body and a
   real union type exists for the value.

94. **A dead constant load in the ROM can come from a use that combine folded after flow.**
   flow deletes dead sets once, before combine. If a pseudo's only use sits in another basic
   block in an expression that combine simplifies through nonzero_bits (`x & 3` when every set
   of x is a constant with those bits clear, `x >> 27` when the top bits are clear), the use
   disappears but the set stays and is still allocated a register: the ROM shows a literal
   load into a register nothing reads. cse can't fold the use first when the value reaches it
   over a join (sets in both arms of an if). Each constant set also gets REG_EQUIV, and
   update_equiv_regs doubles the live length once per set (local-alloc.c), so such a pseudo has
   a very low global priority. Debris_Spawn's `ldr r3, =0x0403B714` in both arms comes back
   with `setup` set in each arm and `| (setup & 3)` on the v->z line, but its priority is 93
   against angle's 3000 (`AGBCC_PRI=setup:+2908` matches).

95. **A non-void function with no return statement keeps the incoming r0 live to the end.**
   expand_function_end emits a use of the return register, and nothing in the body sets it, so
   flow sees the hard r0 (the first argument) live from entry to exit: the body never allocates
   r0, and the parameter's pseudo is a copy out of it. In the ROM this looks like a function that
   "returns its first argument" without a final move, and never touches r0. It also changes cse:
   make_regs_eqv makes a newer register the class's canonical one when it outlives the current
   first register and the cse block. With `return input;` the parameter outlives `p = input` and
   cse rewrites p's uses to the parameter. Without the return the parameter dies at the copy,
   so p wins and keeps its own register. BreakableBarrier_SetPosition (five pins and a barrier)
   matched once its `return input;` was dropped. The caller ignores the value.

170. **Index the call argument and walk the field pointer to delay reversal without
   reordering their increments.** EffectManager_UpdateAll uses a pointer walking
   the six effects for field accesses, but passes `&manager->effects[i]` to the
   update call in a count-up loop. In loop pass 1 the indexed call is a giv of i,
   so check_dbra_loop cannot reverse i yet; strength reduction creates both the
   call pointer and the field-access pointer. In pass 2 the index has no givs
   left and becomes a countdown. Its initialization now follows both pointer
   initializations. The field pointer's increment precedes the original walking
   pointer's increment site, while the indexed call pointer steps at i's update,
   preserving the ROM order. Indexing the fields while passing the walking
   pointer also delays reversal, but swaps the two increments. Walking both
   pointers explicitly instead shares their 328-byte stride in cse1, keeps it in
   a register and changes reload rotation. The mixed call-index form removes
   three pins and two operand barriers with no replacement concessions.
120. **A byte-returning inline can move a constant on the first loop pass rather than the
   second, fixing both hoist order and allocation without changing the body.** In
   SlidingDoors_ScriptLower (0801E998), the variant's `one = 1; s->variant = one;` has
   first-pass lifetime 2 and moves only on pass 2, after the flag mask. Returning it through
   `static inline u8 GetVariantByte(int value) { return value; }` makes that lifetime 3:
   pass 1 moves the insertion zero, one, then the mask (thresholds 26, 23, 20; loop size 51).
   The extra conversion vanishes later, leaving the ROM's one-before-mask loads. Declare
   the mask before the hidden insertion zero's creation so it wins their allocation tie.
   Both changes are required: `AGBCC_PRI=35:+20,44:-20` proved the earlier draft's desired
   order, while `hoist` distinguishes the two passes. Explicit casts, pointer setters and
   narrow scalar/array declarations alone did not cross this threshold.

121. **An explicit default return can isolate one switch tail while a call after an inner
   if/else gives the other arms a common clear call.** ScenePool_StateLaunchArc (0803E5F4),
   LaunchShortArc (0803E7B4) and EmitBursts (0803E998) need case 3's state-one Memory_Clear
   tail kept, while cases 0, 1 and case 2's state-one tail share case 3's state-two call.
   Put `return 0` in case 3's state-one arm and the explicit default, then return inside
   each outer if/else arm instead of after their join. The last return now has no existing
   join label immediately before its zero set, so jump2 creates a new label and cannot
   merge the isolated tail through the old jump chain. In case 2, compute `history` in
   each inner arm and call Memory_Clear once after the join; the join stops move2add from
   making 256 from the preceding 1. The state-one block then has exactly three local qtys
   (fact 38): a shared `clear` local assigned in both arms leaves only two local qtys and
   restores the ROM's registers (`AGBCC_FORCE=148:1` confirmed the prior allocation).
   Removing the per-arm history assignments also loses the ROM's `adds r0, #8`.

122. **Duplicating a post-join statement can fix PRE numbering as well as allocation.**
   ActorAttachment_CreateValueSpriteSlot (08065FD0) had the right instructions but 15
   spill-offset differences: its 258 insns into gcse gave T=129, while the desired hash
   order needs T=127 or 133. Put `sprite->flags |= 1` in both action-offset arms (+4
   insns before gcse), and `sprite->priority = 1` in both mode-test arms (+3). The
   resulting T=133 orders all field-address spills correctly, and jump2 merges both
   duplicated tails, so all 680 bytes match. Either duplication alone leaves the old
   spill order. This is the same legitimate tail duplication as fact 91, but its
   effect on the whole-function instruction count decides PRE's hash-bucket order.

123. **A duplicated call followed by a duplicated read can stop CSE and still merge.**
   CountBats_UpdateTracking (08044290) reused an early mask 15 in its final random
   sample, keeping it live across three calls. Put Collider_SetPosition and the following
   `frame = slot->stateFrame` in both phase-test arms. CSE stops at their join, giving
   the final mask a fresh load. The read after each call prevents flow's call-fallthrough
   `(use 0)` from separating the tails; jump2 merges them back to the ROM's single call
   and read. Duplicating only the call leaves eight extra instructions; writing gotos
   after the calls does not remove that fallthrough distinction. All 236 bytes match.

124. **Form later stack and field addresses at their uses to let PRE create the copies.**
   SceneActorControl_TryActivateNearby (080674F0) retained an extra stack-address
   register when `q = initial` preceded the range test. Assigning `q = &delta` after
   the test removes that redundant PRE value, but leaves the saved-position copy
   one instruction early. Move `position = &slot->savedPosition` after the test too:
   PRE now creates both required copies in the ROM order. Keep x live through the
   range test instead of testing its dx copy to select the right CSE class head.
   The earlier diagnostic `AGBCC_NOPRE=1 AGBCC_FORCE=x:1` was exact; these C changes
   match all 360 bytes without thirteen pins, a barrier or a volatile reload.

125. **A structured search loop can preserve a repeated pointer load that a goto loop loses.**
   SceneActorRegistry_UnlinkActor (0806FBC8) had a DEBUG_NOP between its removal and
   scan labels. Removing it let CSE carry the bottom test's next pointer into the
   next iteration, deleting the ROM's second load. A plain while loop preserved
   both loads but put the removal block after the scan. Write `while (node->next)`
   with `if (next->actor != actor) { node = next; continue; }`, followed by removal
   and `return`. Rotation places removal before the scan while preserving both
   loads, matching all 92 bytes. Goto and bottom-entry do/while forms did not.

126. **An early continue with work can retain the label that a bare goto loses.**
   SceneActorRegistry_SendToCategoryPaletteOffset (0806FCAC) reused the palette
   offset in r2 to form the callback offset with `adds #0x66`; ROM loads the latter
   independently. Bare negative guards with `goto next` still allow move2add.
   Inside the category match, use `if (palette differs) { node = node->next;
   continue; }`. The real advance keeps a join label before the callback through
   reload, blocking constant reuse; jump2 then merges the duplicate advance.
   This removes the r2-clobber barrier and matches all 92 bytes (fact 100).

127. **A direct halfword OR can change an entire allocation cascade.** In
   SceneActorRegistry_ScheduleAvailableActors (0806FE88), copying a u32 request
   into a local then OR-ing a u32 flags load lets regmove tie the result to the
   dying flags value. `*field = (u16)request | *field` keeps the halfword operation
   and its operand copy. That alone restores the request, quota, delay, counter
   and loop-constant allocation, matching all 236 bytes without two pins and a
   barrier. Merely narrowing the request, mask or flags locals does not do it;
   packed union variants add instructions. This extends fact 37 to the OR update.

128. **A named constant-first mask can preserve a halfword read and its operand order.**
   RouteSpriteActor_TickEmitting (0806DCE4) narrowed `frameWeight = *command & 15`
   to ldrb when volatile was removed. The shared ReadCommand/MaskCommand pair
   retains ldrh but swaps the load and constant registers. A direct block
   `u32 value = *command; u32 mask = 15; mask &= value; frameWeight = mask;`
   retains ldrh with the exact ROM registers. Together with separate first/second
   random-index locals it removes one pin and all volatile command pointers from
   the matching partial; the rest of this function remains a holdout.
150. **Reuse a switch's mask variable for a case-local decode to make the mask global and leave
   r0 for the decoded value.** In WirelessExchange_OnPacketReceived (08037DEC),
   `u32 kind = payload.halves.high; kind &= 3;` had a block-local 3 and the following byte-store
   zero in r0, so the cross-block kind got r1. The ROM has kind in r0 and both constants in r1.
   `AGBCC_FORCE=89:1,93:1` confirmed the two conflicts in that draft. Writing
   `mask = 3; kind &= mask;` with the same function-scope mask used for the packet's handshake
   flags makes it a multi-set global pseudo. Local allocation no longer reserves r0 for the
   decode's constant, and normal allocation gives the ROM's registers. The existing per-case
   shift scopes plus this reuse removed both pins and matched the complete callback and unit.

151. **A shared drawing pointer can preserve a random seed store that branch-local pointers lose.**
   WirelessResultPanel_UpdateOutcomeReveal uses the same drawing in entry, shake, and reset
   branches. With three scoped pointer variables, two ParticleRandom_ReadDirectSample calls
   lose their first seed store in flow (insn 254); the reduced seed references also swap the
   seed and 1023-mask registers. One function-scope drawing pointer assigned in all three
   branches preserves the store and matches, removing four pins. Changing the drawing type
   to the shared layout or a union does not fix it. Inspect pointer scope and flow before
   assuming the sampler or field type is wrong. WirelessGameDisplay_UpdateShakeAnimation
   additionally needs its display parameter used directly, rather than copied to a local.

152. **A narrow keyframe temporary can restore argument-move order without extra instructions.**
   In WirelessResultPanel_UpdateOutcomeReveal, removing the last call-setup barrier changes
   `mov r2,icon; mov r0,drawing` to the reverse order. Inline wrapper parameter order does not
   help. Writing `u16 keyframe = icon; Anim_LoadKeyframe(drawing, descriptor, keyframe, 0);`
   restores the original order and matches without the barrier. A u8 or signed-short keyframe
   also matches; changing only icon to u8/u16 does not. The chosen icons are 30, 31, and 32, so
   narrowing preserves their values. Use the meaningful argument type, not an unrelated cast.
130. **Separate setup tails need real joins to forget an old field address as well as stop
   move2add.** VanargandEffect_Initialize's plain C derived its position pointer from the
   lifetime pointer (`subs r1, #0x66`) where the ROM reloads the owner and adds 0x34. Writing
   setup in two palette paths leaves a label through reload; jump2 later shares the stores,
   so move2add no longer sees the lifetime address. But one path directly after `variant == 0`
   lets cse follow from entry and reuse the old graphics pointer. That extends its lifetime,
   makes it global, swaps owner/graphics r4/r5, and leaves an extra copy in that arm. Grouping
   variants 0/1 into one setup join and 2/default into another gives both setups multiple
   predecessors. cse forgets the old graphics address, its initial use stays local in r4,
   and the owner stays in r5. The two tails then share exactly and remove the r1 clobber.
   `why` now recognizes this address-reuse form from its pre/post-reload patterns and the
   uninterrupted copy/add history, including labels, calls and intervening definitions.

153. **A final early return can fix PRE stack slots earlier in a function.**
  LinkMenu_WaitForReadyPeers (08109F1C) needed two independent changes. Taking
  the address of its local initialization-state pointer postpones the first
  shared p+45 expression, restoring PRE insertion order (ready, presence,
  countdown) without the r4 pin. Removing the timer barrier then leaves 11/11
  differences: N=511 real insns gives T=255, whose reaching-register numbering
  assigns the wrong stack slots. AGBCC_GCSE_T=257 MATCHES; preorder predicts
  N=512..515 as the nearest natural interval. Writing the final event dispatch
  as `if (*event != 2) return 0;` followed by its two calls restores the full
  stock-compiler match. Repeating a return inside the original positive arm
  does not match. Simple timer-expression rewrites do not change the result.
  Distinguish expression-index insertion order from hash-order pseudo/slot
  numbering: changing T alone did not fix the original fully clean draft.

154. **Addressing a pointer only in one arm can preserve a call-argument copy.**
  LinkMenu_WaitSelectionMode (0810A540) had a memory barrier between two mode
  tests and a pointer barrier before the mode-4 state call. Reading the first
  selection through `struct State **address = &p` prevents PRE from sharing
  the selection-pointer load, removing the memory barrier. The clean draft
  then has 2/2 differences: r0's state-pointer move is shared after the mode
  argument, whereas the ROM copies it separately before each mode constant.
  In the mode-4 arm, `struct State **slot = &pp; *slot = p;` preserves that
  separate copy and fully matches. A branch-local addressed source pointer
  and a pointer union initializer also match. Addressing pp at function
  scope does not match; scope matters. Narrow mode arguments and reordered
  inline-helper parameters do not fix the common tail.
190. **Building an inline helper result from two halfword stores can keep equal zeros separate.**
   In Vanargand_UpdateCaptureSetup (081A8E08), the pending-cue zero must remain in ip for
   case 2, while the position height zero stays in r4 and supplies the other two cases.
   `union { u32 value; u16 halves[2]; } height; height.halves[0] = y;
   height.halves[1] = 0;` inside SetPositionAndGetHeight, followed by storing and returning
   `height.value`, preserves that separation and removes the height pin. The only call passes
   zero for y. A full-width union initializer folds back to the shared-zero draft; narrow
   arrays and a union with a signed halfword result do not give the same code. The stock
   compiler and whole-unit check match the 320-byte function without concessions.

191. **Separate endpoint updates in inline helpers can keep a loop endpoint out of a long-lived
   index's CSE class.** SceneGrid_ScanColumns (0806E7CC) matched after its post-loop endpoint
   helpers used `column++; column -= count;` and `column--; column += count;` for the two
   directions. CSE no longer makes the long-lived column canonical over the endpoint;
   flow deletes the intermediate copies. Steps' measured life falls from 85 to 83 before
   REG_EQUIV doubling, which moves its priority just above row without eight pins and a
   barrier. `CSE_NOCANON=column` and `AGBCC_PRI=steps:+4` independently confirm the mechanism.
   Reassociating the updates into one expression, or declaring the intermediate outside the
   inline helper, loses the effect.

192. **Repeat a real retry increment on one rejection edge to raise its counter's reference
   density before jump2 merges the tail.** SceneActorQuery_FindNextInBox (0806F06C) needs its 20-attempt scan
   counter in r5. Replacing the rejected-X `continue` with `if (++i <= 19) goto repeat;
   return 0;`, retaining the loop's normal increment for its other rejection paths, adds
   counted references before the duplicate retry tail disappears. This removes DEBUG_NOP;
   `AGBCC_PRI=i:+920` confirms the baseline allocation diagnosis. Repeating only the Y or Z
   rejection also matches, but repeating all three adds too many references. This is a
   counter-specific instance of fact 91, with no extra final instructions.

193. **A real case body that exits a loop through a shared tail leaves a loop-end boundary
   before the next case, blocking CSE's singleton-edge follow.** Player_StartStatusTimer (0813D834)
   matched without its kind and scaled-offset pins with case zero written as
   `do { ...; goto store; } while (0);`, and `store:` naming the common timer store
   after the switch. cse_end_of_basic_block scans backward from case one's label;
   NOTE_INSN_LOOP_END stops that scan before it reaches the preceding BARRIER.
   CSE therefore cannot substitute the switch equality into case one's indexed
   timer access. A plain braced case with `break` allows the substitution;
   `CSE_NOFOLLOW=2` confirms the decision. A second entry edge also blocks it but
   leaves a comparison in the final output. The nonempty do/while/for forms all
   match; placing the timer store and return inside the loop changes the tail.
   PileDriverRig_TickRise (08059AC4) uses the same boundary for an if/else: the last
   arm before the else label, written `do { ...; return; } while (0);`, stops cse
   following into the else arm, which then reloads the field it stored. Keep earlier
   arms that exit (`if (c) { call(); return; }`) outside the loop: loop.c's
   find_and_verify_loops moves a block that a conditional jump skips and that ends in
   a jump out of the loop to after the loop.
230. **One local shared across disjoint phases combines their register conflicts.**
   HomingProjectile_UpdateDefaultState (081FF454) had three copies of a facing inline,
   each preserving the second flip-byte address. The first two naturally used r7 because
   their live one value occupied r5; the last used r5, with two differing instructions.
   `AGBCC_FORCE=saved#2:7` matched. Raising its priority did not. Writing the three facing
   blocks in the caller with one shared saved pointer combines the conflicts and matches
   all 1256 bytes without the final r5-clobber barrier. Sharing it with unrelated vector
   pointers disturbed allocation broadly; share corresponding roles first. In
   Presentation_UpdateDropShakeBlink (081E2910), the analogous phase scratch union holds
   a destination pointer while moving and a visibility mask while blinking. The mask's
   r2 conflict gives the moving stores r3 and removes three pins. Keep the flag clears
   constant (`&= ~1`): complementing the union member selects BIC instead of the ROM's
   AND and changes allocation. The union form with constant clears matches all 576 bytes.

231. **Partial union writes can keep an early conflict after combine replaces them with zero.**
   RisingActor_AdvanceHeight (081FDAF4) needs a zero store in r4 while ordinary scalar zero
   takes r0. `AGBCC_FORCE=zero:4` diagnoses the last pin after sharing the component pointer.
   With `union { s32 value; s16 halves[2]; } zero`, set both halves to zero and assign value
   to the destination. Flow counts the word live from entry through the argument and scale
   registers (15 insns); combine subsequently folds the partial writes into a single zero
   set, and allocation chooses r4. Returning the word leaves one different instruction
   (`mov r0,r4`); returning literal zero matches all 76 bytes. A whole-word assignment or
   initializer does not preserve the early conflicts. Both halves are initialized before
   the word is read; no uninitialized C value or volatile access is needed.

232. **Split unrelated vector lifetimes, then retain a typed view for nearby configuration fields.**
   ProjectilePool_Update (08202730) used one vector pointer for velocity and position; it
   spilled despite both uses being short. The diagnostic `AGBCC_PRI=v:+4100,o:+600` matched.
   Splitting velocity and position into separate locals removes the spill but leaves nine
   address/reload differences. A local struct view beginning at params.baseY and containing
   baseY, spriteFlag, script, sequence and persist lets the height and persistence reads
   share their actual field base. Together the changes match all 796 bytes and remove both
   barriers. Keep the complete intervening layout rather than expressing persist through
   a raw offset; the view lives in the unit and needs no shared-header change.

233. **A dead subtract the ROM keeps can be the compare of an if whose only store flow kills.**
   CircleWindow_GenerateScanlines (08018F38) computes `subs r0, r3, r0` (radius copy minus
   y) and overwrites r0 at once. `if (savedRadius - p->y > 0) i = 0;` right before loop 1
   (which sets i = 0 again) matched: cse keeps the store because i has other uses, flow
   deletes it as dead, and the branch, now to the next insn, keeps its compare and the
   subtract live through allocation (so the separate `savedRadius` copy also gets its own
   register). No jump pass runs between flow and reload; jump2 then deletes the branch and
   its compare and leaves the subtract. Unlike fact 57 the arms need not be identical, and
   unlike an empty if the first jump pass sees a real store.

234. **A deleted copy of a shared tail can supply the reload choice the ROM made between
   two branches.** sub_081BB904 (SolarBank transfer input) was a spill-rotation holdout:
   `AGBCC_SPILL=16:1` matched, one choice short between its two direction branches.
   Each branch got its own `resetHold: panel->holdFrames = 0; goto blink;` block instead
   of one shared `reset:` label. jump2 cross-jumps the first copy into the second, and the
   deleted copy's reload of the 0x702 offset (r0) still advances the rotation (fact 59).
   When `spill` names a span with no visible extra reload, look for a statement the
   original could have repeated in that span whose copies jump2 merges.

235. **A 16-bit constant above 255 is loaded through a spill register: `ldr r2, =K; adds
   r1, r2, #0`.** In LinkSelection_UpdateParticipantScores (0810BBD4) the absent loop
   `p->points[i] |= -1` on s16 fields narrows the or to HImode, so loop.c hoists an
   HImode pseudo set to -1 (0xFFFF). `*movhi_insn` accepts only constants 0..255, so
   reload loads the literal into a spill register and copies it into the allocated one;
   that reload choice also moves the rotation (the following reload of p took r4).
   A promoted `u16` local is SImode and loads the literal directly, as do `u32` masks
   and inline parameters; `|= 0xFFFF` on the s16 field did not narrow the same way.
   Compare fact 43 (HImode masks and find_equiv_reg).

236. **A copy that gives the losing pseudo a preference moves a higher-priority one off the
   register.** In PileDriver_DrawOverlay (08058BD8) `target` (priority 2376) lost r1 to
   `&currentLevels[slot]` (13333). `s32 mapIndex = target + 1; entry = entries[mapIndex];`
   in place of `target++` gives target a copy preference for r1; global alloc's first
   pass skips registers another pseudo prefers, so the address took r2 and target r1.
   `why` suggests only priority and live-length levers for such a case.

## Survey: random table as a literal address (2026-10-24)

`SCOPE_TRANSFORM=tools/scope/transforms/random_table_literal.py` over every
file that reads `gUnk_0203B400`: of 207 matched files, 170 compile the same
and 37 change, many of which already use a local `table = gUnk_0203B400`,
so the original was not one universal spelling. Over the drafts: 27 better,
51 worse, 38 the same, 1 match. Large wins left to look at: sub_080B2EEC
18 -> 4, sub_081FF454 8 -> 4, SceneActorTarget_FleeAlongRoute 69 -> 38,
Sabata_SpawnBobbingFormation 10 -> 1. Matches that use the literal:
#642, #643 (SceneHud_SelectUpgradeableStat), #644
(SceneEffectSchedule_AddFromScript, with a `scaleUnlessFlagged` inline whose
if/return leaves a label that stops reload's move2add).

## Survey: how much of Bosses is reload rotation (2026-10-24)

`scope spill` on all 60 NONMATCHING boss drafts (22 skipped: over 40
differing insns). Of the 38 searched:

* 2 match exactly by rotation alone: Hresvelgr_InitializeShots
  (`AGBCC_SPILL=5:3`) and Vanargand_UpdateFacingPairAttack (`10:1`).
* 5 shrink a lot: Sabata_SpawnBobbingFormation 12 -> 2,
  Vanargand_UpdatePartSweepingStrike 33 -> 10, Nidhoggr_UpdateFallingAttackEffect
  42 -> 10, Vanargand_UpdatePartSidestep 11 -> 5, HresvelgrEffectPool_UpdateEntry 10 -> 6.
  Rotation is one of their causes; `why all` after applying the shift shows
  the rest.
* 13 shrink a little (1-15 insns), 18 not at all (rotation is not involved).

The search is greedy (one shift per reload, kept if it helps), so "not at
all" is a strong no and "a little" is a lower bound. A rotation shift is a
diagnosis: the C still has to produce the ROM's reload count. In FacingPairAttack
the candidate is line 106: `adds r0, r4, #0; adds r0, #0xa4` is born in reload
yet logs no spill choice (reload reused the insn's own register). If the ROM's
compiler allocated it through the rotation, the state would be one step on,
which is exactly `10:1`. Not tested.

## Live investigations

* **Solved: Hresvelgr_UpdateBoundaryBarrage** (#647, two pins fewer). Scope's
  `why` on the two differing insns said the quotient of `(rawX >> 3) % 512`
  was computed in `x` itself; expmed.c's target rule (fact 12) gave the
  fix, `t - t / 512 * 512`. The helper alternative fixed the quotient but cost
  `px` one insn of life (`life px`: 29 -> 28, the 511 constant folded), which
  moved it ahead of `target` (priority 714 vs 697) and rotated r8/sb/ip.
  With the modulo fixed, the SetHeading pin is unnecessary. Remaining
  concessions, both diagnosed: without the `state` pin, `state` (10 refs,
  life 41) outranks the flags pointer (9 refs, life 44); the pinned
  SetHeading adds exactly the 8 insns (`life state`: 41 -> 49) that flip it,
  via a temporary, a copy and an empty asm per half. Four natural SetHeading
  forms (one expression, inline quantize helpers, a temporary per field) all
  leave `state` at 41. The `aoff` keep-alive: reload evicts the 0x3FF mask
  from r5 and re-places it (fact 13); in the ROM sl is taken because `aoff`
  is live during the mask's life, in the draft it is not (only case 2 reads
  it). Open: what keeps `aoff` live through case 1 in the original.
* **Solved: Hresvelgr_SetCosineScaledVelocity and Hresvelgr_SetSineScaledVelocity**
  (sub_0819C8F8 #648, sub_0819C870 #649; plain C, no pins). One value in r3
  instead of r5, found by `why` in two steps:
  (1) `speed` inherited the table copy's r3 preference at the z multiply
  through the REG_DEAD note order (fact 11); `radius * table` fixes it.
  (2) Then `speed` took r3 in pass 1 of `find_reg` (fact 16): r5 was not in
  use yet because `actor`, which the ROM also keeps in r5, was allocated
  after it (1153 vs 1250). `AGBCC_PRI=22:+98` confirmed it (MATCH), and the
  explainer's arithmetic said `speed` needed 27+ insns of life (it had 24).
  polar's `angle` as `s16` gives that (fact 17): the conversion's RTL counts
  toward flow's lives and is folded away by combine, so the output is
  unchanged except for the allocation (`vs`: speed 24 -> 30, actor 26 -> 28,
  actor now first). Both changes are needed. The original draft had already
  tried `s16 angle` (with an `s8 radius` and odd z index), so the shape was
  close; what the tool added was knowing which property to aim for.
  Without the tool, `const` parameters, the matched siblings' helper idioms,
  a named `speed` local and other operand orders were all tried with no effect.
  The sine twin also needed its own inventory start: gbadisasm left it as a blob.
* **Hresvelgr_GetTravelTarget** (sub_0819C5D4): 8/6 -> 3/3 in plain C
  (`build/scope/drafts/gtt_best_natural.c`, not landed). Facts 18 and 19 fixed
  the `+ 112` placement and the double mask. Left: (a) the ROM loads the
  random table's address before the index update: a `u32 table =
  (u32)gUnk_0203B400;` first in the helper places it, but then the table
  (constant register, half priority) loses r4 to the 1023 mask constant
  (576 vs 789); `AGBCC_PRI=26:+214` leaves only (b); passing the table in as a
  helper argument changes nothing. (b) The ROM copies `out` (r1 -> r5)
  before `actor` (r0 -> ip); RTL generation emits parameter copies in
  declaration order and an inline wrapper with `(out, actor)` does not change
  it. No scope explainer covers either: they are decided at RTL generation.
* **Hresvelgr_SetRandomTravelTarget** (sub_0819C6AC): 9/9 -> 2/2 in plain C
  (`build/scope/drafts/srt_best_natural.c`, not landed). Facts 18 and 19 as
  in GetTravelTarget, plus `add`'s source loaded into a temporary first
  (`target = saved->target;`): the ROM loads it before computing
  `&actor->travelTarget`. With the table-first helper the only cause left is
  the shared one, table vs the 1023 mask (`AGBCC_PRI=26:+214` -> MATCH). The
  levers scope gives: the table with a 4th ref, a life of 18 or fewer (has
  26), or not a constant register (then 1153 > 789). Tried without effect:
  `const u16 *table` local, `table + offset` order, `table += ...` (the
  table set twice kills REG_EQUIV but costs a second load), a named index.
  A `register asm("r4")` pin on the table makes it worse (4/6). Solving this
  helper likely solves both siblings and maybe other callers of the random
  table helper.
* **Solved: Hresvelgr_InitializeShots** (moozilla/boktai3-decomp#641, plain C,
  no pins). The hypothesis below was right except for the constant: it is a
  pre-loop variable `x = 0x708` assigned before `y` and `z`, so it lives
  longest, gets no register, and reload rematerializes it in the loop (choice
  #5 `=1800` -> r0, then `y` from sl -> r1, `z` from sb -> r2, the old #5 -> r3
  as in the ROM). Assignment order matters, declaration order does not.
  Original notes: 4 insns. MATCH with
  `AGBCC_SPILL=5:3`: everything is reload rotation (fact 8). Reload #5 (line
  64, `zero` from r8) gets r1, the ROM r3, so the ROM made extra reload
  choices before it. The likely spot is the inlined `SetPosition`: the draft
  pins `y`/`z` to r1/r2 with `register asm`, so they need no reload. Removing
  the pins turns them into reloads (r0, r1), but the ROM's state is one choice
  further on (r1, r2, then r3), which fits the constant 0x708 being a reload in
  the ROM too. In the draft it is a pseudo from expand (Thumb `movhi` forces
  stored constants into a register), so that would need the pseudo to miss a
  hard register. Open.

* **Vanargand_UpdatePartGroundStrike** (`081B28D8`, 1 insn). ROM
  copies `&p->flags` (gcse copy) before `&p->enter` into r8; the draft's
  explicit `enter` pointer comes first. Dropping the pointer loses r8 reuse
  entirely (fact 2). Open: what C makes `&p->enter` shared yet copied after
  the gcse insertion.
* **Vanargand_UpdateRepeatedPairAttack** (src/bosses/vanargand/Vanargand_UpdateRepeatedPairAttack.c, 1 insn). ROM
  stores `phase` (r5) to `p->timer` in case 0 (line 76); the draft stores the
  call result (r7). `CSE_KEEP=24` (keep `phase` canonical) matches exactly, so
  this is cse canonicity (facts 4, 6, 7). Chain in the draft: at the switch
  compare `phase == 0` the zero class (holding `result`) merges into phase's
  class; `result` lives longer (used as a zero at lines 96 and 104), so
  `make_regs_eqv` makes it head. Literal zeros at 96/104 move the takeover to
  cse2, because cse1 substitutes the known-zero call value there anyway. The
  fully natural form (no `result`, literal zeros, no asm) gets cse1 right
  (`phase`) but cse2 wrong, and differs in 5 hunks (9 insns).
  The ROM's facts: literal `movs r0, #0` at line 88, r7 at lines 96 and 104,
  r5 at line 76, and `phase` reused as the constant 1 in case 1. Consistent
  story: cse1 does not know "call == 0" in cases 1 and 2, cse2 knows it at
  96/104 but not 88. Refusing cse1 jumps into the cases
  (`CSE_NOFOLLOW_JUMP=...:1`) does not reproduce it (it loses other
  knowledge too). Open: what C shape limits cse1's knowledge that way
  (label use counts at cse1 time, mode of the tested value, switch shape).
  With `why` (literal zeros at 96/104): cse1 is right (`phase` heads the zero
  class); in cse2 pseudo 50 (the zero-extended call value, the ROM's r7) takes
  over because cse1 substituted it at line 104 (last use) while `phase`'s last
  use is line 95 (cse1 substituted it for the literal 1). cse1 knew 50 == 0 at
  line 104 because every look at it is in an extended block from before
  `if (result) return` that skips AROUND the `if (p->pending)` block (fact 9):
  path `21A 102A 620N 623T 631T`. Blocks starting after the pending block do
  not know it. So the ROM's cse1 most likely could not skip that block, or
  did not reach case 2 on such a path. Not the path length (5 of 9).

## Paper cuts found in older tools

* step.py misreads functions with jump tables (reported 35 differences where
  there are 2) and takes 8 s.
* check.py prints raw hex when run outside the venv (no capstone).
* agbccsrc.py keyword lookup returns unrelated sections.
* `tools/worktree.sh` does not build scope's compiler in new worktrees: run `sh tools/scope/build_agbcc.sh` once.
* scope itself, fixed (2026-11-01): a knob set in the environment
  (`AGBCC_NOEQUIV=36 scope.py FILE.c`) reached the `-g` compile through
  os.environ but not the fork server's plain compile, which takes knobs only
  with each request. The build's bytes came out without the knob, and scope
  printed "-g changes agbcc's code ... the -g compile MATCHES" for what was the
  knob's effect. resolve_knobs now copies every AGBCC_/CSE_ variable into the
  request, so both compiles see the same knobs.
* scope itself, fixed: `FILE.c insn UID` used to treat `insn` as the function
  name; high registers (sb/sl/fp/ip) were not parsed, which mis-paired ROM and
  draft operands; positional operand pairing reported reload registers as a
  pseudo's home (dispositions now win); "allocated N of M" counted the wrong
  list; the rival explanation claimed an order without checking it.
* scope gaps found on GetTravelTarget: no explainer for expression shape
  decided by fold/expand (reassociation, statement order, parameter copy
  order); `why`'s header line for an inlined insn can name the inline's line
  rather than the caller's; `insn UID` only shows passes that changed the
  insn, so "rtl ... combine (gone)" hides the passes in between.
* First cheap-model trial (2026-10-24): Haiku, given WORKER.md, matched
  Hresvelgr_InitializeRadialOffsets (#650) in about 30 compiles and 5
  minutes. `why` gave the allocation lever (angle needed fewer refs); it found
  the address shape by trying forms. Its complaints, addressed: refs did not
  match any count it could see (now broken down as mentions x loop depth in
  `why` and `life`), compile errors looked like empty output (now
  `COMPILE FAILED` with a C89 hint); open: no shape explainer, no RTL diff
  between two drafts, "no explainer for this pass" for loop and regmove.
* Second trials (2026-10-24), Vanargand_UpdatePartSidestep (868 B, 6 pins,
  11 barriers): Haiku stayed at 9/6 but removed 3 pins for free (by hand:
  hence `pins`); Sonnet, starting from that, reached 5/5 (+3 moved branches)
  with 2 barriers fewer and explained the open `bossArg` r8/r7 question (a
  consequence of where `state` lands; `AGBCC_FORCE=269:7` fixes all but one
  hunk). Sonnet's feedback, addressed: knobs take C names (pseudo numbers
  shift between edits, so a suggested `AGBCC_PRI=428:+871` silently did
  nothing on the next draft); moved branches no longer count as differences;
  gas failing on `asm/macros.inc:1 ... '@'` depending on the `.s` size
  (scope now inlines the macros). Open: an explainer for the copy reload
  makes when cse rewrites an `asm("" : "+r"(x))` input (found via `insn`).
  Takeaway: Haiku is enough for small drafts where `why` names one lever;
  pin-heavy functions need Sonnet or better, and still did not match.
* Codex gpt-6.1-sol (2026-10-24, high effort) on the sidestep: MATCH (#654),
  8 pins / 7 barriers, 76 compiles, 2.07M input tokens (1.999M cached),
  15K output. Path: `why` + `AGBCC_FORCE=bit#2:7` (6 -> 3), `life`/`vs` to
  keep the mask alive through an existing barrier in C, `AGBCC_SPILL=16:2`
  then `AGBCC_FORCE=615:1` for the final address, pins for those, then
  `pins` removed 6 barriers. Its feedback, addressed: `why all`, `pins` and
  the display now print the same `N ROM / M draft (+B moved branches)`;
  `pins` caches identical variants, only tries removals that are free alone
  in its greedy pass (`--all` for the rest; 43 -> 17 compiles here), keeps
  its output under SCOPE_RUN and names the real variant directory. Open:
  explain reload-created copies and output-time splits through their source
  pseudo (insns 1409/1453 had no pseudo or reload record); a concrete lever
  for local-alloc choices (which dying operand it tied to); `life NAME`
  picks an inline helper's variable silently (show every instance with its
  declaration and call site); count the extra compile a named knob costs.
* Sol, second run (phase 3: no new concessions; 114 compiles, 2.86M input
  of which 2.60M cached, 20K output): 15 -> 13 concessions with MATCH (#655;
  `endFlag = 8; endFlag &= flags;` for a regmove operand merge, an inline
  `ScaleSequenceSpeed(weight, speed)` for a local-alloc preference); plain C
  89/75 -> 76/64. Where it got stuck, and the tool gaps: regmove merging
  input into result (losing the ROM's copy; 3 pins) has no explainer; a
  priority the knob confirms (`duration` over `flags`, `state`) found no C
  lever; shape-only differences (an immediate load instead of a mask copy,
  dropped byte extensions) have no confirming knob; misaligned rows can
  suggest misleading register diagnoses; `why all` recompiles per hunk.
* Overnight campaign, label-only drafts (2026-10-24): three queued drafts
  (ContactActorPool_Start, Player_EmitMovementEffects,
  Player_UpdateTetherMovement) compiled to the ROM's instructions with one
  branch landing elsewhere, and scope said that branch "follows from the
  others" when there were none. A worker spent 77 compiles on
  EmitMovementEffects and found the cause by hand (`CSE_NOCANON=50`
  matches). scope now names both targets of a label-only difference with
  their C lines and says loop head (an invariant hoisted in one side only)
  or jump threading (a branch onto a repeated test), and `probe` runs
  rtlprobe's canon / follow / pre searches through scope's scoring:
  `CSE_NOCANON=265: MATCH (pseudo 265 set at line 127, made canonical over
  pseudo 270 set at line 127)` for UpdateTetherMovement in 68 compiles,
  10 s. That gives shape-only differences a confirming knob when the cause
  is a cse or gcse decision; differences from combine or fold still have
  none.
  Worker feedback from the second rounds, addressed: `why` on the moved
  branch still said "the code between differs" (it now says the target is
  the whole difference and points at probe; `why all` says there is no
  insn to explain), and probe's C lines were the call site for every
  inlined set (it now names the inline body line and helper: `pseudo 50
  set at line 24 (in FlagFour, inlined at line 57), 25 (...), made
  canonical over pseudo 55 set at line 13 (in Mask, ...)`). Open: both
  Player functions stay one branch off after ~260 compiles between them;
  every C form that keeps FlagFour's `return 0` out of the tested value
  breaks the layout (16-31 insns), so the ROM's helper differs some other
  way.
* Near-miss failures overnight (2026-10-24): of the drafts that started
  within a few insns and failed both rounds, three are reload rotation
  only (`spill` gives MATCH with one shift: Player_GetSmoothedDirection and
  its twin sub_0823C4B4 `AGBCC_SPILL=6:1`, NidhoggrDuel_OnDamageCollision
  `3:2`); SceneActorControl_UpdateWanderTarget, TickRandomMotion and
  Skeleton_TickDecayingLunge are not. Workers spend 120-190 compiles on
  rotation cases without finding the C that adds or removes one reload in
  the span `spill` names. Open: a search over that span's C (the values in
  high registers it lists, pins there) that reports which edit changes the
  reload count by the needed amount, instead of leaving it to the worker.
  ActorParticles_SpawnWideBurst showed a second reload gap: the ROM has
  `movs r0, #7; mov ip, r0; mov r0, ip; ands r2, r0` and the draft dropped
  the `mov r0, ip` (reload inherited r0's 7 for the `ands`; the ROM's did
  not). It has since matched; inheritance is now logged (`I` records) and
  `why` on an inherited reload names the reload it reuses.
  Its second round matched with one empty barrier after `mask = 7`, which
  confirms the inheritance diagnosis; the plain-C form is still unknown.
  Power_EnterSleep needs an inline `svc #3` (SDK SystemCall), which agbcc
  cannot emit from C: a policy question, not a tool gap.
* Codex gpt-6-luna (2026-10-24, high effort) on Haiku's easy task
  (Hresvelgr_InitializeRadialOffsets, 14/12 from the foundry draft): no
  progress in two runs (11 and 7 compiles, ~0.5M input tokens each, mostly
  cached). It confirmed the allocation diagnosis with the knob (8/6) but
  reverted the shape split because it did not pay off alone, and never tried
  `i * 64`. After run 1 the ref lever lists the counted mentions by line
  (marking shifts) and WORKER.md says to keep changes that do not pay off
  alone; run 2 still stopped early and restored the draft. Luna is not a
  scope worker; Haiku is the cheapest that matched.
* Pin survey (2026-10-24, `pins` over all 878 matched files with
  concessions): 6,303 concession lines (3,976 pins, 2,327 barriers), of
  which 18 were free (landed in #652, one function now concession-free).
  The rest are load-bearing: phase 3 needs a diagnosis per concession. The
  survey found `score()` counting phantom differences when the ROM listing
  misaligns a literal pool (22 files; it now trusts byte equality).
* The shared instrumented compiler was older than its patch (see above);
  the one in the scope worktree also lacked AGBCC_NOPRE until it was rebuilt
  with `tools/agbcc-instr.sh` (150 files, plain and NONMATCHING, compile
  identically to agbcc without knobs).
* scope, fixed: `life`, `vs` and `insn` found no names or records when the
  draft #defines a friendly name to the ROM symbol (records use the ROM
  name; now they fall back to the only function in the dump), and a trailing
  FUNC argument to `life` was read as a variable name; a `sub_ADDR` name that
  the CSV has since renamed raised a KeyError.


171. **Caller saving has a strict reference threshold; a repeated branch tail can cross it.**
   In ParticleGroup_UpdateBouncing, a resource pointer with eight weighted references
   crosses two calls. `CALLER_SAVE_PROFITABLE(REFS, CALLS)` is `4 * CALLS < REFS`, so
   it cannot use caller-saved r3 and instead takes r8. Splitting the presentation
   fallback into its two paths, repeating the resource-reading tail, and jumping to
   one existing join label gives ten references. Allocation can then use r3, and
   jump2 shares the repeated tails back into the ROM instructions. This removed
   the resource barrier. A priority-only explanation misses this eligibility gate;
   inspect both reference count and calls crossed before trying allocation order.


172. **A changed consumer register can be a deleted conversion, not allocation.**
   ImpactParticleGroup_UpdateFrozen's PRE reaching byte is r3. The ROM converts it through
   `lsl r0, r3, #24; lsr r0, r0, #24` before comparing r0 with 8. Combine removes
   that pair in the ordinary draft and compares r3 directly. `AGBCC_COMBKEEP=104`
   (the left-shift result in the saved draft) restores an exact match. `why` now
   recognizes deleted SI left/logical-right shift pairs for byte/halfword conversion,
   suggests COMBKEEP for that definition, and suppresses misleading allocation advice
   for the original pseudo. This knob confirms the pass; the ordinary C form that
   preserves this particular conversion remains open in the holdout notes.

173. **A spill slot can belong only to a standalone USE, with no machine load or store.**
   In the barrier-free split-half-table draft of sub_08014CA4, combine folds the
   table construction but leaves `(use (reg 94))` for its old input (fact 48).
   That input has no executable operation left in lreg, yet remains live across
   earlier calls and gets sp+0x20. Every body instruction otherwise matches;
   the frame grows from 0x20 to 0x24 and shifts the incoming stack arguments.
   `scope frame` now compares flow and lreg and identifies such slots instead of
   reporting only an unnamed spilled value. It requires a real earlier operation
   and only standalone USEs afterward; surviving SETs, CLOBBERs, or operand uses
   disqualify the diagnosis. Zero initialization removes this USE but restores
   constant equivalence and changes allocation, so it is not automatically a fix.

174. **Reuse a completed input for split-half table construction to avoid its unused spill.**
   The extra USE-only slot in fact 173 disappeared when a typed union first held
   the loop bound: `input.count = count; if (i < input.count) { ... }`. Inside that
   arm, assign `input.random.halves[0]` and `[1]`, then read the table through
   `ParticleRandom_GetTable(&input.random)`. The old input now comes from an
   existing, defined count value instead of a new uninitialized pseudo. The half
   stores still prevent the table's constant equivalence. This removed all three
   initialization-barrier operands from sub_08014CA4 with a stock 704-byte match.
   A zero or aggregate table initializer instead restored constant equivalence;
   direct repeated reads of the union prevented the half stores from combining.
160. **A value-less success return preserves the last call's hard r0 even when failure returns zero.**
   In `InteractionPrompt_CheckRemaining`, `return angle` made Math_Atan2's result
   a global pseudo, while local-alloc had already assigned later temporaries to r0.
   `u32 direction = (((u16)Math_Atan2(dx, dz) + 112) >> 5) & 7;` followed by
   `if (accepted) return;`, and a failure path that calls SetState and returns 0,
   keeps the call's hard r0 live across the accepted path. Its narrowing copy and
   every later temporary take r1-r5 as in ROM. Both the angle pin and copy barrier
   disappear. A goto to a fall-through function end compiles identically. This is
   fact 95 with mixed explicit and unspecified returns, rather than no return
   statements anywhere in the function.
220. **Separate cursor increment and masking to keep one local-alloc death.**
   `index = (index + 1) & mask;` expands through a temporary, so flow marks
   the old cursor dead before each reassignment. With four draws, the cursor
   has four deaths and local-alloc rejects it even though it stays in one block.
   `index += 1; index &= mask;` keeps one continuous life and one death. In
   TetherRing_EmitParticle (08051A8C), this moves the cursor from global
   r7 to local r1 and restores the table, pointer and mask allocation: the
   pin-free draft drops from 52/48 differing instructions to one missing copy.
   Nine pins can be removed from the matching partial. `sp_split_masked_update`
   offers the rewrite for unsigned word locals and independent masks.

221. **A literal mask in a halfword field expression can retain a copy from a high register.**
   In TetherRing_EmitParticle (08051A8C), `sample &= mask; p->position.x = base + sample - 127;`
   with a word `mask = 255` sets and reads the shared mask in SImode. Reload inherits the low
   register used to set r8 and omits the ROM's `mov r6, r8`. Writing
   `p->position.x = base + ((sample >> 4) & 255) - 127;` makes the constant HImode and uses it
   through an SImode subreg. The mode mismatch prevents inheritance, and the copy survives.
   This removes the final pin and both barriers after fact 220's cursor rewrite. A narrower
   mask variable alone does not do it: promoted scalar locals still expand in SImode.
   `why all` now recognizes the missing inverse copy from matching pre/post-reload RTL,
   distinguishes it from a copy removed after reload, and records the mechanism in its JSON summary.

222. **Keep a halfword preincrement inside its cadence test before introducing a helper.**
   `if ((++object->particleFrame & 7) == 0)` retains the full halfword mask and
   its copy to a second register. Separating the increment, store, return and
   mask through a word-returning helper gives cse a different promoted value;
   the constant copies fold, and reload uses a different spill register. In
   TetherRing_TickActive (08051BD8), the direct expression recovers both
   mask copies and the entry-script address calculation, removing four pins
   and five barriers. The same form removes two pins and three barriers in
   TetherRing_TickRise (08051CB4). TetherActor_UpdateLockedShake's direct
   cadence test was the matched relative that identified the source form.

223. **A halfword-returning arithmetic helper can keep an offset together before a later add.**
   `destination->y = (limit - height) * 171 + offset + worldY` lets expansion
   associate the narrow offset/world addition before adding the product.
   `destination->y = SegmentOffset(limit, height, offset) + worldY`, with
   `static inline u16 SegmentOffset(...)`, preserves the product/offset group
   through inlining. WarpCircle_UpdateSegments (08052418) also needs the
   world-height pointer computed before the first helper call; that changes
   reload's first choices and recovers every later arm, removing 41 concessions.
   WarpCircle_InitRisingParticle (080521DC) similarly matches with a u16
   helper returning `768 + (u16)particle->position.y` before adding the random
   byte. The u32/s32 return forms lose a constant copy; a direct field expression
   has the correct shape but different local allocation. Helper return width
   is a semantic expansion boundary even when the final store truncates too.
180. **A local duration initializer can stop equal constant sets from hoisting together.**
   CentipedeBody_RefreshDirectionalAnimations has three ones: the status test, the
   first flip test, and the zero-duration fallback. loop.c combines their
   movables (13 x 3 x 13 >= 254), moves one outside the segment loop, and
   consumes a high register needed by the offset. Writing the fallback as
   `u16 duration[] = {1}; state->duration = duration[0];` keeps it local and
   gives the ROM allocation and frame. With a separate second-flip sprite
   view, the playback then matches without its three pins and barrier.
   A zero initializer on the control unions does not have the same effect;
   the initializer must separate the fallback one from the invariant group.
210. **A locally tied pseudo may be logged only under its quantity head; its G record is not
   evidence that global allocation chose its register.** In PileDriverRig_TickApproachSubject
   (0805A044), `originOffset` (pseudo 30) dies in the address add (pseudo 186), and local-alloc
   puts both in r2. The L trace records only quantity head 186 (`address`), while G also lists
   30 with a hypothetical global priority. Treating that G row as the decision suggested
   ineffective `AGBCC_PRI=30`/`AGBCC_FORCE=30` probes: the local quantity's knobs use its head.
   The lreg dump explicitly says `Register 30 in 2` and `Register 186 in 2`, and the address
   add carries `REG_DEAD` for 30. Scope now joins these dying-operand ties only when the
   connected component has one recorded local head, gives members that quantity's record,
   and resolves named allocation knobs through the head. Two separately recorded quantities
   or an operand without a death note are not merged. `AGBCC_FORCE=address:3` changes the
   actual placement; it diagnoses the local tie but does not match the whole function.


175. **A save/step join can preserve a round-trip pointer copy, but its incoming values
   must not all be copies of one pseudo.** ImpactBurst_Create has `saved = a;
   a = saved` at animation setup: the ROM copies r4 to r8 and immediately back. With
   ordinary locals, jump2's delete_noop_moves removes the second copy (fact 81).
   Giving type 5 its own `saved = first; goto stepAnimation;` path, and letting the
   other arms join at `saveAnimation: saved = a; stepAnimation: a = saved;`, creates
   the needed join. The default call falls into saveAnimation, so flow's USE 0
   also prevents it from absorbing the type-5 call tail (fact 39). This removed
   the saved-state barrier while the old pin remained.
   Removing that pin still needs the type-5 pointer `first` to be a separate
   branch-local variable. If all arms use the same `a`, GCSE copy propagation
   changes the step helper's `state = saved` back to `state = a` across the join;
   the register copy disappears before allocation. Separate incoming pointer
   definitions prevent that propagation, and the same join then removes the pin
   with a stock 1176-byte match. CSE canonicalization and PRE knobs do not diagnose
   this GCSE copy propagation; compare addressof and gcse dumps directly. The two
   independent call-tail barriers remained after this partial match.

224. **Duplicate command loads across animation arms, but mask their result after the join.**
   LootDeposit_CreateFromScript's ordinary playback helper first differed by 55/55,
   mostly because its command pointer was allocated after the long-lived actor pointer.
   Loading the next command in both the reverse and forward arms raises the command
   pointer's reference count before jump2 merges the copies. Keeping the mask in those
   arms left `ands r1,r0; strb r1`, where ROM uses r0. Assigning the loaded command to a
   word local in each arm, then masking that joined value with
   `DisplaySequence_MaskCommand(word, 15)`, restores the operand tie. The script-argument
   loop also needed a normal do loop: its goto form swapped the index and destination
   registers. Together these forms remove all five pins and the timer-mask barrier,
   with no duplicated machine code or extra loads.

225. **A byte cast at a call can move argument preparation before the stack argument.**
   Collectible_StartDeath was two instruction-order differences from a match after
   adopting DisplaySequence_StepSprite. `Anim_SetSequence(state, data, a, b, 0)` copied
   a/b into r2/r3 after storing the fifth argument and moving state into r0; the ROM
   copies them first. `(u8)a, (u8)b` at the call restores that order without extra
   instructions. Both values come from a small switch (a = 0/3/5, b = 0/1), so narrowing
   is exact. Declaring the locals as byte/halfword values alone did not do it; ordinary
   wrapper helpers and a struct argument also left the two differences. Masks with
   255 or 65535 added instructions, so do not substitute those for the cast blindly.
211. **An inserted two-address operand copy is not a logged dying-input tie.**
   In SceneInput_TickChoice (0805E1D0), cse changes the first AND from
   `accepted & keys` to `keys & confirm`, where confirm is the known constant 1.
   Regmove inserts a new copy `accepted = keys` immediately before the AND.
   A later logged tie at the cancel-key test mentions keys too, but does not
   explain this copy: AGBCC_NOTIE on either AND leaves the first copy unchanged.
   Scope now recognizes a newly inserted adjacent copy whose destination becomes
   the operation's two-address input, before searching for logged ties involving
   the same registers. Existing copies, label-separated copies and copies of a
   different operand are not treated as this evidence. Inspect cse operand order
   and narrowing modes here; a later tie's allocation advice is a false lead.
226. **A `for` loop's entry test changes what gcse PRE and cse2 do right after the loop.**
   In Skeleton_TrySelectRetreatCell (080B77D0) a probe loop steps by a width read
   through a global (`next += MapWidth()`), and the code after the loop reads the
   width again (`chosen = next - MapWidth()`). Written `do { } while (i < steps)`,
   the block after the loop has one predecessor, so gcse PRE replaces its
   literal-pool load with a reaching register it sets at the loop bottom (an
   extra `adds r0, r1, #0`), and with PRE off cse2 folds the whole second read
   into the in-loop value. Written `i = 0; for (; i < steps; i++)`, the entry
   test is an edge into the block after the loop that lasts through gcse and
   into cse2; neither pass touches the second read, loop hoists its address as
   its own constant, and reload inherits the register the loop body just
   loaded (no second pool load; the ROM's branch into the middle of an
   identical tail is the sign). When the ROM recomputes something right after
   a loop that the loop body just computed, try the other loop statement
   before any allocation theory.
227. **loop.c hoists an invariant only when `threshold * savings * lifetime >= insn_count`; helper types move the count.**
   In sub_080AA688 the ROM recomputes `&trail->activeCount` on every iteration and
   every plain draft hoisted it. `AGBCC_LOOP_TRACE=1` prints the numbers per
   candidate (stderr.txt in the scope work directory): threshold starts at 13 on
   Thumb in a loop with a call and drops by 3 for each invariant already moved in
   that pass; the second loop pass starts at 13 again with a smaller count, since
   the first pass replaced the multiply chains with giv increments. Here the
   address had savings 1 and lifetime 3 (39) against 37 insns. The count is RTL
   insns at loop time, including ones combine and flow delete later: byte
   conversions of a `u8` helper parameter, a `u8` local and a `u8` return, and
   dead giv increments. The matching form was the flag test as
   `u8 hasFlag(segment, u8 mask)` behind `isRemoved`, three insns more than the
   `u32 mask` form and invisible in the output. `AGBCC_NOMOVE=uid` confirms the
   hoist is the only difference before searching for the form.
228. **cse decides which of two equal registers survives by where each is last used (make_regs_eqv).**
   At a copy `p = actor`, cse rewrites later uses in the same extended block to
   the class head. The older register stays head unless the new one (a) is used
   past the end of the path cse is walking, or was first used before the path
   began, and (b) has its last use (by insn order in the function) after the
   older one's last use; then the new register becomes head and uses of the old
   one are rewritten to it. Uses in later extended blocks keep the register the
   C names. Three consequences used so far:
   * A copy whose uses all sit in the copy's own path is folded away (the
     "plain local copy is deleted" symptom). To keep it, give it a use past a
     join, or make its last use the function's last use of either.
   * Two variables that hold the same pointer are different expressions to gcse
     PRE. In Hresvelgr_UpdateTurningCharge (0819FC34) each switch case starts
     with `p = actor` into one function-scope `p`; the second `p->flags |=`
     is then `(p + 0x9c)`, not the first site's `(actor + 0x9c)`, and PRE leaves
     both computations in place (the ROM's two `adds r1, r5, #0; adds r1, #0x9c`).
   * The two share one hard register only when the old one dies at the copy:
     global-alloc records a conflict when the old one is still live after it.
     One copy placed ahead of the switch failed for that reason: the path from
     that copy reaches the new register's last use, cse rewrote those last uses
     back to the old register, and the two then overlapped (an extra r7).
   * cse runs twice, and gcse copy propagation sits between the passes, so the head can
     change and change back. In LinkScorePanel_SetRowNumber (0810FDDC) the ROM's flag arms read a copy of
     `base` (`mov r1, sb` before the compare) while the glyph call reuses the arms'
     `base << 1` through PRE. cse1 keeps the copy in the arms. gcse cprop rewrites the arms
     back to `base` (the copy is available at their start), so PRE sees one `(ashift base 1)`
     and shares it. cse2 then puts the copy back into the arms, but only if the copy's last
     use (by insn order) comes after `base`'s. A dead modification after the last use of
     `base` does that: flow deletes it only after cse2. The match reuses the `row` parameter as
     the copy (`row = base; ... row++;` at the end). The parameter's entry copy from r1
     gives it the r1 preference that global alloc honors. gcse cprop also does not cross a
     loop: copies set before a loop reach no use after it (its availability is a minimal
     fixpoint), so the copy has to be made after the loop.
229. **A parameter copy the ROM keeps in a second register comes from cse rerunning the first block once per path, with last-use data from before the pass.**
   The symptom is `adds rA, r0, #0; adds rB, rA, #0` at entry with both
   registers read later, one in the early code and one in a tail
   (Hresvelgr_PlayDescent 081A09C4, WoodenCrate_ReactToHit 08100144; 457 ROM
   functions open this way). Four facts decide it.
   * cse walks every path from a start insn, longest first as it finds them
     (each conditional jump is TAKEN when its label has one use and follows a
     barrier, else skipped AROUND when the skipped block has no label, else
     fallen through), then again with the last followed jump not taken. The
     `.cse` dump lists them: `;; Processing block from 1 to N`. The first block
     is rewritten in every run.
   * REGNO_LAST_UID is from the reg_scan before the pass. A run that rewrites a
     tail from the copy to the parameter does not move the parameter's last use,
     so a later, shorter run still sees the copy as "used past the path, and
     last" and makes it head for the early code. Result: early code in the copy,
     tail in the parameter, although the C names them the other way round.
   * When the copy becomes head and the insn before it is the parameter's own
     `p = rN`, cse swaps the two sets (`copy = rN; p = copy`). That needs the
     copied parameter to be the last one declared; with another parameter after
     it (PlayDescent's `tick`) the order stays `p = rN; copy = p`.
   * gcse copy propagation does not undo it. `compute_cprop_data` passes the
     transparency bitmap where the altered one belongs, so a copy is available
     only in blocks all of whose predecessors hold the copy insn itself.
   So the C is a plain typed copy at the top (`struct T *actor = p;`), the early
   code written with `p`, the tail with the copy, and control flow whose first
   path from entry reaches the tail. What changes the paths is the statement
   form, not the registers: PlayDescent needed its body as an inline ending
   `if (y > floor) return 0; ...; return 1;` under `if (!Body(p) && ...) Tail(actor)`;
   WoodenCrate needed its shake as an inline called from two branches
   (`if (a) Shake(p); else if (!b) Shake(p); else if ...`), which jump2 merges
   into the one copy the ROM has, where `if (a || !b)` sends the first path into
   the shake block and the copy swallows the parameter. A copy that only folds
   at combine (`(u8 *)p + x - x`) reproduces the bytes and is a quick test that
   this is the cause; it is not the form to land.
230. **A zero the ROM loads at a join and then stores many times, while a neighbouring zero store loads its own, is a variable assigned 0 in every arm before the join.**
   WirelessGameItems_UpdateItemMerge 08039CB0 clamps a count, then stores
   `target->count`, `target->pendingFlag = 0`, and clears five fields of `p`;
   the ROM has `movs r1, #0` at the clamp's join, `movs r0, #0` for pendingFlag
   alone, and r1 for all of `p`. Four facts decide it.
   * A literal 0 stored to a byte member takes cse's newest zero register of a
     wider mode (HImode first, then SImode: `src_related` in cse_insn), so with
     everything constant pendingFlag reuses the first zero and the stores after
     a halfword store move to that store's own HImode zero. Local `u16`
     variables and inline parameters are SImode pseudos, so types do not change
     this.
   * A variable set to 0 in each arm (`if (v > 10) { v = 10; z = 0; } else { if (v < 0) v = 0; z = 0; }`)
     is not a constant to cse1 or cse2 after the join. Stores written with `z`
     keep `z`; a literal 0 between them finds no zero register and loads its
     own. jump2 cross-jumps the arms' loads into one at the join.
   * The member store before the literal one must not make a zero itself:
     `p->count = v` reads the old byte and builds a mask zero first (fact 63),
     which then sits in r0 across `v`. Through a `u8 *` the store is plain.
   * reload_cse deletes the fall-through arm's `z = 0` when the same hard
     register already holds an SImode 0 (here the earlier block's zero), and
     the arm then jumps past the shared load. It forgets everything at a
     CODE_LABEL. A test combine folds (here `if (count < 0) count = 0;` on a
     sum of two bytes) is deleted after cse2 but its label stays until jump2,
     which is enough. `u.i.greg` shows the deleted insn as NOTE_INSN_DELETED.
   The per-arm zero and the dead test reproduce the bytes with no counted
   concession; whether the original had them as written or as a clamp helper
   with a second result is not known.

231. **A constant pointer whose register loses to a neighbour by a factor of two has had its live length doubled by REG_EQUIV; a constant that combine forms, not cse, is not doubled.**
   `update_equiv_regs` (local-alloc.c) turns a REG_EQUAL note on a register
   set once from a constant (`table = gRandomTable`, a hoisted `0x3FF`, an
   address literal) into REG_EQUIV and doubles `REG_LIVE_LENGTH`, so
   global-alloc's priority, `floor_log2(refs) * refs / live * 10000`, is
   halved. Such a register lands in a lower-ranked hard register than the
   ROM's, is evicted by find_reg, or gets none and is rematerialized; the usual
   cure was a `+r` barrier or a pin on the table. The note comes from expand
   and from cse (cse_insn adds one whenever it folds a source to a constant).
   combine adds none. So an address that cse1/cse2 cannot fold and combine can
   becomes a plain `(set (reg) (const_int))` with no note, keeps its real
   length, and still assembles to the one `ldr =0x0203B400`. combine folds two
   things cse does not: nonzero-bits algebra and mask chains on an unknown
   value. Two forms that match:

   ```c
   /* sub_080399F4 (Item_Place): an always-zero term; no stack slot */
   const u16 *table = (const u16 *)(RANDOM_TABLE_ADDR + (p->shakeTicks >> 8));

   /* sub_0801404C: include/engine/math/monster_particle_random.h; one 4-byte stack slot */
   union ParticleRandomTableSource source;
   const u16 *table;
   source.halves[0] = (u16)RANDOM_TABLE_ADDR;
   source.halves[1] = RANDOM_TABLE_ADDR >> 16;
   table = ParticleRandom_GetTable(&source);
   ```

   The first is a `u8` member shifted right by 8 (`|` works as well as `+`);
   the byte load dies in combine. In the second the address-taken union makes
   each half store a read-mask-or on fresh temporaries of an uninitialized
   word, which only combine reduces. It leaves the union's slot in the frame,
   one per inlined copy: right for 0801404C, whose ROM frame has it, and 8
   bytes too many in 080399F4. Variants that fail, and why: zero-initializing
   the union first, `u32 base = 0x02030000; base + 0xB400`, and an inline
   `(const u16 *)(0x02000000 + offset)` all fold in cse (note, doubled);
   `table = source.table` without the address keeps one user register through
   four sets and never folds (`.word 0x02030000` in the pool); the union
   inside a helper inlined below another inline also stays unfolded;
   `(u32)gRandomTable` halves are a symbol and compile to real shifts;
   `gRandomTable + (byte >> 8)` folds early. Build the table outside the loop
   and once per scope (in 080399F4 in Item_Place, passed to both
   Item_NextRandom calls, which is where the ROM loads it).
   Check in `u.i.lreg`: the table's set must have `(nil)` notes, not
   `REG_EQUIV`. `scope.py A.c vs B.c FUNC` prints refs, live and priority; a
   `live` twice the span between first and last use is the doubling.
   ParticleGroup_UpdateBouncing 0801404C: doubled, the table has 7 refs over
   576 and loses sl to the hoisted `-256`; undoubled it is 7/288 = 486 against
   the sprite pointer's 7/287 = 487 and the constant's 9/568 = 475 (itself
   doubled), the ROM's order. Ref weights to tune the other side of a near
   tie: a mention outside loops counts 1, inside a loop 2, inside a
   `do { } while (0)` macro in a loop 3 (`ParticleRandom_ReadSample` 3 per
   site, the inline `ParticleRandom_ReadDirectSample` 2). The converse holds:
   a register the ROM ranks low or rematerializes wants the plain constant.
   Related: with `#define gRandomTable ((u16 *)0x0203B400)` cse folds the
   address into each `(plus reg const)` and loop.c has nothing to hoist; the
   extern from `ram.h` stays one register that loop.c hoists.
   Both forms are free of counted concessions but are chosen for their
   effect; what the authors wrote to get a note-free constant is not known.

`SCOPE_AGBCC=PATH` runs scope with another compiler build, for example a scratch copy of
`build/scope/agbcc/gcc` with a what-if knob that is not in the shared patch yet.


237. **Branch-local symbolic constants can give a joined value the preference that priority cannot.**
   In Debris_Spawn (08012B34), the shared dead RNG origin has three references over
   a long span and cannot naturally outrank angle. Each direction arm instead uses
   `u32 origin = (u32)&gHeapHead + RESOURCE_REGISTRY_ENTRIES_ADDR;`, draws its angle,
   then sets `sampleOrigin = origin`. The distinct sources are local to their arms
   and occupy r3. The copies survive CSE, so global.c's set_preference and
   prune_preferences reserve r3 for the joined origin and give angle/speed r4/r5.
   Numeric 0x0403B714 folds the copies and loses the preference. No artificial late
   uses or initializers are needed. Keep only the first later sample relative to
   the origin; direct subsequent draws avoid extending it across calls.

238. **A normalized inline result can retain both a byte snapshot copy and its later extension.**
   ImpactParticleGroup_UpdateFrozen (08014330) needs `ldrb r0; adds r3,r0` at the loop top
   and a zero extension of r3 at the later test. Plain field reads get the snapshot
   from PRE but combine removes the extension (`AGBCC_COMBKEEP=104` diagnoses it).
   `s32 type = g->type; if (type < 0) type = -1; return type;` in an inline, assigned
   to the caller's cache, matches. The impossible negative arm contributes unknown
   bits when combine first computes reg_nonzero_bits; its branch then disappears.
   Copying before normalization loses the initial r0-to-r3 copy, whereas copying
   the normalized result afterward keeps it. The redundant range guard is an
   allocation-only form to review during phase 4.

239. **Bit-clearing a known-zero mask can defer a symbolic constant until combine.**
   GameState_SelectRamBase (0821B084) uses
   `(u8 *)((u32)gGameStateStorage & ~(timer >> 16))`, with timer loaded from a u16
   hardware register. It keeps the RAM symbol while making its value unavailable
   to CSE; combine folds the known-zero mask. Symbol-plus-zero and symbol-or-zero
   do not reproduce this behavior. The form preserves the ROM base-plus-offset
   operand order without a pin; like the numeric forms in fact 231, its wording
   was chosen for allocation and needs phase 4 review.


240. **A late owner identity can prevent PRE from creating array-base spills.**
   FragmentGroup_SpawnRadial (08014CA4) computes initialized/enabled array bases
   inside the particle loop. With ordinary unpinned `base->initialized[i]` and
   `base->enabled[i]`, PRE creates invariant base+32/base+44 values and spills both;
   the draft differs in 84 ROM instructions. Index through
   `(struct FragmentGroup *)((u32)base + (base->active >> 8))` at those two sites.
   CSE/PRE cannot fold the byte-derived zero, while combine does, leaving the ROM's
   per-iteration addresses and all register decisions. The numeric random table
   can then use the fact 231 byte-zero form instead of an address-taken halves
   union. ParticleGroup_SpawnBouncing (08014634) also needs its fact 231 constant
   inside the inner setup block, where a byte zero avoids the union's extra live
   span. These identities are allocation-only phase 4 review items.

241. **An impossible signed-negative normalization can preserve two copies until jump2.**
   FadingParticleGroup_Update (08016118) needs a byte loaded in r0 followed by
   independent copies to r1 and r2. Plain `compare = raw; time = raw` lets CSE
   remove the first copy. A known-zero addition preserves it until combine, but
   regmove's optimize_reg_copy_1 rewrites the later time copy to use compare, then
   the allocator shares compare with raw. Instead use `raw = *life; compare = raw;
   if ((s32)raw < 0) raw = 0; time = raw;`. In this function the branch survives CSE;
   combine replaces its test by an unconditional jump because the current value is
   a zero-extended byte. The unreachable assignment, branch and join remain through
   regmove, and the join retains both values in its live set. Jump2 deletes the
   unreachable arm after allocation. This is not a generic tautology recipe:
   `raw > 255` leaves a real compare in this compiler. The signed range guard is an
   allocation-only form. A separate self-assignment of the motion pointer through
   a byte-derived zero preserves the gravity reload without a memory barrier.

242. **Check reload retries before extending any live range to exclude a register.**
   Hresvelgr_UpdateBoundaryBarrage (081A0BC8) had two changed MOVs on removal of
   a provably zero term. An older diagnosis tried to extend the unrelated palette
   constant over the random mask. In the natural match that constant has exactly
   the same references, length and conflicts as in the failing draft. Instead,
   the table loses a symbol equivalent, moving from 3/52 to 3/26 and beating
   the mask's 3/38 for r5. The mask goes straight to ip and the table retries.
   Use `why` on the first wrong move, then `inverse` to check both final homes.
   [Hresvelgr controls](../../notes/hresvelgr-motion_2026-12-12.md) include the
   two-line deletion and the common Random_NextSample source fix.

243. **Equivalent source tails can tune global priorities before late jump sharing.**
   Centipede_AlignSegmentsToTerrain (080AA8C4) needs its y-store induction
   pointer above the slope helper's position pointer. Two separate failed ascent
   tests with identical fallback stores raise the y pointer's references from 15
   to 17. Actual byte-sized attribute/kind locals slightly extend the competitor;
   jump2 merges the stores back to the exact ROM. MovingPlatform_RegisterFollowCells
   (08101B1C) similarly uses five explicit early-release returns: the object gains
   references 12 to 16, moving above width/index, while a halfword flags snapshot
   increases its live length enough to keep it below the row pointer. Measure both
   sides of the tie; increasing priority without checking the next competitor can
   choose a different wrong register. Repeated equivalent tails and temporary reuse
   are allocation-only wording to review in phase 4.


244. **Check the address expression behind invariant loads before tuning loop moves.**
   Hresvelgr_EmitFacingMotionBurst (0819BB18) needs the random-index address
   after the reverse-counter initialization. An older draft used a complemented
   union and a halfword-built offset to produce four first-pass invariant moves.
   They dropped the movement threshold from 13 to 1, deferring the address
   until pass two. The ordinary Random_NextSample table derived from the EWRAM
   layout produces all 416 bytes without either construct. Keep the actual
   preliminary target calculation. All three of its stores are present in ROM.

245. **Post-call USE counts can either prevent or enable late cross-jumping.**
   ImpactBurst_Create (080154EC) needs three whole animation-call tails,
   while jump2 wants to share their identical final arguments and call. A pointer
   union with byte/halfword views, an impossible signed-negative clamp, and a
   bounded zero-offset read preserves a post-call USE. One arm has one USE and
   another has two, so jump2 cannot merge the calls. The narrowed reads themselves
   emit no instructions. Centipede_UpdateRetraction (080AB968) needs the
   opposite: four equal Advance paths must merge after allocation. Give all four
   the same post-call USE tail, using one caller-owned pointer union. This prevents
   the second basic-block pass from adding a unique fallthrough USE0, and jump2
   merges the paths while preserving their earlier absolute-value calculations.
   These unions, guards, identities and trailing dead reads are phase 4 candidates.

246. **A changed constant load may be reload rematerialization, not changed CSE sharing.**
   Vorn_UpdateDefeat (080AEE08) has separate visible loads of one at its final
   state stores. Both the original and unwrapped source share that constant in
   CSE. The original statement wrappers raise its reference count so local
   allocation chooses r4; reload spills r4 and rematerializes one at the stores.
   Without the wrappers it can keep the constant in r5/r6. Reuse the existing
   completion-state scalar in all three final calls instead: its global lifetime
   recovers the rematerializations without private wrappers. Check the local and
   global dumps before treating a new load as evidence of a missing CSE fence.

247. **Independent late-zero self-assignments can replace macro reference weights.**
   Vorn_UpdateDefeat's spark kind, spread and origin need a precise local order
   before the global random-table value evicts one local. After the first spawn,
   self-assign each through a different masked zero, such as `(actorWord & 255)
   >> 8`. Flow retains the read/set references until combine erases the identity:
   kind/spread/origin have 9/11/9 references and the ROM allocation follows.
   The zero expressions must remain independent. Reusing the same masked zero
   lets CSE share it; combine reduces the common definition to zero but leaves
   six real operations on its multiple users. Distinct masks 255, 31 and 127
   with their corresponding shifts let each whole expression fold. These three
   identities and the reused scalars are explicitly allocation-only wording.

248. **An impossible definition can adjust weighted references without an extra read.**
   TargetRegistry_FindById (0815F5B4) loads a halfword ID before comparing it with
   the requested ID. `if ((s32)entryId < 0) requestedId = 0` survives long enough
   to add a loop-weighted definition, raising requestedId from three references
   to five. Combine deletes the condition; a narrowed pointer identity adjusts
   its live length to 31 and priority to 3225, between competing flag priorities
   3333 and 3125. Sabata_SpawnImpactDebris similarly retains a read/set of its sine pointer
   under an impossible negative masked-radius test, raising references from six
   to ten. Its delayed symbolic base avoids early hoisting and REG_EQUIV doubling;
   a narrow zero extends the heading to the same priority 12000, so declaring
   sine first settles the pseudo-order tie. All are phase 4 allocation-only forms.

249. **Separate semantic lifetimes before tuning a rounded quotient's register.**
   Hresvelgr_EmitFacingMotion (0819BCB8) reused one direction scalar for unrelated
   vector and later facing computations, making a quantity too competitive.
   Separate those values, keep the symbolic RNG origin, and use a constant-first
   second polar mask. The final quotient still differs: an explicit negative
   rounding bias followed by `q >>= 10; q <<= 10` preserves its copy and both
   shifts in one pseudo, whereas a nested shift expression chooses r0. The
   sampled quotient is nonnegative and combine deletes the bias guard. A forced
   r1 diagnostic confirmed the last decision before the ordinary rewrite matched.


250. **A reused union can carry a hard-register preference between disjoint lifetimes.**
   MessageWindow_Initialize needs the completion callback in r1 instead of r0. Use one union
   for the earlier wait-field address and the later callback. A dead callback
   read beyond the mode switch makes the union canonical across the CSE block,
   preserving both definitions in one pseudo. Its first lifetime overlaps the
   wait constant in r0, so the later callback naturally gets r1. A one-field
   wait view preserves the original field-store expansion. The union, typed view
   and dead read are allocation-only forms; the 948-byte stock result is exact.

251. **A bounded dead arm can admit a low register into reload's spill set.**
   PlasmaCannon_ApplyHitReaction (0820EE34) needs r3 available for the health loads.
   Reuse the input parameters for the response bits and destination first. After
   loading maximum health, widen the unsigned health halfword into `raw` and use
   `if ((s32)raw < 0)` around two additional signed field reads. Combine removes
   the test, but the unreachable reads request r3 while r0/r1/r2 are occupied.
   Reload admits r3 before jump2 deletes the arm. All 424 bytes match; the
   parameter reuse, guard and dead reads are allocation-only phase 4 items.

252. **An undoubled table still needs enough references to win its loop register.**
   SpiralBurst_InitParticles (08234540) first forms its symbolic table with
   `(u32)gRandomTable & ~(phase >> 8)`, where phase is a byte. This preserves the
   required table copy without REG_EQUIV. Two in-loop self-identities using
   independent zero masks then give table 19 refs / 156 live / priority 4,871,
   ahead of sprite 4,444 and burst 3,657. The original five direct random draws
   must remain: inserting a sample macro changes the fourth draw's regmove tie
   and the final small mask's mode. The late constant and identities are
   allocation-only; the 428-byte stock result is exact.

253. **Resolve equivalent-pointer penalties, equal-priority order and late conflicts separately.**
   Spider_UpdateWanderGoal (080A4018) first needs symbolic bit-clears to remove
   REG_EQUIVs from its random table, cursor and mask. Declaring the goal pointer
   before the mesh resolves the remaining equal-priority ownership; an s16
   route result lets the input win its register. Finally, independent late zeros
   in the real flag test retain mask/cursor references across the branch.
   Their priorities become 685 and 659, giving sb/sl. These width, order and
   identity choices are allocation-only; the full 15,172-byte spider unit matches.

254. **A deleted register load can explain both a saved high register and a later scratch choice.**
   WirelessGameMenu_InitEquipmentChoices (08038448) saves sl although its final
   body does not use it. The shared RNG computes its table address from the
   EWRAM layout. One intermediate crosses a call and gets sl. Its hoisted
   definition still consumes r3 during reload, so the next load of the
   random-index address gets r0. The definition then disappears. A fixed
   numeric table removes both effects (8/8). This explains the old match
   with a dead Mod call and stores, all now removed. In the sibling item
   choices at 08038170 a second such reload would be unwanted. Keeping the
   masked sample as a halfword takes the frame loop from 78 to 80 insns,
   just beyond the motion threshold. See [the stock controls and diagnostic
   probes](../../notes/wireless-reloads_2026-12-12.md).

255. **A nearby ADD can move a shift's preferred register through two other pseudos.**
   Hresvelgr_PlayDefeatSequence (081A14FC) needs the shifted Y draw in r3.
   The old impossible call gave it a fourth-argument preference. The live code
   already has the needed preference when X and Z offsets are biased before
   adding their centers. Adding the Z bias last
   lets local allocation join a different quantity, moving the Y sum from r3
   to r2. The first operand of its ADD inherits the destination preference and
   passes it to the dying shifted sample at the preceding subtraction. The
   shift itself has unchanged priority. See the
   [Hresvelgr controls](../../notes/hresvelgr-motion_2026-12-12.md) for the
   two C spellings, UIDs, propagating registers and draw-order checks.

256. **Dead expansion instructions can affect PRE through the expression hash-table size.**
   Mummy_ResumeSavedRouteAfterAnimation (080D1784) has the right expressions but
   wrong spill-slot order. gcse.c sizes its expression table as `(n_insns / 2) | 1`;
   the diagnostic AGBCC_GCSE_T=145 proves the bucket count is decisive. Two dead
   unsigned tail folds raise the stock table from 141 to 145 buckets, changing
   expression traversal and reproducing PRE's original insertion order. Flow
   deletes the folds. Keep the existing typed group-relative bases and the signed
   destination offset reused as the 0x200 motion flag. Both forms are allocation-only.

257. **Disjoint value reuse plus bounded exit uses can reproduce a pin's global pressure.**
   Skeleton_UpdateDefeat (080BD1F0) needs two burst constants in sb/r8 and its
   second random table in sl, leaving the shared position origin spilled. Two
   unions reuse context/one and flags-pointer/one. Initialize the second table
   from the actor after the collision-timer call, then retain it in negative
   guards over an unsigned byte and a masked pointer on the other exits.
   A zero term in the first real sound argument keeps the response/table conflict
   across the branch. Response, state and table now have priorities 747, 636 and
   540; the shared origin at 254 spills. The initial copy and both dead sound
   arms disappear. All 7,924 bytes match. The unions, initializer, guards and
   zero term are allocation-only; numeric statistics selectors were also replaced
   by checked, named fields in enemy_defeat_statistics.h.

258. **A dead store can block regmove from forwarding a saved pointer into a callback.**
   WirelessResultPanel_Init (0803B40C) needs the final state stores through r1,
   followed by a callback address through sb. Reuse a pointer union for the
   earlier visible address and final state address, retaining a dead read across
   the CSE block. A bounded zero offset preserves the state-store copy. The final
   negative-byte arm's unreachable typed store prevents regmove from forwarding
   r1 into the callback and avoids a new r2 spill requirement. Earlier bounded
   resource-copy arms preserve the two source moves before ldm/stm; a dead parent
   byte store controls reload rotation. All 684 bytes match. The union, typed byte
   view, guards, zero and dead accesses are allocation-only phase 4 forms.

259. **Admitting a scratch register and choosing an argument register are separate decisions.**
   PileDriver_TickRig (0805AC3C) first needs r3 in reload's spill set. An impossible
   negative-byte arm with two signed field loads supplies that demand. A separate
   bounded timer fallback passes the timer in argument four and the interval
   pointer in argument two, supplying their r3/r1 preferences. Reusing the timer
   for the second frame sample avoids another fallback. Preserve both timer
   reads, but use an ordinary second halfword load so no extra volatile copy
   survives. Both arms disappear in jump2; all 220 bytes match. PileDriver_InitRig
   (0805B0F0) separately uses the known-zero halfword-state offset from fact 231
   to avoid the random table's REG_EQUIV penalty and retain r4 ahead of mask r5.
   These guards, scalar reuse and table identity are allocation-only forms.

260. **Bounded guards can keep accumulators global while samples remain local.**
   sub_081D3620 needs each sample in r0, with coordinate sums in r2 then r1.
   After each sum, widen the unsigned halfword coordinate and guard a zero
   assignment with its impossible signed-negative test. The branch retains a
   global coordinate quantity through local allocation; each random sample is
   allocated first as a local. Reuse one cursor through both draws and the second
   numeric sample address, keeping the cursor in r1. The guards disappear in
   jump2 and all 132 bytes match. The guards, scalar reuse and retained table
   halves union are allocation-only phase 4 items.

261. **A dead argument preference may require making the real induction cursor explicit.**
   Palette_ApplyObjectFade needs the completed palette-bank pointer in r3 while its loaded
   base stays in r1. A negative guard over an unsigned halfword key shifted by
   five passes bank as argument four to an unreachable callback-setup call, then
   jumps past CpuFastSet. This gives bank r3 without keeping it live across the
   dead call. The extra path makes loop.c reject the implicit key-address GIV
   (benefit two, net zero), so use a guarded do-loop with an explicit key cursor.
   Load the base-pointer address before the cursor, and increment keys before
   the index; all 1,328 bytes match. The fallback, dead call and join are
   allocation-only. A pre-existing single-iteration source-increment wrapper in
   a later fade loop is retained and explicitly marked for phase 4.

262. **An aggregate hard-register conflict can be a wide pseudo's own upper word.**
   The two-word palette-bank experiment in Palette_ApplyObjectFade allocated pseudo 43
   starting at r2, occupying r2/r3. Its low-word output needed r3, but the old
   holder lookup excluded the queried pseudo and reported an unknown blocker.
   Preserve SUBREG word offsets when recovering allocation bases and mapping
   emitted operands. Report the allocation span and the scalar word separately:
   moving word zero to r3 means moving the whole pair to r3/r4, not independently
   assigning its low word. The scope fix has synthetic self-occupancy, high-word
   and base-recovery tests, plus the ignored real diagnostic reproduction.

263. **Single-pass loop notes can change reference weights without adding a branch boundary.**
   ContactActor_UpdateRetreat (0804373C) needs the early angle mask and later
   random-index pointer in r6, leaving the actor in r7. A typed union reuses their
   disjoint storage; assign the cursor after the first trig product but before
   truncation. Single-pass loops around the mask initializer and the cursor
   helper's increment/store give the union 16 weighted references over 99 live
   instructions, priority 6464 ahead of the actor's 5970. A third single-pass
   loop around the radius AND makes its mask win the local tie: priority 40000
   against sample 15000, selecting mask r0 and sample r1. Unlike a bounded dead
   arm here, these loops do not introduce a PRE boundary that moves the cursor
   handoff. The origin's known-zero low bits end its lifetime at the first x
   join, preserving r8/sl. All 788 bytes match. The union, assignment boundary,
   weighting loops and origin identity are explicit allocation-only phase 4 items.

264. **Preserve scalar spill order by delaying unwanted induction-variable recognition.**
   SceneActorPalette_ApplyTransition (08071F50) needs six homes in this order:
   deltaRed, red, deltaGreen, green, actorFlags, blue at sp+0/4/8/C/10/14.
   Declare typed scalar pointers in that order. Plain halfword indexing lets
   loop.c replace their lifetimes with extra GIV cursors and loses the layout.
   Use `u32 halfOffset = (i + ((u16)i >> 16)) * 2`: the bounded term survives
   loop strength reduction and disappears in combine. Only the color cursor
   remains a GIV. Explicit pointer-first integer additions then resolve the
   last three commuted ADDs. A separate category predicate's negative-halfword
   guard prevents regmove tying the AND to the live flags; the ordinary first
   predicate retains its mask/load order. All 468 bytes match. The declaration
   order, guard, index identity and explicit offset are allocation-only forms.

265. **On Thumb a store through the first parameter never kills a global read in cse pass 1.**
   ARM's STRUCT_VALUE_REGNUM is r0, so init_alias_analysis gives r0 the base
   `(address:SI (reg r0))`, a Pmode ADDRESS. Its copy, the first parameter's pseudo,
   inherits that base. base_alias_check treats a Pmode ADDRESS as a stack reference
   ("can not alias a global") and answers no conflict, whatever the declarations
   (`AGBCC_ALIAS_TRACE`, TargetRegistry_RegisterActor 0815F6A8). Later sets of r0,
   such as the return value, do not reset the pseudo's base. A second set of the
   pseudo from an unrelated value does: a cursor that was loaded from memory and is
   then assigned the parameter has no base. Two more rules must also let the store
   through. First, the alias sets: a plain global's MEM has set 0, but an array
   element or a struct member gets its own type's set. Second,
   fixed_scalar_and_varying_struct_p: a plain global is MEM_SCALAR_P at a fixed
   address, and a member store (`p->next`) is in-struct at a varying one. A global
   accessed directly through a union member passes both (set 0, in-struct). With a
   reused cursor, the second read is reloaded as the ROM has it, at the price of one
   copy (76 B against 72).
