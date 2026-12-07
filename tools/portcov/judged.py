#!/usr/bin/env python3
"""The committed register of reviewer judgments (tools/portcov/tests/outcome_judged.json).

tools/portcov/tests/outcome_audit_c.json holds the reviewer's verdicts by recipe name.
Looked up by name alone, a failed recipe copied under a new name, or a verdict deleted
from that file, would earn full credit again. The register closes both:

* Content: every `fail` verdict (current or retired) records the blob the reviewer read
  and a hash of that recipe with the timing fields stripped. A recipe whose blob or
  stripped content equals one of them is failed whatever its name (`content_failure`).
* Deletion: the register lists every judged recipe name with its verdict and blob. The
  rebuild compares outcome_audit_c.json and the recipe tree against it (`register_errors`)
  and stops on any difference. A judgment leaves only by being retired here with a reason;
  retired `fail` content still fails.

What stays open: a recipe that is renamed AND edited (beyond the timing fields) is a new
recipe with no judgment. Only a reviewer reading it catches that.

Usage:
  python3 tools/portcov/judged.py --check
  python3 tools/portcov/judged.py --record         # after a reviewer edits outcome_audit_c.json
  python3 tools/portcov/judged.py --retire STEM --reason TEXT
"""
import argparse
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


def failed_index(register):
    """{blob or content id: (stem, reason)} for every judged or retired `fail`."""
    index = {}
    for section in ('judged', 'retired'):
        for stem, entry in register.get(section, {}).items():
            if entry.get('verdict') != 'fail':
                continue
            for key in (entry.get('blob'), entry.get('content')):
                if key:
                    index.setdefault(key, (stem, entry.get('reason', '')))
    return index


def content_failure(stem, data, register):
    """(judged stem, reason) when this recipe's blob or stripped content equals a judged
    `fail` under another name, else None. Its own name is judgment_state's business."""
    index = failed_index(register)
    for key in (blob_id(data), content_id(data)):
        hit = index.get(key)
        if hit and hit[0] != stem:
            return hit
    return None


def register_errors(reading, register, stems):
    """Every way outcome_audit_c.json or the recipe tree disagrees with the register.

    stems: the names of the committed recipes.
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
        if blobs.get(stem) != entry.get('blob'):
            errors.append(f'judged blob of `{stem}` changed {str(entry.get("blob"))[:10]} -> '
                          f'{str(blobs.get(stem))[:10]} without being recorded')
        if stem not in stems:
            errors.append(f'judgment `{stem}` names a recipe that no longer exists; retire it (judged.py --retire)')
    for stem in sorted(set(verdicts) - set(judged)):
        where = 'retired' if stem in retired else 'not in the register'
        errors.append(f'judgment `{stem}` is {where}; record it (judged.py --record)')
    for stem, entry in sorted(retired.items()):
        if not entry.get('retiredBecause'):
            errors.append(f'retired judgment `{stem}` has no reason')
    return errors


def entry_for(stem, value, blob):
    entry = {'verdict': value[0], 'reason': value[1], 'blob': blob, 'content': None}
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


def recipe_stems():
    return {path.stem for path in ARCHIVE.glob('*.json')}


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
            register['judged'][stem] = entry_for(stem, value, blobs.get(stem))
            register['retired'].pop(stem, None)
        write(register)
    errors = register_errors(reading, register, recipe_stems())
    for error in errors:
        print(error, file=sys.stderr)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
