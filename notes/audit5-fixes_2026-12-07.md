# Audit 5 fixes (2026-12-07, lane `claude/wk-fix5a`)

Fixes for four holes from this morning's independent audit of PRs 1156, 1158 and 1159. Each fix has a
test that plants the violation. Nothing was replayed, and the ledger was not rebuilt.

## 1. Reviewer judgments are now matched by content, and a deleted judgment is an error

**Hole.** `rebuild.judgment()` looked judgments up by the recipe file's name stem. Two things returned
full credit: a failed recipe copied under a new name, and its entry deleted from
`tools/portcov/tests/outcome_audit_c.json`. The only trace was an "orphaned judgments" summary line.

**Fix** (`tools/portcov/judged.py`, `tools/portcov/tests/outcome_judged.json`, `rebuild.py`):
* **Match by content.** Every `fail` judgment, current or retired, has its judged blob and a content
  hash in the committed register. The content hash is SHA-256 of the recipe JSON with `solarIrqs` and
  `vblanks` removed, keys sorted. A recipe whose git blob or content hash equals one of them is
  `fail` whatever its name: "same content as judged-fail `X`". This also covers a copy that differs
  only in layout, key order or the timing fields.
* **The register.** The register lists every judged recipe name with its verdict and judged blob.
  At startup, `rebuild.py` compares `outcome_audit_c.json` and the committed recipe names with it and
  stops (`parser.error`) in any of these cases:
  * a judgment is gone;
  * a verdict flipped;
  * a judged blob changed with no record;
  * a judged recipe's file is gone;
  * a judgment is not in the register;
  * a retired judgment came back.

  `python3 tools/portcov/judged.py --check` runs the same check. After a review, `--record`
  updates the register. It never drops an entry. A judgment leaves only through
  `--retire STEM --reason TEXT`, and that entry keeps its content hash.
* **The 14 `bank*-continue` leftovers** (recipes deleted 2026-12-06) are removed from
  `outcome_audit_c.json` and retired in the register. If their content returns under any name, it
  still fails.
* **Tests** (`tools/portcov/test_portcov.py`):
  * Copies under a new name all fail: exact, keys reordered, timing added, and a restored retired
    recipe.
  * A renamed-and-edited copy gets no judgment.
  * Each register violation is an error.
  * The committed files agree with the register.
* **Checked on real recipes.** Copies of `reachability-screamer-defeat`,
  `reachability-coffin-bike-mine`, `lane9-stop-return` and `lane9-clock-doll-sunday` under a new
  name all come out `fail`.

**Still bypassable:**
* **Renamed AND edited.** A recipe that is both renamed and edited beyond the timing fields is a new
  recipe with no judgment, and it earns credit until a reviewer reads it. Even a one-byte change to
  its input or outcome is enough. Only a review closes this.
* **Edits to both files.** The register is a committed file. Someone editing `outcome_audit_c.json`
  and the register together, in one commit, is not stopped. The check only makes the change visible
  in the diff, with a `retiredBecause` reason that a reviewer can question.
* **Pass and weak verdicts** are tracked by name only. No content check is needed for them, because
  they do not withhold credit.

## 2. Life-gain limits now mean life points

**Hole.** `iron-armor` and `count` declared `policy.lifeGains: { drain: 43 }` and `{ drain: 20 }`,
meaning life points ("+43 measured"). But `assess()` compared those numbers with the count of gain
events, so 43 bites would have passed.

**Fix** (`tools/pilot/standards.mjs`):
* The limit is now two named limits:
  * `lifeGainEvents` caps the number of gain events.
  * `lifeGainLife` caps the life points gained.
* Both default to 0 for drain, ability, regeneration and unknown.
* `assess()` throws on the old `lifeGains` key instead of guessing which one it means.
* The two segments now declare `lifeGainEvents: { drain: 1 }, lifeGainLife: { drain: 43 }` (20 for
  the count), which is one bite, as their comments say.
* Tests in `tools/pilot/test.mjs`:
  * Two bites of 43 fail on both limits.
  * One bite of 44 fails on life.
  * The old key throws.

**Re-assessment from the stored data** (`node tools/pilot/reassess.mjs`, no replay):
* All 32 scored segments in `chain.json` pass under the new rule.
* Read as life points, with the one event their comments state, the stored legacy limits give:
  * `iron-armor`: 1 drain event, +43.
  * `count`: 1 drain event, +20.
* No other scored segment has any drain, ability, regeneration or unknown gain.
* No segment fails, and nothing was loosened.
* Limits of this pass:
  * It cannot check the rules whose inputs were not stored (item 3).
  * Its room budget uses each segment's end max life. Max life only rose within these segments, so
    that is the largest budget a room could have had. A room that fails here fails for certain, but
    one that passes is not proven.
  * The limits were still added after both segments were kept, as the audit says. That stays true.

## 3. The pilot now stores what the fight and attack-area rules read

**Hole.** `chain.json` stored per-room `[scene, damage, frames]` and a total attack-area count, but not:
* the fights list;
* per-fight damage;
* per-room attack-area frames.

So the per-fight damage limit and the 8% per-room attack-area limit could not be re-checked from the
record.

**Fix:**
* `continuous.mjs` stores `score.fights`, `score.roomDetail` and `score.flaggedDamage` for every
  segment kept from now on, through `reassess.mjs` `storedRuleData`:
  * `score.fights` holds each fight's name, max life, frames, damage, attack-area frames and whether
    it was completed.
  * `score.roomDetail` holds every room visit in full, with its max life, attack-area frames and
    scripted damage.
* The `rooms` tuple is unchanged, so existing readers keep working.
* No values were invented for past segments. `chain.json` has a top-level `notRecorded` block that
  names the three fields and the 32 segments kept without them.
* `reassess.mjs` reports those rules as not recorded for the 32 listed segments. A scored segment that
  is missing the fields but is not listed is an error.
* Tests in `tools/pilot/reassess.test.mjs`:
  * A segment stored now fails room, fight and attack-area limits from the record alone.
  * A past segment reports "not recorded".
  * An unmarked gap fails.
  * The committed chain re-assesses clean.

## 4. Damage on a flagged walk needs a recorded cause

**Hole.** After three blind damage warnings, `advance` walks on with no guard (`story.mjs`, commit
`79237eca4d`). That knowingly takes damage the guard predicted, and `assess()` checks only amounts.

**Fix:**
* `story.mjs` brackets that walk with `p.flagWalk(true)` and `p.flagWalk(false)`.
* `pilot.mjs` marks each hazard collider that touches Django.
* On any frame where life falls, the pilot records the causes: an actor (the owner's enemy kind, or
  the collider callback's object) and an attack (the collider callback). The causes come from that
  frame and the one before.
* `sampleFrame` keeps damage taken during a flagged walk in `flaggedDamage` with those causes.
* `assess()` fails a segment for any flagged-walk damage with no recorded cause (`flaggedWalkCause`,
  on by default).
* This applies from now on.
* Test in `tools/pilot/test.mjs`: on a flagged walk, damage with a cause passes and damage without
  one fails.

**Existing segments that would not meet it.** The walk-on path landed at 08:26 PST (16:26Z), so only
segments kept after that could have used it:
* **`story-70`** (kept 16:31Z): **would fail**. Its 9 damage on the blind walk-on in 3386 has no
  recorded cause. The pilot note names it as a walk-on, and no cause was traced.
* **`earth-switches-73`** (kept 16:38Z): **cannot be decided from the record.** Its 18 damage in 3413
  is "source not traced", and the record does not say whether any of it came on a flagged walk. It
  fails the spirit of the rule either way, since the damage has no cause.
* **`story-71`** (kept 16:32Z): meets it (0 damage).
* Every earlier segment was kept before the walk-on path existed.

The pilot note's "room budget 20 of 180" is corrected to 21, which is floor(0.12 × 180). So is the
"room budget 20" for story 70's 3386, which came after its level-up to 180.

## Running the tests

```
build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"
node --test tools/pilot/reassess.test.mjs tools/pilot/test.mjs tools/pilot/checkpoint.test.mjs tools/pilot/room.test.mjs
python3 tools/portcov/judged.py --check
node tools/pilot/reassess.mjs
```
