# Readability census, 2026-12-13

Tags: #process #phase3 #review #tooling

## Hand-off

* **Done.** `tools/readability.py` (census, worklist, JSON), `tests/test_readability.py`
  (14 tests, synthetic units), `docs/READABILITY.md` (what it measures, how to read it, its
  limits). Branch `claude/wk-census`, from main at a25051ddc5. No source or header changed.
* **The numbers.** Of 11,810 ROM functions, **6,372 are clean (54.0%), 3,372 minor (28.6%),
  2,066 hard (17.5%)**. Of 3,865 static helpers, 2,301 clean, 1,127 minor, 437 hard.
* **Not done.** No source was fixed. The census is not in PROGRESS.md (by request) and not in
  `tools/done.py`. The linter output it reads is from this tree with scope's compiler available
  (dead-code and proved-zero included).
* **Next step.** The four shared-type fixes under "Order of work" first (each one edit, hundreds of
  functions), then `python3 tools/readability.py --list src/bosses` in ROM order.

## Totals

```
11,810 ROM functions: 6,372 clean (54.0%), 3,372 minor (28.6%), 2,066 hard (17.5%)

reason               functions  of them hard
placeholder-name         1,661          938
placeholder-field          961          685
raw-offset                 514          457
address-name                93           45
steering                   112           90
parked-constant          1,395          942
offset-field               679          389
partial-type             1,436          363
view-cast                  800          532
magic-number               310          175
numbered-name              584          179
numbered-callee            231           68
goto                       154           94
unparsed                    12           12
constant-argument        1,284          600   (context, no weight)
```

| Top-level | Functions | Clean | Minor | Hard |
|---|---:|---:|---:|---:|
| engine | 397 | 300 | 68 | 29 |
| effects | 1,481 | 992 | 322 | 167 |
| scene | 975 | 518 | 222 | 235 |
| objects | 1,061 | 708 | 253 | 100 |
| ui | 1,870 | 1,271 | 410 | 189 |
| system | 355 | 247 | 69 | 39 |
| minigames | 164 | 105 | 29 | 30 |
| script | 232 | 162 | 58 | 12 |
| bosses | 1,353 | 353 | 721 | 279 |
| npc | 431 | 134 | 163 | 134 |
| link | 843 | 466 | 265 | 112 |
| monsters | 1,576 | 402 | 520 | 654 |
| player | 774 | 425 | 270 | 79 |
| lib | 298 | 289 | 2 | 7 |

Bosses and monsters are the least clean directories (26% each); bosses are the owner's test case ("a small model
pointed at a boss"). Most of it is minor and comes from six boss structs that open with unknown
bytes (below).

## The ten worst units (by hard functions)

| Unit | Functions | Clean | Minor | Hard | Top reasons |
|---|---:|---:|---:|---:|---|
| bosses/vanargand | 373 | 115 | 178 | 80 | partial-type, parked-constant, placeholder-name |
| npc/story_character | 196 | 23 | 93 | 80 | numbered-name, placeholder-name |
| monsters/armor | 248 | 87 | 90 | 71 | partial-type, placeholder-name, numbered-name |
| bosses/count | 175 | 42 | 63 | 70 | view-cast, raw-offset (padded SceneGraphicsActor view), partial-type |
| ui/title | 205 | 86 | 53 | 66 | placeholder-name, steering (const-local in TutorialOtenko helpers), parked-constant |
| monsters/vorn | 105 | 22 | 25 | 58 | parked-constant, placeholder-field, offset-field |
| monsters/skeleton | 94 | 12 | 27 | 55 | parked-constant, placeholder-field, offset-field |
| monsters/axe | 110 | 26 | 34 | 50 | parked-constant, placeholder-field, offset-field |
| bosses/nidhoggr | 292 | 76 | 171 | 45 | numbered-name, partial-type, placeholder-name |
| monsters/centipede | 89 | 23 | 22 | 44 | as the other monsters |

By share (units of 20 or more): monsters/skeleton 59% hard, monsters/dog 56%, monsters/vorn 55%,
scene/actor/behavior 54%, monsters/mummy 54%, scene/actor/placement 53%, scene/actor/reaction 52%.

## The ten units closest to fully clean

Ten units (289 functions) are already fully clean. Of the rest (8 functions or more), these have
the fewest functions left:

| Unit | Functions | Left |
|---|---:|---|
| engine/sound | 55 | 1 minor |
| ui/game_over | 37 | 1 minor |
| ui/hud/damage_numbers | 18 | 1 minor |
| objects/hit_switch | 17 | 1 minor |
| ui/pause/menu_transition | 16 | 1 minor |
| lib/rtc | 16 | 1 minor |
| ui/hud/level_advance | 14 | 1 minor |
| objects/hazards/directional_force | 12 | 1 minor |
| script/script_utility | 12 | 1 minor |
| effects/bursts/spiral_burst | 8 | 1 minor |

## Hard functions by reason

Primary reason (the one that gives a function the most points) of the 2,066 hard functions, and
how many hard functions have the reason at all:

| Reason | Primary | Share | Present in |
|---|---:|---:|---:|
| placeholder-name | 768 | 37% | 938 |
| placeholder-field | 423 | 20% | 685 |
| raw-offset | 343 | 17% | 457 |
| parked-constant | 297 | 14% | 942 |
| steering | 63 | 3% | 90 |
| offset-field | 39 | 2% | 389 |
| numbered-name | 36 | 2% | 179 |
| view-cast | 30 | 1% | 532 |
| address-name | 29 | 1% | 45 |
| goto | 25 | 1% | 94 |
| magic-number | 13 | 1% | 175 |

35 hard functions are hard only through a helper they call.

The commonest placeholders in hard functions are single letters standing for a value (`a` in 426,
`b` in 350, `c` 170, `r` 141, `v` 124, `d` 96, `q` 92, `m` 87). The commonest placeholder
members are the scene actor base's `field2B1` (119), `field2C2` (109), `field2B2` (93) and `pad`
(66).

## Order of work

**First, four shared fixes** (one type or helper each; the census counts what they clear):

1. **The scene actor base members.** `field2B1`, `field2B2`, `field2C2`, `field2C8`, `counter2AC`,
   `state2A8`, `behavior2AA`, `phase2A9`, `field2E6`, `field2E8`, `counter304`, `callbacks284`
   appear in 517 non-clean functions. Naming them alone turns 93 minor functions clean and 117
   hard functions minor or clean (measured by dropping those findings; the other 255 hard
   functions stay hard for other reasons).
2. **The boss structs that open with unknown bytes**: `VanargandPairAttack` (102 functions),
   `Ratatosk` (102), `HresvelgrTravelActor` (78), `GridAttackActor` (66, Nidhoggr duel),
   `DepartureActor` (56), `SabataActorState` (49), then `AreaEffectLinkState` (76, link) and
   `PhaseObject` (47). The leading bytes are probably the shared actor header; replacing the
   padding with it is what lets a reader of a boss see its state machine.
3. **Parked constants inside helpers** that every caller inherits: `SceneActorChase_SetControl`
   (284 callers), `PlayerCue_StepSequence` (113), `PlayerCue_StepSequenceEnded` (88),
   `SceneActorTerrain_InstallControl` (63), `DisplaySequence_StepSprite` (51), `Chase_SetCtl` (50).
4. **Raw offsets in shared helpers and views**: the padded `SceneGraphicsActor` view in
   bosses/count (56), `SceneActorTerrain_GetHeight` (36 callers), `ActorStatus_SetDrawableFlags`
   (24), `ActorStatus_ClearDrawableFlags` (23), the padded `SceneActorChasePlayer` view (23).

**Then by subsystem**, in ROM order inside each (`--list src/DIR`). Sizes are minor + hard:

| # | Subsystem | Left (minor + hard) | Why here |
|---|---|---:|---|
| 1 | bosses (count 133, nidhoggr 216, sabata 94, hresvelgr 153, vanargand 258, ratatosk 146) | 1,000 | the owner's test case |
| 2 | scene/actor (control, reaction, placement, behavior, registry, attachment) | 457 in scene | the framework every boss and monster runs on |
| 3 | monsters | 1,174 | worst share; mostly the base members of fix 1 |
| 4 | npc (story_character 173, otenko 52, kuro 32) | 297 | numbered names: the state and animation tables need names |
| 5 | player | 349 | numbered callees (`EnterKindTwo`, `BeginMode24`), offset-named members |
| 6 | ui | 599 | single-letter names, title-screen helpers with const-local steering |
| 7 | effects | 489 | |
| 8 | link | 377 | `AreaEffectLinkState` (fix 2) |
| 9 | objects | 353 | |
| 10 | system, engine, script, minigames, lib | 343 | small |

Total left: 5,438 functions (3,372 minor, 2,066 hard). A fix lane should report the census for its
directory before and after; the census is cheap enough to run per commit.

## Calibration

Before looking at any score, I read 80 random functions (seeded samples across every
directory) plus a few more from files that looked bad, and picked 30 I would call clean and 30
I would call bad. Then I ran the census on them.

* **My 30 clean:** 21 clean, 8 minor, 1 hard. The minors are a struct with an unknown prefix
  (`ActorReaction`, `ScriptKeyframeEntry`, `SceneStimulusState`, `GridAttackActor`,
  `HresvelgrTravelActor`: true, but invisible from the function), a parked constant inherited
  from a helper (Collectible_StartDeath, Ghoul_EnterIdleControl), and `u8 *s` in String_Hash.
  The hard one, LargeFragmentEffect_IsActive, is right and I was wrong: it casts a `u8 *` global to
  a file-local `struct FragmentStatePool { u8 unk_00[0x3C]; ... }` to reach its slots, a raw offset
  in a struct costume.
* **My 30 bad:** 23 hard, 7 minor, 0 clean. The minors each have one problem the census sees as
  one point-pair: a single parked constant (ActorGlyphTrail_UpdateParticles,
  Hud_UpdateTransientStatGauge, Otenko_UpdateBlinkPhase), one unknown member
  (SceneLifecycle_LoadFromScript's `unk5A4`), or only a numbered name (Storage_StrippedLoop48B,
  SceneActor_UpdateState26Command, GameState_IncrementCounter87C).

Changes the calibration drove: the role-only magic-number rule was replaced by role plus
include visibility; helper findings passed to callers were cut to what a helper hides (offsets,
steering, parked constants, address names), with helpers listed separately; single letters other
than `i j k n x y z p` became placeholders; gotos count per goto (up to 3); spelled-number names
(`KindFiveEntryFour`, `SevenSixFive`) and index-word names (`Counter87C`) count; padded view
structs are found per include closure (a private `struct Player { u8 pad[0x9c]; ...}` in one link
unit had made every `struct Player` user minor); `literal-param` lost its weight.

**Where it still disagrees with me.** Storage_StrippedLoop48B is a function whose body is an
empty `for` loop of 48 passes; it is plainly odd and the census only sees its name. Hud_
UpdateTransientStatGauge reaches a palette color as `(&gBgPaletteBank13Color14)[-1]`, which is an
address trick the census does not model. ActorGlyphTrail_UpdateParticles casts with a variable
offset that is always 0 (`(u32 *)(offset + (u8 *)base)`), which only the parked constant flags.
SceneActorPlacement_PlayCategoryResponseSound declares `unsigned long long soundFlags` for a
16-bit member; odd types are not measured.

## For the Fable list

* **Is a struct that opens with unknown bytes a function's problem?** The census charges one point
  (`partial-type`) to every function that uses such a type, which is most of the boss code. A
  reader of the function cannot see the gap; a model asked how the boss works can. If the owner
  thinks this belongs to the type and not the function, dropping it moves 745 functions from
  minor to clean and 69 from hard to minor (measured by removing the finding).
* **Single letters.** `s` for a string, `t` for a time, `v` for a vector are idiomatic C, and the
  census charges them. `p` is allowed. Allowing `s`, `t`, `q` and `v` too would move 276
  functions to clean and 107 more from hard to minor.
* **Generic math operands.** `Math_ApproachEighth(a, b)`, `Vanargand_Difference(a, b)`: in a
  two-operand arithmetic helper, `a` and `b` are arguably the right names. The census charges
  them like any other single letter; an exception by function shape would be a judgment rule.
* **Parked constants inherited from helpers.** `SceneActorChase_SetControl` gives 284 callers a
  minor finding. That is the rule working (a constant hidden in a helper still counts), but it
  means one helper edit decides several hundred classes.
* **numbered-name is cheap to "fix" by renaming.** A worker can rename `UpdateState26Command` to
  something fluent and wrong. The census cannot tell; the review has to.
