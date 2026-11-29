# Blind naturalness review of the whole tree (2026-11-28)

Every function under `src/` except `src/lib` (11,512 functions in 5,980 files) was judged once by a
blind Sonnet reviewer. The reviewer saw only the rubric (`tools/review/RUBRIC.md` above "Process"), a
list of functions with line ranges, and the source. It was not shown linter output, the naturalize
logs, commit messages or earlier verdicts, and it picked the harsher verdict when unsure. The result is
`notes/review/blind.tsv`. From now on it is the measure of readable-C progress and the work queue: a
function leaves the queue only when a blind reviewer calls it natural.

Tooling: `tools/review/blind.py` (`manifest`, `chunks N`, `merge`, `report`, `selfgrade`), with tests
in `tests/tools/test_blind_review.py`. A later run re-judges only functions whose text hash changed.

## Tree counts

`python3 tools/review/blind.py report`:

| category | judged | natural | minor | contrived | natural share |
|---|---|---|---|---|---|
| **tree** | 11512 | 6300 | 3020 | 2192 | 54.7% |
| bosses | 1353 | 674 | 385 | 294 | 49.8% |
| effects | 1481 | 861 | 360 | 260 | 58.1% |
| engine | 397 | 284 | 82 | 31 | 71.5% |
| link | 843 | 478 | 193 | 172 | 56.7% |
| minigames | 164 | 96 | 37 | 31 | 58.5% |
| monsters | 1576 | 583 | 475 | 518 | 37.0% |
| npc | 431 | 222 | 85 | 124 | 51.5% |
| objects | 1061 | 607 | 271 | 183 | 57.2% |
| player | 774 | 467 | 217 | 90 | 60.3% |
| scene | 975 | 494 | 272 | 209 | 50.7% |
| script | 232 | 149 | 66 | 17 | 64.2% |
| system | 355 | 190 | 124 | 41 | 53.5% |
| ui | 1870 | 1195 | 453 | 222 | 63.9% |

**Queue (not natural): 5,212 functions** (3,020 minor, 2,192 contrived).

## Blind verdicts against the workers' self-grades

`python3 tools/review/blind.py selfgrade` takes the last row per function in `notes/naturalize/*.tsv`
where the worker compiled at least one rewrite (4,379 functions; 5 have no blind row because they were
renamed or removed since). It then compares the worker's `verdict_after` with the blind verdict:

| self-grade after rewrite | functions | blind natural | blind minor | blind contrived |
|---|---|---|---|---|
| natural | 2577 | 1841 (71%) | 634 (25%) | 102 (4%) |
| minor | 1236 | 125 (10%) | 610 (49%) | 501 (41%) |
| contrived | 561 | 6 (1%) | 82 (15%) | 473 (84%) |

Of the 3,813 functions workers logged natural or minor after a rewrite, the blind reviewer calls
**1,966 natural (52%), 1,244 minor (33%) and 603 contrived (16%)**.

Workers' "contrived" is reliable and "natural" is mostly right: 71% agree and 4% are badly off.
"Minor" is where self-grading fails. Only 10% of those functions read as natural to a blind reader,
and 41% read as contrived. This confirms the calibration check at a much larger scale: a worker's
"minor" is not evidence of progress.

By area, for functions logged natural or minor (the `nat-scene` and `nat-engine` logs have no rewritten
rows):

| log | functions | blind natural | blind minor | blind contrived |
|---|---|---|---|---|
| nat-bosses-a | 272 | 106 (39%) | 119 | 47 (17%) |
| nat-bosses-b | 223 | 138 (62%) | 55 | 30 (13%) |
| nat-effects | 327 | 210 (64%) | 79 | 38 (12%) |
| nat-link | 337 | 195 (58%) | 98 | 44 (13%) |
| nat-monsters-a | 224 | 75 (33%) | 88 | 61 (27%) |
| nat-monsters-b | 178 | 63 (35%) | 81 | 34 (19%) |
| nat-npc | 405 | 181 (45%) | 131 | 93 (23%) |
| nat-objects | 493 | 246 (50%) | 153 | 94 (19%) |
| nat-player | 451 | 218 (48%) | 163 | 70 (16%) |
| nat-ui-a | 479 | 319 (67%) | 124 | 36 (8%) |
| nat-ui-b | 424 | 215 (51%) | 153 | 56 (13%) |

## Commonest tags among non-natural functions

Of the 5,212 non-natural functions, the share carrying each tag (a function can carry several):

| tag | functions | share | in minor | in contrived |
|---|---|---|---|---|
| cast-noise | 2084 | 40% | 1075 | 1009 |
| pointer-temp | 1445 | 28% | 547 | 898 |
| control-flow | 1302 | 25% | 406 | 896 |
| parked-constant | 1175 | 23% | 348 | 827 |
| decl-order | 1034 | 20% | 236 | 798 |
| magic-numbers | 824 | 16% | 511 | 313 |
| flag-accessor | 563 | 11% | 270 | 293 |
| odd-helper | 528 | 10% | 205 | 323 |
| value-reuse | 522 | 10% | 135 | 387 |
| naming | 319 | 6% | 221 | 98 |
| union-or-alias | 196 | 4% | 42 | 154 |

Cast noise is the most common complaint, but its weight is mostly in minor. The patterns that push a
function to contrived are the steering ones: pointer temps, parked constants, declaration order,
contorted control flow and value reuse. Magic numbers and naming are mostly minor-level complaints.

## Ten functions workers called natural or minor that the blind reviewer calls contrived

The quotes are the blind reviewer's evidence, as written.

1. `src/bosses/count/actor_graphics_and_basic_states.c` `SceneActorGraphics_OnDamageContact`
   (worker: minor). "Two aliases `actor` and `victim` of `owner`,
   `flags = source->statRewardFlags; victim->hitStatRewardFlags = flags;` temps, and
   `ContactCollider_TestFlags(source, 0x100)` accessors."
2. `src/bosses/sabata/combat_commands.c` `ActorEffect_StepTurn` (worker: natural). "Both branches
   repeat `direction = &actor->body.direction; *direction += 32;` and the function ends with
   `{ u32 animation = 1; actor->state = animation; }`."
3. `src/effects/bursts/fragment_effect/FragmentEffect_ShrinkAndRemove.c` `FragmentEffect_Create`
   (worker: natural). "It calls `FragmentEffect_InitCollider(fragment, a, b, c, d, 0, 0, 0)` through a
   declaration with 8 parameters although the definition takes 5."
4. `src/link/lobby/RecordMenu_LoadPlayerSprites.c` `RecordMenu_LoadPlayerSprites` (worker: natural).
   "`validSelection` is built from `goto no;`/`goto yes;` labels, `if (!payload) return;` tests an
   address-of that cannot be null, and the switch has a dead `default:`."
5. `src/monsters/armor/actor_controller_transitions.c`
   `ActorController_UpdateFixedAnimationTransition` (worker: natural).
   "`{ struct ActorControllerMotion *render = ...; u32 one = 1; render->flags |= one; }` bare block."
6. `src/monsters/muspell_head/MuspellHead_UpdateState.c` `MuspellHead_UpdateState` (worker: natural).
   "Both arms of `if ((s16)head->dead == 0)` declare the same
   `struct ContactCollider *collider = &head->bodyCollider;` and `if (head->damage > 0)` is tested
   twice nested."
7. `src/npc/manager/scene_actor_animation.c` `Actor_SetFrontBackAnimation` (worker: natural).
   "`if (kind == 1) { direction = actor->facing8 == 4 ? stride : 0; ... } else { direction =
   actor->facing8 == 4 ? stride : 0; ... }` are identical branches."
8. `src/objects/floor_switch/FloorSwitch_UpdateOccupancy.c` `FloorSwitch_UpdateOccupancy`
   (worker: natural). "`s32 found; found = 0;` is never set yet is tested by `if (!found)`, and
   `if (p->field8A) p->field8A = 0;` plus the `(struct ContactPosition *)&p->x` cast are steering."
9. `src/player/cutscene/player_cue_actions.c` `Player_UpdateTriggerAnimation` (worker: natural).
   "Jumps into switch labels with `goto dispatch;` and `goto reset;` with a fallthrough into `case 1`,
   switches on `(s32)player->tetherPhase`."
10. `src/ui/save/scene_tilemap.c` `SceneTilemap_WaitCopyDelay` (worker: natural).
    "`for (i = 0; i < 1; i++) for (j = 0; j < 32; j++) ;` has a single-pass outer loop around an empty
    delay loop."

In total, 603 functions logged natural or minor after a rewrite are blind-contrived (102 logged
natural, 501 logged minor).

## Method notes and caveats

* One pass per function, Sonnet. Earlier calibration found Sonnet agrees with itself about 90% of the
  time and with Opus 88–94%. Expect roughly one verdict in ten to move on a re-read, mostly between
  adjacent grades.
* 147 chunks of about 80 functions; each chunk keeps one directory together where possible. From
  chunk c0113 on, each reviewer took two chunks.
* Reviewers occasionally dropped a row; a final `chunks` pass picked up the 10 missing functions and
  judged them, so every function in the manifest has exactly one current verdict.
* About 10% of backticked evidence quotes do not match the source text exactly; most are paraphrases
  with "...". Verdicts and tags were validated on merge (unknown values are rejected).
* A few reviewers read source with `cat`/`sed`/`wc` instead of the Read tool; none read anything
  outside the brief.
* Reviewer tokens: about 16.8M in total (131 reviewer runs, roughly 100–220K each).
