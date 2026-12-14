# Readability census

Tags: #process #phase3 #tooling #review

`python3 tools/readability.py` turns the owner's definition of done for the source ("open any
function and it has variable names, it does not look like reward-hacked garbage, and a small
model pointed at a boss understands it") into a finite list: every ROM function is **clean**,
**minor** or **hard**, with the reasons. It is a worklist, not a score to chase; it is not in
PROGRESS.md. The first census and the recommended order of work are in
[notes/readability-census_2026-12-13.md](../notes/readability-census_2026-12-13.md).

## Commands

| Command | What it prints |
|---|---|
| `python3 tools/readability.py` | totals, the reasons, a table per top-level directory and per unit (source directory; `src/monsters/ghost.c` is unit `monsters/ghost`) |
| `... --units 20` | only the 20 worst units |
| `... --list [DIR]` | the worklist in ROM order: address, class, function, file:line, reasons (`--class hard`, `--class all`) |
| `... --helpers [--list]` | the same for static helpers (inline functions in headers and units), which are not ROM functions |
| `... FILE.c`, `... FUNC`, `... src/bosses/count` | every finding with its line for one function, file or directory |
| `... --json` | everything, for other tools (`functions`, `helpers`, `reasons`, `weights`) |
| `... --no-lint` | reuse the cached linter results even if sources changed (no compiles) |

A warm run takes about 5 s. A cold one parses all 6,746 files in about 8 s on 3 processes while
`tools/concessions.py` runs in the background (about 20 s with scope's compile cache warm, about
90 s cold). The cache is `build/readability/`: one JSON per file keyed by its content hash, and
the linter's lines per file keyed by the file's hash and a fingerprint of the headers (a header
change reruns the whole linter).

## What it measures

Each function is parsed with pycparser (the project venv has it; the project's typedef names are
seeded, GNU spellings are normalized, `#ifdef UBFIX`/`NONMATCHING` branches are dropped as in the
matching build). Twelve of 11,810 functions do not parse (case ranges in macros, a macro used as a
statement); they get the token-level findings and an `unparsed` note.

| Reason | Points (per site, cap) | What it is |
|---|---|---|
| `placeholder-name` | 2, 6 | a local, parameter or struct tag with a placeholder name: `arg0`, `sp10`, `var_4`, `temp`, `tmp2`, `unk`, `value1`, `struct A`, a single letter other than a loop counter, `x`/`y`/`z`, `n` or `p`, or a parameter called `unused` that is used |
| `placeholder-field` | 2, 6 | a member named by its offset: `unk1C`, `field_0x20`, `field2B1`, `pad`, `unknown3C`, `w13c` |
| `raw-offset` | 3, 6 | a constant byte offset through a pointer cast (`(u8 *)p + 0x1C`, `((u8 *)p)[8]`, `((u16 *)p)[1]`), or a cast to a view struct that opens with padding to reach one member (`((struct ShopSaleView *)p)->pair`), or a byte-pointer local initialized from a member plus a constant (`u8 *drawable = actor->drawable; ... drawable + 0x20`, Bat_Destroy) |
| `address-name` | 3, 6 | a callee or global named by its address (`sub_08249240`, `gUnknown_03005260`) |
| `steering` | 3, 6 | a linter error or strong warning inside the function (`tools/concessions.py`: const-local, local-union, proved-zero, grouping-loop, ...) |
| `parked-constant` | 2, 4 | the linter's `literal-local`: `u32 mask = 4; p->flags \|= mask;`; also a scalar local assigned two or more times, always a literal or literal expression, and read only as a bit operand or call argument (`mask = 0x100; ... mask = 0x2000000;`, `mask = 0x80 << 1`), which `literal-local` (one assignment) does not see. A flag read by a condition (`found = 1; if (found)`) is not one |
| `partial-type` | 1, 1 | the function's types include one that opens with unknown bytes (`u8 unk00[0x18]`), so part of the object has no members |
| `offset-field` | 1, 2 | a member whose name carries its offset: `counter2AC`, `flags6D4` |
| `view-cast` | 1, 2 | a cast to another struct type than the value has, a struct passed as `(u8 *)`, a pointer passed as an integer (`(int)&a->resource`, `(u32)Callback`) |
| `magic-number` | 1, 2 | a literal where the tree uses a named constant for that value in the same role and that constant is visible from this file (see below) |
| `numbered-name` | 2, 2 | the function itself is named by an index: `UpdateState26Command`, `KindFiveEntryFour`, `StrippedLoop48B` |
| `numbered-callee` | 1, 1 | it calls or reads something named that way |
| `goto` | 1 each, 3 | a goto |
| `case-value` | 1, 2 | inside `case K:` of `switch (v)`, `v` copied where `K` is meant (`p->stateFrame = state;` in `case 0:`): a known constant written as a variable (Trinity_TalkGesture) |
| `unparsed` | 1, 1 | see above |
| `constant-argument` | 0 | the linter's `literal-param`: reported, no weight (the call reads as ordinary C) |

**Class.** 0 points is clean, 1 to 3 is minor, 4 or more is hard. So one placeholder name or
one offset-named member is minor; two placeholders, or a raw offset with anything else, is hard.

**Roles for magic numbers.** A role is what a value is compared with, assigned to or passed as:
a member path on a known struct type (`struct Actor`.`state`), a global, a switch on either, or
argument N of a named callee. A literal is a finding only when some function in the tree uses a
named constant (enum or numeric `#define`) with the same value in the same role, and that
constant's header is in this file's include closure. A hard-coded address (`*(vu16 *)0x4000208`)
is a finding when a visible constant has that address. TRUE, FALSE and NULL are not names for 0
and 1. Asset, sound and script IDs with no name anywhere are not findings: the census does not
ask for names nobody has chosen yet.

## Why it is hard to game

* The findings come from the parse, not the spelling: spacing, parentheses, comments and line
  breaks change nothing (tests/test_readability.py checks a respelled raw offset).
* **Helpers and macros carry what they hide.** A static helper's or macro's raw offsets, steering,
  parked constants and address names count again in every function that calls it, as
  `... via Helper`. Moving `*(u16 *)((u8 *)p + 0x1C)` into `static inline Read(p)` or a
  `FIELD_AT(p, 0x1C)` macro leaves the caller where it was. A helper's own names and members are
  reported on the helper (`--helpers`), not on each caller.
* Steering is whatever `tools/concessions.py` reports; the census reads its output and copies
  none of its logic, and the compiler-derived kinds cannot be respelled away. An excused site
  (`concession-ok`, which the linter vets) is not counted.
* A padded view reached without a cast (`struct View *v = (void *)p;`) still shows the type as
  `partial-type`; with a cast it is a `raw-offset`.
* Struct tags are resolved through each file's include closure: a private copy of `struct Player`
  in one unit does not change what `struct Player` means in another.

## Review gaps closed (2026-12-14)

Thirteen reviews read functions the census had moved to clean and found what it missed
([notes/lint-gaps2_2026-12-14.md](../notes/lint-gaps2_2026-12-14.md)). Besides the census rows
above, three linter warnings now feed `steering`: `alias-local` (`struct A *self = actor;`, two
names for one value), `literal-first` (`mask = ~0x100; mask &= *flags;`) and `macro-steering`
(a statement macro whose body, less its outer `do { } while (0)`, holds a counted kind, or that
is the twin of a static inline of the same name, like `RATATOSK_SET_FACING`). Macro steering is
charged **at each use**, not at the definition, so every function that expands it pays, the way a
helper's hidden steering already does. The census's linter cache is keyed on the linter's source,
so a new kind reruns it everywhere.

**A literal that gains a visible name is a finding, and that is right.** When a header a unit
already includes starts to define a constant for a value the unit writes as a literal in the same
role (Crow and Bee after `SCENE_ACTOR_STATE_WITHDRAWN` and `CONTACT_COLLIDER_DISABLED` came into
use; `Dog_UpdateGetUp` when `dog.c` included the Mimic enums), the function moves toward hard
without a change of its own. The literal really is the enum in each case reviewed (the same member,
the same value), so the census is right to ask for it; the class moved because the census learned
a name the code could adopt, not because the code got worse. The rule stays. The one wrong move
was Dog's, and it came from a false dependency (Mimic functions sitting in `dog.c`), fixed by
moving them, not by the census.

## Signals considered and dropped

Decided by reading 80 functions by hand across every top-level directory (the calibration is in
the census note):

* **Comments.** A missing or empty comment is not a finding (the owner does not want padding).
* **Length and nesting** are reported (`lines`, `depth`) but carry no points.
* **Every unnamed literal.** Most literals in this game are asset, sound, palette and script IDs
  with no name in the tree; asking for one is naming work nobody has started, not a defect a
  reader can point at. Only literals with a
  visible named alternative in the same role count. A first version without the visibility rule
  charged `0 -> SKELETON_PROFILE_IDLE` to every monster that calls the shared chase helper.
* **`p`, `i`, `j`, `k`, `n`, `x`, `y`, `z`** are names. Every other single letter is a
  placeholder (`a`, `b` for two script values, `e` for an entry, `h` for a height, `r` for a
  result); `s` for a string is the one this costs (String_Hash is minor).
* **A local named `field`** (a flag helper's parameter) is not a placeholder; `field2B1` is.
* **Helper names passed to callers.** Charging a helper's parameter names to its callers put a
  placeholder on functions that read cleanly (one flag helper's `field` parameter alone reached
  809 callers); the helper is listed on its own instead.
* **`literal-param`** (a constant argument to a bit helper) reads as ordinary C; it stays the
  linter's business and has no weight here.
* **Function-pointer casts** (`(void (*)(void *))Update`) are the game's callback style, and a
  cast from `void *` is not a view cast.
* **Numbers in callee names in general** (`Timer3`, `Vector32`, `ShiftRightLogical64` are real
  names). Only an index after an index word (`State`, `Kind`, `Animation`, `Entry`, ...) or two
  spelled numbers in a row count.

## Limits

* It cannot tell a meaningful name from a plausible meaningless one: `value`, `data`, `result`
  pass, and so would a placeholder renamed to a real word that says nothing. Review still reads
  the names.
* It does not judge whether a name is *right* (a wrong but fluent name is clean), whether the
  control flow is natural (an empty loop the original compiled out reads clean), or whether the
  types tell the truth beyond the padding and cast checks.
* Roles need a known struct type or a callee name; a literal compared with a local, a return
  value or an array element is never a magic number.
* Single-letter rules are a convention, not a fact; `s`, `t`, `q`, `v` are charged.
* ROM functions defined by a macro (`STATE_COMMAND_WAIT(Name, 0x4a)`) are scored on their name
  only; their bodies are the macro's.
* Upstream library code (`src/lib` in upstream form, `include/gba`) is exempt, like the linter.
