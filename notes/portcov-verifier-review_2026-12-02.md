# An edited battery receives ordinary coverage credit

Tags: #port #coverage #tooling

Reviewed ledger revision `6d02d5d629` with `portcov-v3`. The shortest interval the verifier accepts is two input polls. Run the first two polls of `auto/b26` with its committed battery derivation. Both engines complete the interval. The ledger labels it `play` and credits 328 distinct C progress addresses. The recipe also lacks a reviewed closing outcome. Equality alone accepts this boot prefix.

The bank digest for checkpoint 0025 is verified before `save_for` changes its four-byte header from `fffffffe` to `000000e6`. The derived digest matches the recipe. Both engines load these edited bytes. The movie loader retains the checkpoint and derived file path, then `runMovie` assigns the evidence kind from the scheduler command count alone. An empty command list therefore loses the battery staging. The full `auto/b26` row in the baseline also says `play`.

Run from a built ledger checkout with this review's control installed and bank 0025 available:

```sh
build/venv/bin/python -B tools/portcov/tests/edited_battery.py
```

The final assertion fails on the reviewed revision. The control uses the production loader, prefix cutter, both executors and report aggregation. Independently replaying the movie under a second ID adds **0** entered and **0** paired addresses. The 328 addresses describe this witness. Other ordinary recipes can independently witness the same addresses, so the net ordinary coverage change requires a corpus rerun.

## Other controls

Run from the same ledger revision with the block build, private ROM, mGBA harness and bank 0044 installed. Check that the live replay test ran.

```sh
node --test tools/portcov/measure.test.mjs tools/portcov/replay.test.mjs
PYTHONPATH=tools/portcov:. build/venv/bin/python -B -m unittest \
  test_portcov.LedgerTests.test_strict_union_and_shortest_witness \
  test_portcov.BlockTests.test_original_and_replacement_at_same_debugger_address_have_distinct_ids
```

| Control | Observed result |
|---|---|
| Positive dual-staged replay | Both engines completed 1,842 polls with one procedure call. The intersection includes 0821AD08. |
| Delete the last poll | ROM ended after 1,841 of 1,842 polls. The interval failed. |
| Wrong sampled keys | Changing the first hold from released to A failed at poll 0. |
| One-sided HP change | Flipping one bit in the first live room actor's expected HP failed at that poll. The isolated comparison also distinguished HP 8 from 7. |
| Body identity and interval end | A shim sharing an original's debugger address received a separate trace ID. The aggregation control excluded the shim and an original first reached after closure. In the traced ROM loop the final observation returns before the next instruction is marked executed. |

The ledger owner should carry verified battery derivation into classification and enforce the reviewed closing outcome before publishing the ordinary/staged split. A shorter staged witness can also supersede an ordinary witness in the single shortest-witness map. Compute the ordinary union independently before subtracting it from the staged union.

## The Otenko outcome is invisible to the fixed observer

On the same revision, procedure 1482 creates the Tutorial Otenko controller on bank 0086. The staged port and ROM both completed 1,842 polls. A second ROM process omitted the procedure and compared against the **original staged port observations**. All 1,842 still matched. The harness correctly reported zero calls on that control and one on the positive run. The footer can catch a missing call when one is required. The projected state cannot establish that the controller was created.

An independent ROM tick dump of `gScriptedActorController` (020003C8) isolates the first missing effect. The pointer was absent at poll 1710 on both runs. At polls 1711 and 1712 it was present only in the staged run. The positive run's 768 paired bodies also reproduced from the manifest, port first-entry ticks and ROM execution maps, including three executed only at their IWRAM locations on the ROM. The intersection excluded 36 replacement traces.

Run with the same runtime and bank 0086:

```sh
build/venv/bin/python -B tools/portcov/tests/otenko_outcome.py
```

The final assertion fails because the ROM without the controller matches the staged port's observation stream. Controller presence after poll 1710 is a candidate outcome predicate. The test compares presence across executions without assuming identical heap addresses.

Ledger revision `5f0f270f80` shortened this recipe to 1,314 polls. The same command above reads the dispatch poll from the recipe. At poll 1309 both ROM runs lacked the controller. At polls 1310 and 1311 only the staged ROM had it. The omitted run still matched all 1,314 staged port observations. The positive intersection was 578 paired bodies, including three witnessed in IWRAM alone. It excluded 35 replacement traces. This revision changed only the recipe, so the other audit results above still apply.

## Erased-battery opening publication

On `dddc21cfd6`, the new opening recipe pins the correct SHA-256 for 8 KiB of erased EEPROM and supplies 17,767 input polls. Comparing the two published C address sets gives 125 additions (+1.06 percentage points) and zero removals. All additions cite `auto/t77-erased-opening@17766`. The recipe supplies no reviewed gameplay outcome, and this revision retains the same equality-only comparator. The address-set check verifies the reported gain under that comparator. Strict acceptance under the coverage plan still needs a reviewed closing observation.

Run in the ledger checkout to reproduce the report comparison:

```sh
build/venv/bin/python - <<'PY'
import csv, io, subprocess

def witnesses(rev):
    data = subprocess.check_output(['git', 'show', rev + ':coverage/ledger.tsv'], text=True)
    rows = csv.DictReader(io.StringIO(data), delimiter='\t')
    return {r['address']: r['rom_agreement_through_tick'] for r in rows
            if r['in_progress'] == 'yes' and r['rom_agreement_through_tick']}

old, new = map(witnesses, ('af3c3748a4', 'dddc21cfd6'))
added = new.keys() - old.keys()
print(len(added), len(old.keys() - new.keys()), {new[a] for a in added})
PY
```
