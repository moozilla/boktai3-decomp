# Judgment fixes, 2026-12-07 (wk-fix6)

Closes the two gaps in the last section of notes/rereview2_2026-12-07.md. Code:
`judgment_state` / `judgment` in tools/portcov/rebuild.py, `failed_index` / `content_failure` /
`record` in tools/portcov/judged.py. Tests (each plants the violation) in
tools/portcov/test_portcov.py: `test_pass_holds_only_for_its_blob`,
`test_every_failed_blob_stays_in_the_register`, `test_committed_register_keeps_todays_earlier_fails`.

## 1. A pass (or weak) now tracks its blob

Every verdict in tools/portcov/tests/outcome_audit_c.json holds only while the recipe is the blob in
`_blobs`, or differs from it only in the top-level `solarIrqs` and `vblanks` fields (the same allowance
fails had; a `solarIrqs` key nested anywhere else is an ordinary change). Any other change gives
"needs re-review": no credit until a reviewer records a judgment for the new blob. `weak` is treated
like `pass` (it also leaves credit). A `pass`/`weak` with no blob at all also needs re-review; a
`fail` with no blob still fails.

Recipes nobody judged (most of the corpus): unchanged. `judgment` returns None for them, as before,
unless their content equals a judged-fail blob (gap 2). They are never failed or held back for being
unjudged.

The 32 judgments of the 2026-12-06 audit had no blob. Each was pinned to the recipe blob in the commit
that wrote the verdict (f60e567cde for all 32). Against today's recipe files:

* 21 differ only in timing fields (or not at all) and keep their verdict.
* 11 were edited beyond timing after the audit and now need re-review (they lose credit at the next
  full rebuild): passes pilot-hresvelgr-central-root, pilot-nidhoggr-deck-second-phase,
  pilot-ratatosk-first-volley, pilot-ratatosk-orbit-counter, pilot-sabata-return-to-sun,
  pilot-white-forest-bomber (input, save and outcome all re-recorded); weaks lane9-clock-doll-full-moon,
  lane9-clock-doll-other-moon, lane9-eeprom-save, lane9-gun-equipment-sort,
  reachability-pause-accessory-transactions (outcome changed).

lane9-clock-doll-sunday, lane9-stop-return and reachability-screamer-defeat (fail judgments, recipes
edited since) were pending re-review; claude/wk-rereview3 (merged here) judged their new blobs: sunday
and stop-return pass, screamer-defeat fails. `--record` moved each replaced fail into `history`
(two earlier fail blobs each), and neither new pass matches any of them.

## 2. Every blob ever judged fail stays in the register

A register entry (tools/portcov/tests/outcome_judged.json) may carry `history`: a list of
`{blob, content, reason}` for each earlier `fail` of that name. `judged.py --record` appends the old
entry there when a `fail` is replaced by a different blob or verdict; `--retire` keeps it. Entries in
the earlier shape (no `history`) load and record unchanged, so the three judgments wk-rereview3 is
adding in the current format need no conversion. `--check` reports a `history` that is not a list or
an earlier fail without a blob.

`content_failure` now fails a recipe whose blob or timing-stripped content equals any of these, under
any name including its own (only the name's own current `fail` is left to `judgment_state`, which
reports the current reason). In `judgment` an own-name `fail` is checked first, then the content
match, then the pass/needs-re-review state.

History was rebuilt from every commit of outcome_audit_c.json (blob from `_blobs`, or for the first
commit the recipe blob at that commit): 14 earlier fail blobs, for the nine recipes of
notes/rereview_2026-12-07.md (one each; lane9-link-unlock-fresh-save's is the 9217d74b version briefly
judged in 54bc526a71) and two each for the four coffin-bike recipes (the 2026-12-06 version and the
version read by the first re-review). Checked: none of today's passing recipes matches its own or any
other earlier fail.

## Still bypassable

* Renamed and edited (beyond timing): a new, unjudged recipe with ordinary credit. Same as before.
* Unjudged recipes earn credit on any edit with no review (by design here; out of scope).
* A small edit of a failed recipe under its own name now needs re-review, but the same edit under a new
  name is the first bullet.
* The 2026-12-06 blobs are inferred from the verdict commit, not recorded by that reviewer; an edit
  between their reading and that commit would be invisible.
* The register and `_blobs` are plain committed files: deleting a verdict and its register entry (and
  history) in one commit, or recording a new blob with `--record` without a review, is caught only by
  reading the diff.
* Timing fields are trusted as timing-only; a change of `solarIrqs`/`vblanks` keeps any verdict.
* Fails written only in notes and never in outcome_audit_c.json are not in the history.
