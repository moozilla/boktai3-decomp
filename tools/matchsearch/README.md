# Matching search: persistent hypotheses, compiler facts, ordinary C

Tags: #matching #compiler #tooling

`matchsearch` is a stateful workbench for an LLM acting as the search policy. It
reuses scope's fast compiler and adds a durable source graph, guarded AST moves,
machine-value constraints, region contracts, a diverse frontier, and persistent
compiler evidence. There is no model API, training job, or random permuter inside
the tool. The calling model decides which hypothesis to investigate next.

## Start here

The normal project setup and full baseline build must be complete. Build scope's
instrumented compiler with the current `tools/scope/agbcc.patch`; the patch now
distinguishes an initially empty reload rotation from forced group scanning.
Use the project's `build/venv/bin/python` and make the ARM binutils available on
`PATH`. Run from the repository root. No new runtime dependencies are needed.

```python
from pathlib import Path
from tools.matchsearch.session import Session

with Session.create(
    "build/matchsearch/player",
    repo=".",
    function="Player_GetSmoothedDirection",
    source_path="src/fn/sub_08141BAC.c",
) as session:
    print(session.status())

with Session("build/matchsearch/player") as session:
    slate = session.moves("root", families=["remove_pin"], limit=8)
    print(slate)
    result = session.expand(
        "root",
        ids=[move["id"] for move in slate["moves"]],
        families=["remove_pin"],
        hypothesis="Remove hard-register constraints to expose the ordinary allocator's value structure.",
        prediction={"register_pins": 0},
    )
    print(result)

    proposed_source = Path("build/my_candidate.c").read_text()
    node = session.propose(
        proposed_source,
        parent="root",
        label="capture-before-call",
        hypothesis="The ROM captures this value before the call, while the draft reloads it afterward.",
    )["id"]
    session.store.retain(node, "Preserve the call-boundary correction even if byte distance increases.")
    print(session.diagnose(node, names=["history", "sample"]))
    print(session.decision_delta("root", node))
    print(session.semantic(node, trials=16))
    print(session.verify(node))
    session.export(node, "build/candidate_to_review.c")
```

An `expand` operates on a bounded, policy-selected slate. Its hypothesis is
required. Predictions are recorded as intentions, not automatically certified.
It keeps every candidate, including compile failures and temporary regressions.
The frontier is a presentation of useful alternatives, not a deletion policy.
`retain` explicitly keeps an important hypothesis in that presentation.

Source strings are complete translation units. Ordinary source is the acceptance
authority: the session recompiles the exported source instead of trusting a
different preprocessed candidate. A matching node still needs the independent
per-unit check and the normal combined ROM build before integration.

## Resident protocol

The command-line entry point is `python -m tools.matchsearch`. Its commands are
`init DIRECTORY SOURCE FUNCTION`, `request DIRECTORY JSON`, `status DIRECTORY`,
`serve DIRECTORY`, `stop DIRECTORY`, `history DIRECTORY OUTPUT`,
`fork PREVIOUS DIRECTORY`, and `import HISTORY DIRECTORY`. `request --file FILE` avoids shell
escaping. The socket service keeps the compiler warm across requests. If the
execution sandbox disallows sockets, the client falls back to local execution;
the graph is still persistent. `serve --stdio` keeps a resident compiler without
using sockets, one JSON request and response per line.
Restart resident workers after upgrading Python tool code; an existing session
keeps the implementation and analysis version loaded when it started.

For example, a Python caller can keep the stdio service alive:

```python
import json
import subprocess
import sys

worker = subprocess.Popen(
    [sys.executable, "-m", "tools.matchsearch", "serve",
     "build/matchsearch/player", "--stdio"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1,
)

def request(op, **args):
    worker.stdin.write(json.dumps({"op": op, "args": args}) + "\n")
    worker.stdin.flush()
    return json.loads(worker.stdout.readline())

print(request("status"))
print(request("moves", node="root", families=["compare_reverse"], limit=8))
print(request("node", node="root", analysis=True))
print(request("shutdown"))
worker.wait()
```

| Operation | What it does |
|---|---|
| `status`, `frontier` | Counts and contrasting candidates; prefixes or unique labels identify nodes. |
| `node`, `source`, `target`, `context` | Inspect stored source, target constraints, and frozen environment. `node(analysis=True)` returns the full regional comparison. |
| `contracts` | Inspect frozen baseline call prototypes, their provenance, and explicit ABI assumptions. |
| `moves`, `expand` | Enumerate deterministic AST edits and compile a selected slate. Filter by families and AST subtree or source-line region. |
| `propose` | Add a free-form model edit, including semantic repairs, helper changes, and struct reconstruction. |
| `compare` | Source diff, numeric changes, region changes, and both stored node summaries. |
| `diagnose` | Lazy compiler priorities/reloads/PRE and compiler-source references; `knobs` creates separate counterfactual evidence. |
| `decision_delta` | Named allocation/lifetime changes and reload-set changes, without pairing unstable pseudo numbers. |
| `semantic` | Sampled execution against the ROM, including coverage and counterexample details. |
| `retain`, `reject`, `protect` | Explicit policy decisions. Protections report changes or unknown correspondence; they do not silently discard variants. |
| `evidence` | Compact evidence index by default. Supply `evidence_id`, or `full=True`, for complete stored evidence. |
| `verify`, `export` | Recompile with stock agbcc; export reviewable C. Neither command edits the source unit automatically. |
| `refresh` | Recompute stale analysis using cached compiled bytes, or evaluate pending imported nodes. Optional `nodes` and `limit` bound the work. |
| `history` | Return portable source/hypothesis JSON; historical measurements are labelled and cannot become current verdicts. |

`diagnose` defaults to a small summary. Full allocation/conflict data and RTL
dumps remain at the returned paths. Counterfactual graph output is compact by
default; `full=True` exposes it. UID-based knobs use the required debug compile,
and `debug_changes_code` explicitly says whether those annotations describe the
ordinary instruction stream. Diagnostics never overwrite production verdicts.

## Search representation

Each node contains the complete C source under a frozen context. The context
hash includes the ROM, function extent, compiler binaries, assembler and
preprocessor identity, flags, headers, symbol resolution, and relevant existing
tool code. Reopening under a different context fails instead of serving stale
results. The source graph is in `search.sqlite3`, in WAL mode. Edges retain their
parent, move, hypothesis, prediction, and local safety argument. Multiple parents
are preserved. Workers claim expansions through transactional leases with
generation fencing. Compiler outputs live in separate worker directories.

The evaluator freezes all project include files plus the baseline's external
header dependencies. It checks actual CPP lookup paths, including absent paths
where a new file could shadow an existing header. Candidate directives that
introduce dependencies outside that inventory require a new baseline/session.
Dynamic `__has_include`, `include_next`, and framework include search are outside
the supported frozen-input contract and are rejected explicitly.

The graph can contain cycles: an inverse edit can return to an earlier source.
Analysis has a separate version from physical compiler inputs. Analyzer upgrades
mark old metrics stale and remove them from frontier ranking until `refresh`;
the byte cache usually avoids another compile. A compiler, ROM, header, symbol,
or relevant scope-tool change instead requires a new context. `fork` copies the
source graph and hypotheses into that context, then recompiles its root. Other
nodes stay pending until selected or refreshed. Old scores, rejections, region
protections, and worker leases do not become current decisions. Retained source
hypotheses remain marked for attention.

`history` works directly from SQLite even if the old compiler context is no
longer available. Its JSON includes source text, edges, and historical summaries;
it excludes machine-code bytes, disassembly analysis, and compiler trace files.
Use `import` in another checkout, with `--source` when the original source was
outside the repository. The original history is never rewritten by a fork.

**Equal machine code does not mean an equal search state.** Two C forms can
compile to identical bytes and offer different next edits: a scope, helper,
declaration, or otherwise eliminated temporary can affect the next compiler
decision. Merging them by binary hash would erase precisely the plateaus this
tool needs to cross. Only their expensive graph comparison is shared; source
nodes and edges remain separate.

The frontier combines explicitly retained hypotheses, objective champions,
structural/region niches, and an exploration slot. Objectives expose dependency,
control, operation, instruction, size, and concession differences separately.
Source token count breaks some ties toward smaller representations; it is not
a measure of historical authenticity. No scalar distance is a proof and no
dominated node is destroyed. The model can expand any stored node directly.

This is deliberately not labelled AlphaGo or a trained MCTS policy. Uncalibrated
rollouts over millions of equivalent C spellings are expensive, and a generic
instruction score is a weak value function. The useful part of the analogy is
preserved: the environment is cheap and exact at the terminal test, the model
chooses hypotheses, and the tool owns memory, branching, transpositions, and
feedback. A future tree policy can use the same graph without changing its
correctness boundaries.

## What the ROM determines

`constraints.py` lifts decoded Thumb instructions into typed definitions and
uses, separate NZCV flags, explicit memory effects, calls, and a CFG. Reaching
definitions propagate through loops and joins; copies preserve value provenance.
Constants, operand roles, branch destinations, signedness, and access widths
survive register normalization. An affine projection recovers simple base/offset
addresses and leaves loads, phi alternatives, and unsupported expressions opaque.
Recognized jump tables preserve case order. Unknown indirect edges stay unknown.

This is a graph of **machine values**, not uniquely recovered original variables.
In the supplied compiler, `reload1.c:42–68` explicitly describes per-instruction
temporary reload registers, spilling, and reassignment. `local-alloc.c`'s
`combine_regs` joins quantities, and its final assignments map their offsets
back to several pseudos. A forward `reg_renumber` table does not invert into a
unique source-variable partition. The tool retains conflicting register
observations instead of resolving them by majority vote.

The compiler's `allocno_compare` in `global.c` uses reference counts, live lengths,
size scaling, and allocation-number tie-breaking. Source edits can change those
statistics before later passes remove their visible effects. Forcing a desired
assignment is a diagnostic intervention, not recovery of the original RTL.
The existing force hook does not itself validate previously assigned conflicts.
These facts argue for inverse constraints and forward experiments together,
rather than an alleged inverse allocator oracle.

Per-region feedback includes live-in/live-out definitions, target/candidate block
alignment, local byte agreement, and dependency compatibility. Region fingerprints
translate producer and successor identities into target coordinates, so unrelated
earlier instruction renumbering does not automatically invalidate a region.
Unmapped producers leave the fingerprint unresolved. Local byte agreement also
does not prove a compatible entry register binding: the complete function still
has to match. Every candidate is compiled as a complete function; isolated block
compilation would change allocation, PRE, reload history, and literal placement.

`contracts.py` infers supported explicit call prototypes from the original
baseline translation unit, then freezes the same contracts for target and
candidate analysis. Changing a candidate prototype cannot erase an inconvenient
dependency. The map records declarations and its 32-bit ARM ABI assumption;
these are not proofs about the ROM callees. Old-style, variadic, conflicting,
attributed, aggregate, and multiword signatures stay conservative. Unknown calls
consume r0–r3 and memory.

The graph currently does not symbolically forward stack spills or prove memory
alias independence. Repetitive instruction correspondence is heuristic. These
limits are exposed in the analysis rather than converted into hard source
constraints.

## Moves and semantic checking

The default catalog has guarded families for pin removal, declaration order,
scope changes, independent statement order, temporary introduction, copying and
recomputation, commutation, comparison reversal, if/else exchange, boolean
splitting/merging, guard clauses, loop forms, and return/goto forms. The catalog
round-robins families, caps candidates per request, and limits generated locals.
Move IDs are stable for the parent/source/site/result. AST paths identify sites;
line numbers are presentation hints. A move records wider touched sites when it
also inserts a declaration.

Guards are conservative local arguments for defined C, not proofs against the
ROM. They account for lexical bindings, volatile values, truncation, initialization
order, writes to dependencies, control flow, and `continue` when changing loop
forms. The older `rewrites.py` generators remain available only through explicit
`legacy:rw_*` families, labelled hypotheses. Changing a width or moving a memory
access is not silently called semantics-preserving.

**The starting draft need not be correct.** A semantics-preserving closure of an
incorrect draft cannot reach the ROM. The model-proposal path therefore accepts
source repairs as well as equivalent spellings. Every edge states what it tests;
equivalence to the parent is not a universal admission gate.

The existing Unicorn checker supplies sampled evidence against the ROM. Its
memory is synthetic, pointer arguments are normally disjoint, and callees are
stubbed. A counterexample needs validation against the function's actual input
and callee contracts before it justifies pruning. Agreement reports its coverage
and remains a test. Only ordinary byte identity is the definitive matching test.

## Modules and validation

| Module | Responsibility |
|---|---|
| `evaluator.py` | Reuses scope fork servers/relocation, freezes dependencies, distinguishes diagnostic and production verdicts, verifies with stock agbcc. |
| `constraints.py` | Machine-value graph, CFG, operand/dependency-aware comparison, affine address facts, region contracts. |
| `contracts.py` | Conservative, baseline-derived call-register contracts with declaration provenance. |
| `moves.py` | Guarded finite AST slates over the existing parser, deterministic export, explicit legacy hypotheses. |
| `store.py` | Durable directed source graph, context binding, provenance, portable histories, claims and generation fencing. |
| `frontier.py` | Diversity-oriented view over all retained source nodes. |
| `session.py`, `__main__.py` | Policy API, slate execution, compact evidence, JSONL/socket service. |

The synthetic tests protect actual failure boundaries: changed dependencies
hidden by register blanking, carry flags, changed branch/switch targets,
assignment truncation and shadowing, diagnostic matches entering the real
frontier, stale contexts, concurrent claims, expired workers, and restart
recovery. They contain no ROM bytes and are not claimed as decompilation progress.

Run them with `python -m pytest -q tests/test_matchsearch_*.py`; `pytest` is a
test-only dependency. Normal project setup supplies the runtime dependencies.

Real-function results and measured costs are in
[`notes/matching-search_2026-10-29.md`](../../notes/matching-search_2026-10-29.md).
Compiler throughput and full dependency-graph latency are reported separately;
the 12-ms shorthand for small fork compiles is not a promise for every stage of
a large-function evaluation.
