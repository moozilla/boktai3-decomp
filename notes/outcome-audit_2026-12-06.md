# Audit of the reviewed outcomes added on 2026-12-06

Tags: #port #coverage #audit

An independent audit of the 205 recipes that gained a reviewed closing outcome right after
the ledger started to require one ([ledger integrity](ledger-integrity_2026-12-06.md)):
74 `auto/bankNNNN-continue` ([bank note](reviewed-outcomes-bank_2026-12-06.md)) and 131
`auto/` recipes ([auto note](reviewed-outcomes-auto_2026-12-06.md)). The recipes were not
changed during the audit.

## Criteria (written before any result was looked at)

The **closing predicate** of a recipe is the conjunction of the closing observations of its
reviewed sources: the last entry of `expectedOutcome`, the last sample of a `portcov-v3`
actor outcome, the last check of a named-check `outcome`, the last sample of a scene-observer
`outcome`, and `stageWitness.after`. It is evaluated with the ledger's own field definitions
(projection fields from `describeSample`, named and scene-observer fields read from the same
addresses the ledger's tick dump reads, fade levels and the Result Menu as the witness
monitor records them).

* **(a) Transition.** The closing predicate is false at the first input poll (poll 0) and
  true at the closing poll, on both engines.
* **(b) Caused by the recipe.** Control B0: the same battery, clock and solar log, every
  controller input replaced by no input, and all stage commands omitted. The closing
  predicate must be false at the closing poll number of the recipe (a control that never
  reaches that poll counts as false, and is reported).
* **(b') Caused by what the credited functions did** (stricter; mechanical aid for (c)).
  Control B1 ("load only"): the recipe's own controller input is kept up to the first poll
  at which the game has left the front end (title screen and file select) for a game room,
  then no input; all stage commands omitted. Control B2 (recipes with stage commands only):
  the input is kept, the commands are omitted. The closing predicate must be false at the
  closing poll in B1 and in B2. A recipe that passes (b) but fails (b') reaches its
  reviewed outcome by loading the battery alone (B1) or without its stage (B2).
* **(c) Says something about the credited functions.** Judged by reading the recipe, its
  input and its outcome, for a random sample and for every recipe the auto note lists as
  weak. Pass when the closing predicate names state that the credited play changes (a boss
  or actor HP, a shop or forge count, a menu page reached by the input, a room reached by
  walking, a story step). Fail when it states only that a room or save stayed loaded, or
  that time passed.

**Mechanical scope.** (a), (b) and (b') are measured on the port for all 205 recipes. On the
ROM they are measured for a random sample of 40 recipes (`random.Random(20261206)`), with the
harness comparing the full `portcov-v3` projection to the port's at every poll of the
recipe and of each control, and dumping the non-projection fields at poll 0 and at the
closing poll.

**Credit.** A recipe's credit is the set of functions in its strict ROM interval
(`rom.entries` from a partial ledger run on this branch). A function's credit "rests only
on failing outcomes" when the committed `coverage/ledger.tsv` (built before the 205 outcomes
were added) gives it no ROM agreement and every audited recipe that enters it fails a
criterion.
