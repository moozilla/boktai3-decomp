# Were the grouping loops the original's do/while(0) macros? (2026-12-06, branch `claude/wk-idiom`)

Tags: #matching #concessions #linter

Hypothesis under test (the orchestrator's): the 28 `grouping-loop` sites and the single-use
wrapper macros are what is left of real multi-statement macros, `#define NAME(args) do { ... }
while (0)`, that the original used at many sites; the right source is the recovered macro, not
"loop removed".

**Result: the hypothesis fails. No family reaches the bar.** The flagged bodies do not cluster
(the largest cluster is "assign one local", which is not a macro body anyone writes), and the
only body that recurs across the tree, the random draw, cannot have been a do/while(0) macro:
wrapping it in one breaks the match at 40-50% of its ~345 sites. The remaining sites are
residue for the owner to rule on. The linter now computes the family rule (below).

Scratch (not committed): `build/idiom/` in this worktree. `wrap.py`/`wrap2.py REGEX REPL OUT
[--pair]` rewrites one matching statement (or statement pair) at a time and runs
`tools/check.py --match-only` on every unit that compiles it (for a header: the includers that
name the enclosing inline or an inline that calls it); `census.py` lists every statement macro
with its users and files; `lits.py WORD` lists the ROM functions whose literal pools hold WORD.

## 1. Survey: the 34 flagged bodies, normalized

`L` = a local, `E` = an expression, `F()` = a call, `P` = a pointer, `G` = a global.

| family (normalized body) | flagged sites (function) | same body elsewhere, no loop |
|---|---|---|
| `L = E;` one local assigned once (a constant, a global, a copy, a call) | 13 loops + 7 macro sites: ClockEvents_Update `zero = 0`, MotionActor_DispatchRequestedState `zero = 0`, SceneActorTarget_UpdateWaitThenReturn `bit = 0x200`, SceneActorRegistry_UpdateActors `game = gGameState`, BatFlockBat_Wander `table = gRandomTable` (4 nested), SpriteTrail_CreateFixedEffect `saved = position`, SpriteTrail_CreateMotionEffect `renderOrigin = origin`, TetherActor_BeginAuxiliaryState `cell = F(position)`, ContactActor_UpdateRetreat `random.mask = 255`, `radiusBits &= 127`; FLICKER_CAPTURE_LOOKUP x3 (`1023`, `gUnk_086149C4`, `255`), LUN_READ_CONTACT_FLAG x2 (`phase = F(actor, phase)`) | every assignment in the tree. Not a macro body: an identity macro `do { (a) = (b); } while (0)` has no reason to exist except its loop notes |
| random advance `i = (*cursor + 1) & 1023; *cursor = i;` (index store) | 1 (ContactActor_UpdateRetreat `nextRandomFrom`) | 245 statement sites in 173 files, plus ~100 expression-form draws (`table[gRandomIndex = (gRandomIndex + 1) & 1023]`) |
| random sample address `(const u16 *)(i * 2 + (u32)table)` | 9 (DUST_SAMPLE_ADDRESS, one function) | the ~30 `ParticleRandom_*`/`*_NextSample` inlines read `table[i]` |
| product `L = a * b` | 2 (SCALE_AXIS, Skeleton `Polar`) | 85 plain statements of the form, 40 of them sine x speed |
| table store `T[i] = v >> (F() & 3)` | 1 (Random_InitValueTable) | none (the only writer of gRandomTable) |
| pointer steps `p++;` / `a += 16; b++;` | 2 (Palette_ApplyObjectFade `src++`, TutorialOtenko loop step) | every loop step in the tree |
| raw store `*(s32 *)(off + base) = v` | 2 (SET_CHILD_SCRIPT, one function) | none written that way |
| state entry (5 stores: callback, prevState, frame, flag) | 1 (Otenko_EnterProjectedIdle) | Otenko siblings; the second grouping pass showed wrapping them breaks Otenko_SetBehaviorTwoFromScript, Otenko_CreateFromScript, Otenko_StartProjectedMove |
| control flow (`if (...) return;`, `goto`, `return d;`, a search loop, a conditional default) | 8: resource_registry outer, Sprite_RenderScaledList, Sprite_RenderCameraRelativeList x2, PileDriverRig_TickRise, player_visuals case 0, Player_GetForceDirection x2 (nested), StageIconDisplay_TickReveal, DarkLoan_CreateHiddenDisplay | each body is specific to its function |

No two flagged functions share a body except through the random draw. Nested do/whiles
(BatFlockBat_Wander four deep, Sprite_RenderCameraRelativeList and Player_GetForceDirection two
deep) cannot come from one macro expansion either: they would need a macro whose body is
another macro's call around a single assignment.

## 2. Tests

### Random draw (the only body that recurs)

Every RNG draw in the tree was rewritten, one site at a time, into the do/while form, and every
unit compiling it checked. If the original wrote its draws with a do/while(0) macro, the loop is
in the original at every draw, so every rewritten site must still match.

| macro body tried | sites | sites that break | unit checks broken |
|---|---|---|---|
| advance only: `do { G = (G + 1) & 1023; } while (0)` (`G` = gRandomIndex, gEffectRandomTableIndex, `*cursor`, `*index`, ...) | 245 | 102 (42%) | 219 / 431 |
| advance + read into a variable: `do { G = ...; x = T[G]...; } while (0)` | 60 | 24 (40%) | 28 / 65 |
| advance + read in an inline that returns it: `{ u32 r; do { G = ...; r = T[G]; } while (0); return r; }` | 40 | 21 (53%) | 105 / 153 |

So a do/while(0) random macro would have to be absent at roughly half the draws, which share the
same body, the same globals and often the same file. A macro a programmer uses "everywhere" is
not used at half the sites; the loop is a property of the functions that need it to match, not
of the draw. ContactActor_UpdateRetreat itself matches with advance + read inside the loop
(`build/idiom/cr1.c`), and needs all three of its loops (removing any one: 56/56 or 4/4), two of
which are not draws but the masks applied afterwards (`random.mask = 255`, `radiusBits &= 127`).

The 0x0403B714 constant: `lits.py` finds it in the literal pools of 26 functions (plus a false
hit in memset), all among the 548 functions that load gRandomTable. Every one of them is matched
today through `PARTICLE_RANDOM_CAPTURE_ORIGIN` plus a use combine folds
(`ParticleRandom_ReadRelativeSample`'s `origin + i * 2 - origin`). That is a shared, consistent
trick, but it is not a do/while body: its loop is `PARTICLE_RANDOM_SAVE_ORIGIN`'s
one-assignment wrapper. Its natural source is still unknown (see the hand-off).

### Product (SCALE_AXIS)

Every plain statement `L = a * b;` (187 sites, including the 40 sine x speed products of the
polar inlines) wrapped in `do { } while (0)` one at a time: **73 sites (39%) break** (86 of 238
unit checks). SCALE_AXIS's two uses are both in Skeleton's one `Polar` inline; the matched
polar inlines elsewhere (ContactActor, BatFlock, SceneSteeringActor, FlickerParticle, the
Vanargand projectiles) write the product plainly and many of them break with the wrapper. Not a
family.

### The one existing statement macro that passes the family rule: PARTICLE_RANDOM_READ_SAMPLE

`#define PARTICLE_RANDOM_READ_SAMPLE(out, table, index) do { (out) = (table)[(index)]; } while (0)`
has 17 sites in 14 users and 13 files, so it passes the new counting rule. The skeptic's two
tests both go against it:

* **Is the loop needed where it is?** Each site replaced by the plain `(out) = (table)[(index)];`:
  15 of 17 sites break (37 of 46 unit checks; the header inline `ParticleRandom_ReadSample`
  alone breaks 23 of its 30 units). Only LinkedEffect_SetVariant's two sites do not care.
* **Is the same body wrapped everywhere else?** The same read written plainly elsewhere
  (`x = T[gRandomIndex]`, `T[*cursor]`, `T[index]`: 189 sites) wrapped one at a time: **81
  sites (43%) break** (87 of 215 unit checks).

So the macro is needed exactly where it was put and harmful at almost half of the other places
the same read occurs: it is a priority knob shared by reuse, not a recovered original macro.
The counting rule cannot tell the difference; only these two compile tests can. It is left
alone here (the rule as specified accepts it); the owner should rule on it, and the ~30
functions using it are where the 0x0403B714 question lives too.

## 3. Linter: the family rule

`tools/statement_macros.py` now computes, for every `do { } while (0)` statement macro, its
users (top-level function bodies or `#define`s that call it; three calls in one function are one
user; a use inside a header inline is one user in one file, however many units include it) and
the files they are in. A macro is legitimate only with at least 3 users in at least 2 files
(`FAMILY_USERS`, `FAMILY_FILES`); otherwise every use is the `single-use-macro` error (the kind
name is historical). `concession-ok(single-use-macro)` no longer excuses anything: the linter
reports such a comment as a problem (`COMPUTED` in `tools/concessions.py`). Tests:
`tests/test_statement_macros.py` (three users in one file, two users in two files, three users
in two files, a header inline, a comment) and `tests/test_concessions.py`
`test_a_macro_without_a_family_is_not_excused_by_a_comment`.

Effect: `single-use-macro` goes from 18 sites to 100. The old rule accepted any macro with a
second site; these two-user macros now fail: SCENE_ACTOR_SPAWN_DEFEAT_SPARK_RING (12 sites, 2
users), Axe_ApplyAttack (12 sites, 1 user), PASSWORD_REQUIRE (6, 2 users, 1 file), BURST,
SET_PROJECTED_EFFECT_SIDE (4 users, 1 file), NIDHOGGR_LOAD_PART_RANGES, SKELETON_PLAY_RISE,
GHOST_*, ARMOR_* (eight macros, 1-2 users each), WIRELESS_RECORD_PARENT_ACK, SetTurnClockwise,
SCENE_ACTOR_CONTACT_*, RESTORE_BACKGROUND_PALETTES, PARTICLE_RANDOM_DRAW, HEAP_READ_END_GUARD,
CENTIPEDE_SPREAD_SET_OFFSET, plus the six from before. Macros that pass: PARTICLE_RANDOM_READ_SAMPLE
(14 users, 13 files), PARTICLE_RANDOM_SAVE_ORIGIN (4, 4), ARMOR_ABSOLUTE_COMPONENT (3, 3),
Array_FillDescending (3, 3), RATATOSK_SET_FACING (3, 3) and the libm word macros.
Not regenerated here: PROGRESS.md (the orchestrator's integration does it).

## Hand-off

* **Landed** on `claude/wk-idiom` (pushed, no PR): the family rule in `tools/statement_macros.py`
  with tests; `single-use-macro` made computed-only in `tools/concessions.py` with a test; this
  note. No `src/` or `include/` change, so no ROM build is needed: every sweep restored its file
  and `git status` was clean after each one.
* **Linter:** before 48 errors (18 single-use-macro, 2 volatile, 28 grouping-loop), 5,052
  warnings. After: 130 errors (100 single-use-macro, 2 volatile, 28 grouping-loop), 5,052
  warnings. The whole rise is two-user macros the old rule accepted (section 3). If the owner
  finds 3-in-2 too strict, `FAMILY_USERS = 2` restores most of them; the tests pin 3.
* **Families confirmed: none.** The hypothesis fails: the grouping loops are not the remains of
  one shared do/while macro. The sites are residue for the owner (the per-site decisions in
  `notes/grouping-loops_2026-12-06.md` and `notes/rewrites_2026-12-06.md` stand).
* **Open:**
  1. PARTICLE_RANDOM_READ_SAMPLE passes the count but fails both compile tests (section 2). A
     linter rule that compiles (unwrap each site; wrap the same body elsewhere) would catch this
     class; `build/idiom/wrap2.py` is a prototype of both tests.
  2. 0x0403B714 in 26 functions: still no natural source. What is known: it is dead (loaded,
     copied once, never read), it shows up only in functions that also load gRandomTable, and
     the third draw in those functions reloads `=gRandomTable` instead of reusing the register
     (SceneSteeringActor_EmitRandomParticle +0x9A), consistent with an address expression
     `base + i * 2 - base + table` that combine folded. `build/idiom/lits.py 0403B714` lists them.
* **Next step:** none on this hypothesis. If the owner wants the counting rule backed by the
  compile tests, turn `wrap2.py` into `tools/macro_family_check.py MACRO` (unwrap every use,
  wrap every plain occurrence of the body, report both break rates) and gate the family rule on
  it.
