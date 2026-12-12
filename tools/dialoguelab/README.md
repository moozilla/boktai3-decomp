# Dialogue Lab

Explore message sequences and possible replies, compare a translation with
Japanese, preview text in the game font and review edits by bank ID. The
generated page runs offline in a modern browser. Edits live in memory.
**Export JSON before closing.** Keep the HTML, patches, worksheets and banks
local under ignored storage. They can contain game text and artwork.

## Install and generate

Put this directory at `tools/dialoguelab/` in a Boktai 3 decomp checkout.
Use the repository Python environment with its requirements (including Pillow)
and your verified Japanese `baserom.gba`. Node 18.12+ with
`Array.prototype.findLastIndex` is needed only for tests. No game build,
server or JavaScript packages are required. Run from the repository root.

```sh
nice -n 19 build/venv/bin/python -B tools/dialoguelab/dialoguelab.py
```

Open `build/dialoguelab/index.html` directly. Generation replaces that HTML.
Use `--out build/dialoguelab/other.html` to choose another destination.
The working bank defaults to `build/text/english.tsv` when present, otherwise
Japanese. Use `--target FILE` for another UTF-8 project bank with exactly one
T row per original text ID. An existing `build/assets/stages.json` can enrich
place labels. From a separate tool copy pass `--root DIR` to both Python scripts.

## Edit and apply

Search by exact `#ID`, text, portrait key or procedure. Evidence shows the
selected GCX line. Shared IDs change at every use. Identical Japanese on
different IDs stays separate. Apply records a local draft, including errors.
Review batch changes before applying. Import a saved JSON patch or a worksheet
with only the translation column edited. In worksheets keep literal `\n` for
line breaks and `\\` for a backslash. The editor shows actual line breaks.

The 8,192-character limit counts an escaped line break as two characters.
An oversized field stays in the editor. Shorten it or press Esc to discard
the pending field before navigating or exporting.

### Review answer order

A menu callback receives a slot number. Changing the words in a slot leaves
its response in place. Valid controls and layout cannot tell you whether the
translated answer still makes sense with that response.

1. Select **Choice #6206** in Cutscene 036. The opening inspector starts on
   a reply. Open Evidence to inspect the two restart steps.
2. In Working text, swap only the words inside the two `<ALTER>` pairs.
   Compare slot 0 (A) and slot 1 (B) across Japanese, Starting and Current.
   Starting appears when the initial working choices differ from Japanese.
   When a single indexed use has a mapped fork, the table also lists the
   restart step and first mapped cue. Other prompts need separate review.
3. Open **Export**. The order warning identifies the prompt, and the JSON
   button still works. Undo this example before making a real translation.

The editor, batch review and export flag edits inside answer pairs.
Reordered labels are compared with both Japanese and the starting bank.
A second comparison checks literal words when fixed controls such as
`<EXTEND=0>` remain in their slots. Trimming edge spaces helps detect swaps.
These checks cannot recognize paraphrases, judge translation intent, or
guarantee a path runs. A prompt-only edit leaves the labels unchanged and
can still change the meaning. Review those edits by hand too. Unedited
target choices are shown for comparison and receive no new order warning.
The CLI reports changed answer IDs on standard error during application.
An answer advisory alone never blocks a valid translation.

### Apply reviewed changes

Save the JSON export locally. Use the same starting bank and repeat any
`--target` option when applying the patch.

```sh
nice -n 19 build/venv/bin/python -B tools/dialoguelab/dialoguelab.py \
  --apply build/dialoguelab/dialoguelab.json --out build/dialoguelab/reviewed.tsv
```

The destination must be a new TSV. The CLI checks both banks' digest, each
starting value, edits and final project encoding. Untouched IDs revert to
Japanese by default. **`--overlay-target` retains unreviewed target rows**,
including existing control errors. Original binary entries are preserved.
No code patches or ROM are produced.

## Study limits

- Literal GCX references and selected director callbacks give static
  evidence. Computed lookups, code uses, cancellation, nested conditions
  and actual reachability can be missing. A caption can be styled text.
  Carried portrait keys are inferred and player portraits are dynamic.
- Layout defaults to 28 cells by three lines. NAME and BIKE reserve five
  wide glyphs. VAR and EXTEND reserve six narrow cells. Adjust in Settings.
  Menu cursors assume a zero start and scan separately. Playback may consume
  a glyph beyond END. The preview omits the suffix and edits must preserve
  the Japanese suffix exactly.
- Strict tag order preserves even anomalous source controls. Empty options,
  unsupported escapes and unknown glyphs block CLI application. Stock name
  entry copies two bytes per key. Changes produce advisories. Encoding
  alone cannot establish fit, callback behavior or compatibility with a
  translation's code changes.

## Tests

```sh
nice -n 19 build/venv/bin/python -B tools/dialoguelab/test_dialoguelab.py
nice -n 19 node tools/dialoguelab/test_page.js build/dialoguelab/index.html
```

The first command includes Python and Node corpus checks, in-memory bank
round trips and packaged-script tests. It exchanges the first two labels on
each eligible menu and checks that every format-valid swap has an explicit
advisory in both Python and JavaScript. The second repeats interaction checks
on a generated file. The small DOM stand-in checks event flows and markup.
It cannot verify visual layout, downloads or game playback.
