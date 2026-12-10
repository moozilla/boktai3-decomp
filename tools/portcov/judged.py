#!/usr/bin/env python3
"""The committed register of reviewer judgments (tools/portcov/tests/outcome_judged.json).

tools/portcov/tests/outcome_audit_c.json holds the reviewer's verdicts by recipe name.
Looked up by name alone, a failed recipe copied under a new name, or a verdict deleted
from that file, would earn full credit again. The register closes both:

* Content: every `fail` verdict records the blob the reviewer read and a hash of that
  recipe with the timing fields stripped. A newer judgment of the same recipe keeps the
  earlier `fail` in the entry's `history` (`record`), and retiring keeps it too, so every
  blob ever judged `fail` stays here. A recipe whose blob or stripped content equals any
  of them is failed whatever its name, its own included (`content_failure`).
* Deletion: the register lists every judged recipe name with its verdict and blob. The
  rebuild compares outcome_audit_c.json and the recipe tree against it (`register_errors`)
  and stops on any difference. A judgment leaves only by being retired here with a reason;
  retired `fail` content still fails.

What stays open: a recipe that is renamed AND edited (beyond the timing fields) is a new
recipe with no judgment. Only a reviewer reading it catches that.

Verdicts: `pass` (credit, less any `notShown` names), `weak` (credit less its `notShown`
names; a weak verdict that names none withholds all of the recipe's credit), `fail` (no
credit), `pending` (a recipe waiting for its first reading: no credit until it is judged).
Testbench scenarios have no recipe file: a verdict for one is keyed by its ledger ID
(`staged/KEY`) and has no blob, so it holds for the scenario as the testbench defines it.

Usage:
  python3 tools/portcov/judged.py --check
  python3 tools/portcov/judged.py --record         # after a reviewer edits outcome_audit_c.json
  python3 tools/portcov/judged.py --retire STEM --reason TEXT
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys

TOOL = Path('tools/portcov')
ARCHIVE = TOOL / 'recipes'
READING = TOOL / 'tests' / 'outcome_audit_c.json'
REGISTER = TOOL / 'tests' / 'outcome_judged.json'
# Fields a re-recording rewrites without changing what the recipe plays or claims.
TIMING_FIELDS = ('solarIrqs', 'vblanks')
VERDICTS = ('pass', 'weak', 'fail', 'pending')
# Verdicts that may carry a `notShown` list.
LISTED = ('pass', 'weak')


def blob_id(data):
    """The git blob id of these bytes (what `git hash-object` prints)."""
    return hashlib.sha1(b'blob %d\0' % len(data) + data).hexdigest()


def content_id(data):
    """A hash of the recipe with TIMING_FIELDS removed, independent of key order and layout."""
    try:
        recipe = json.loads(data)
    except (TypeError, ValueError, UnicodeDecodeError):
        return 'raw:' + hashlib.sha256(data).hexdigest()
    if isinstance(recipe, dict):
        recipe = {k: v for k, v in recipe.items() if k not in TIMING_FIELDS}
    return hashlib.sha256(json.dumps(recipe, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def verdicts_of(reading):
    return {stem: value for stem, value in reading.items() if not stem.startswith('_')}


def not_shown(value):
    """The function names a `pass` or `weak` verdict withholds credit from (its `notShown` list).

    A verdict is [verdict, reason] or [verdict, reason, {"notShown": [names]}]: the
    recipe earns credit for every function it runs except those names.
    """
    extra = value[2] if len(value) > 2 and isinstance(value[2], dict) else {}
    return sorted(extra.get('notShown') or [])


def link_credited(value):
    """The function names a `pass` of a link recipe credits in linked play (its `linkCredited`
    list; docs/DECISIONS.md row 21: each met the five conditions). A link recipe credits nothing
    else, and never in ordinary or staged play (rebuild.link_credit)."""
    extra = value[2] if len(value) > 2 and isinstance(value[2], dict) else {}
    return sorted(extra.get('linkCredited') or [])


def known_functions():
    with Path('symbols/functions.csv').open(newline='') as source:
        return {row['name'] for row in csv.DictReader(source)}


def past_fails(entry):
    """The earlier `fail` judgments of one register entry, oldest first.

    `history` was added on 2026-12-07; an entry without it (the earlier shape) has none.
    """
    history = entry.get('history') or []
    return [past for past in history if isinstance(past, dict)]


def failed_index(register):
    """{blob or content id: (stem, reason, current)} for every blob ever judged `fail`.

    current is True for an entry's current `fail` judgment, False for an earlier one
    (`history`) and for a retired judgment.
    """
    index = {}
    for section in ('judged', 'retired'):
        for stem, entry in register.get(section, {}).items():
            judgments = [(past, False) for past in past_fails(entry)]
            if entry.get('verdict') == 'fail':
                judgments.insert(0, (entry, section == 'judged'))
            for judgment, current in judgments:
                for key in (judgment.get('blob'), judgment.get('content')):
                    if key:
                        index.setdefault(key, (stem, judgment.get('reason', ''), current))
    return index


def content_failure(stem, data, register):
    """(judged stem, reason) when this recipe's blob or stripped content equals any blob
    ever judged `fail`: a current judgment under another name, or an earlier or retired
    one under any name. Its own current judgment is judgment_state's business."""
    index = failed_index(register)
    # A reviewer who judges the very content that failed before, under the same name, and
    # records a verdict other than `fail` (a pass with a notShown list, say) supersedes that
    # earlier fail for this name; under any other name the content still fails.
    own = register.get('judged', {}).get(stem) or {}
    rejudged = {own.get('blob'), own.get('content')} if own.get('verdict') not in (None, 'fail') else set()
    for key in (blob_id(data), content_id(data)):
        hit = index.get(key)
        if hit and not (hit[0] == stem and (hit[2] or key in rejudged)):
            return hit[:2]
    return None


def record(register, stem, entry):
    """Store a new judgment for stem, keeping every earlier `fail` in its history."""
    old = register['judged'].get(stem) or register['retired'].get(stem)
    history = list(past_fails(old)) if old else []
    if old and old.get('verdict') == 'fail':
        past = {k: old.get(k) for k in ('blob', 'content', 'reason')}
        if (past['blob'], past['content']) != (entry['blob'], entry['content']) or entry['verdict'] != 'fail':
            if past not in history:
                history.append(past)
    register['judged'][stem] = {**entry, 'history': history} if history else entry
    register['retired'].pop(stem, None)


def register_errors(reading, register, stems, known=None):
    """Every way outcome_audit_c.json or the recipe tree disagrees with the register.

    stems: the names of the committed recipes. known: the function names a `notShown`
    list may hold (None skips that check).
    """
    errors = []
    verdicts, blobs = verdicts_of(reading), reading.get('_blobs', {})
    judged, retired = register.get('judged', {}), register.get('retired', {})
    for stem, entry in sorted(judged.items()):
        if stem not in verdicts:
            errors.append(f'judgment `{stem}` ({entry["verdict"]}) is gone from {READING.name} '
                          f'without a newer judgment; restore it or retire it (judged.py --retire)')
            continue
        if verdicts[stem][0] != entry['verdict']:
            errors.append(f'judgment `{stem}` changed {entry["verdict"]} -> {verdicts[stem][0]} '
                          f'without being recorded (judged.py --record after a review)')
        if not_shown(verdicts[stem]) != sorted(entry.get('notShown') or []):
            errors.append(f'notShown list of `{stem}` changed without being recorded (judged.py --record)')
        if link_credited(verdicts[stem]) != sorted(entry.get('linkCredited') or []):
            errors.append(f'linkCredited list of `{stem}` changed without being recorded (judged.py --record)')
        if blobs.get(stem) != entry.get('blob'):
            errors.append(f'judged blob of `{stem}` changed {str(entry.get("blob"))[:10]} -> '
                          f'{str(blobs.get(stem))[:10]} without being recorded')
        if stem not in stems:
            errors.append(f'judgment `{stem}` names a recipe that no longer exists; retire it (judged.py --retire)')
    for stem, value in sorted(verdicts.items()):
        names = not_shown(value)
        if value[0] not in VERDICTS:
            errors.append(f'judgment `{stem}` has unknown verdict `{value[0]}` (one of {", ".join(VERDICTS)})')
        if names and value[0] not in LISTED:
            errors.append(f'judgment `{stem}` has a notShown list but is `{value[0]}`; only a pass or weak may')
        if known is not None and (unknown := [name for name in names if name not in known]):
            errors.append(f'notShown list of `{stem}` names unknown functions: {", ".join(unknown)}')
        linked = link_credited(value)
        if linked and value[0] != 'pass':
            errors.append(f'judgment `{stem}` has a linkCredited list but is `{value[0]}`; only a pass may')
        if known is not None and (unknown := [name for name in linked if name not in known]):
            errors.append(f'linkCredited list of `{stem}` names unknown functions: {", ".join(unknown)}')
    for stem in sorted(set(verdicts) - set(judged)):
        where = 'retired' if stem in retired else 'not in the register'
        errors.append(f'judgment `{stem}` is {where}; record it (judged.py --record)')
    for section in (judged, retired):
        for stem, entry in sorted(section.items()):
            if not isinstance(entry.get('history', []), list):
                errors.append(f'register entry `{stem}` has a `history` that is not a list')
            elif any(past.get('blob') is None for past in past_fails(entry)):
                errors.append(f'earlier fail of `{stem}` in the register has no blob')
    for stem, entry in sorted(retired.items()):
        if not entry.get('retiredBecause'):
            errors.append(f'retired judgment `{stem}` has no reason')
    return errors


def entry_for(stem, value, blob):
    entry = {'verdict': value[0], 'reason': value[1], 'blob': blob, 'content': None}
    if names := not_shown(value):
        entry['notShown'] = names
    if linked := link_credited(value):
        entry['linkCredited'] = linked
    if blob:
        shown = subprocess.run(['git', 'cat-file', '-p', blob], capture_output=True)
        if shown.returncode != 0:
            raise SystemExit(f'judged blob {blob} of `{stem}` is not in this repository')
        entry['content'] = content_id(shown.stdout)
    return entry


def write(register):
    REGISTER.write_text(json.dumps(register, indent=1, sort_keys=True) + '\n')


def load():
    return json.loads(REGISTER.read_text())


def scenario_ids():
    """The ledger IDs of the testbench scenarios (`staged/KEY`, `actor/...`), which a verdict may name."""
    listed = subprocess.run(['node', str(TOOL / 'run.mjs'), 'list'], capture_output=True, text=True, check=True)
    return {case['id'] for case in json.loads(listed.stdout)}


def recipe_stems():
    """The names a judgment may hold: recipe file stems and testbench scenario IDs."""
    return {path.stem for path in ARCHIVE.glob('*.json')} | scenario_ids()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--record', action='store_true',
                        help='add or update register entries from outcome_audit_c.json (never drops one)')
    parser.add_argument('--retire', metavar='STEM')
    parser.add_argument('--reason')
    args = parser.parse_args(argv)
    reading = json.loads(READING.read_text())
    register = load() if REGISTER.exists() else {'_about': __doc__.split('\n\n')[0], 'judged': {}, 'retired': {}}
    if args.retire:
        if not args.reason:
            parser.error('--retire needs --reason')
        entry = register['judged'].pop(args.retire, None)
        if entry is None:
            parser.error(f'`{args.retire}` is not a judged recipe')
        register['retired'][args.retire] = {**entry, 'retiredBecause': args.reason}
        write(register)
    if args.record:
        verdicts, blobs = verdicts_of(reading), reading.get('_blobs', {})
        for stem, value in verdicts.items():
            record(register, stem, entry_for(stem, value, blobs.get(stem)))
        write(register)
    errors = register_errors(reading, register, recipe_stems(), known_functions())
    for error in errors:
        print(error, file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
