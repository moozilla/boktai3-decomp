# Editing the released English translation

The input is the U33J Japanese cartridge and a local copy of
`latest_translation.ips`. The importer needs neither the old Windows
editor nor its project directory. It reconstructs the five components
of the release and checks the cartridge hash after applying each one
in isolation. The original files stay untouched.

From the repository root, activate the project environment and build
the game once. All recovered data, generated files and patches stay
under `build/`.

```sh
. build/venv/bin/activate
make
python -m tools.trans extract ../boktai3trans/ips/latest_translation.ips
python -m tools.trans show 1063 1182 1186 1298
python -m tools.trans build --archive -o build/english/restored.ips
python -m tools.trans build --revised -o build/english/revised.ips --rom build/english/revised.gba
```

* **Archive** preserves the 43 bytes of the original hand-written
  settings fix. On a fresh extraction the resulting *cartridge* is
  identical to the released translation. IPS serialization can differ.
* **Default** compiles two ordinary C functions to fit their original
  addresses. This leaves the old jump target and its scratch space
  free. The settings window and its left arrow both move three tiles
  left on row zero. Other rows keep their positions.
* **Revised** also applies the reviewed text in `revisions/`, labels
  the pause screen in English, draws English button hints and translates
  bike controls, course pages and result labels in sprite bank 1289. This
  is an initial revision for testing. These changes are opt-in.

One correction comes from following a number in the record book. Message
5095 called the count "Borrowed". Script 2288 fills slot 10 from the field
at 0x534. Taking a loan (978) leaves that value alone. Only 1002 increments
it, on the punishment path after 984 has tried to collect from the bank and
then from carried Soll. The revised line reads "Punished", preserving the
spacing and both variable slots.

## Making a revision

Edit the last column of `build/english/english.tsv`. The first three
columns are the numeric ID, the original English slot offset in hex
and its byte capacity including the terminator. Do not edit them to
accommodate growth. The linker reuses a gap when available, then uses
empty cartridge space starting at 08F10000. All other strings keep
their slots. Keep one row per line, with literal `\n` for a game line
break. Existing control tags are part of the text. Compare with the
same ID in `japanese.tsv`.

For a separate change set, use `--edits file.json` with a list such
as `[{"id":1186,"text":"A tiny shield. Halves sword wear."}]`.
These edits take precedence over `--revised`, which takes precedence
over the TSV file. Rebuilds leave the source files alone. Re-extracting
into an existing directory is refused. To start a second project, pass
`--project build/alternative` **before** the subcommand.

```sh
python -m tools.trans build --only game_script --edits tools/trans/revisions/sword-wear.json
python -m tools.trans build --only map_names menu_titles yes_no -o build/english/interface.ips
python -m tools.trans build --only config_menu_fix -o build/english/settings.ips
```

Each output applies directly to the Japanese image. Choose all desired
components in one build. Reusing an address in multiple components is
an error. The two original cartridge functions can be edited in
`build/english/config/`. Compile only C you trust. Each translation
unit must define exactly one function and fit the existing code slot.
`config/background.json` names the settings map cells.

## Art direction

In `art/`, each frame lists parts in draw order, with position, size,
tile, palette and flips. The first part and capacity describe the
release layout. Keep those metadata values intact. Add or remove rows
in `parts`. Lists that grow, or that need to split a shared part,
get new storage. Each tile consists of eight strings of eight palette
digits. The two pixels of a byte are displayed in reading order.

The released patch placed the parts of map frame 30 outside the archive.
Map frame 53 and menu title 210 use space inside their own sheets.
Those records are reserved so an art edit cannot silently become
a part-list edit. Some labels share artwork. Check all screens that
use a changed tile. Frame placement and byte capacity can be checked
automatically. A successful build cannot guarantee text will fit a
particular window, a tag has the right meaning, or a mod is fun.

The earlier `tools/trans/english.py` pipeline remains available for
working from the older script editor sources. This importer starts
from the published patch, including decisions made after export.

## Tests

```sh
BOKTAI_ENGLISH_IPS=../boktai3trans/ips/latest_translation.ips python tests/tools/test_trans_project.py -v
```

The optional mGBA check uses the local battery, enters the settings
screen, visits all three rows, changes the longest value and backs
out. It checks the cursor and bounds routines were reached and compares
13 complete frame buffers with the released patch. The comparison
uses the default C build without the new labels. See
[the translation notes](../../notes/english-release_2026-12-12.md)
for the text decisions and the fight that settled the sword wording.
## The dialogue after the first dungeon

The original translation includes the conversations behind the four
unreachable comparisons documented in
[After the Count](../../notes/after_count_2026-12-12.md). The original
English text and the proposed revision can now be read in context by
walking up to the two residents in Studio.

```sh
python -m tools.showcase.restorations --english
python tools/studio/serve.py
```

Open `/play?local=after-count` with local save `0015.sav`. The recording
starts from Continue. Choose **Play example** or step in at the house.
The trial supplies `build/english/revisions/after-count.json`, when present,
as 32 optional text edits. That file is a full rewording of game dialogue,
so like the imported translation it stays local and is not committed
(review of 2026-12-13; the original is on the `codex/b3-dec12-review` branch).
To read the original English, remove the `texts` list in the project and
open it again. The four script changes can be exported without the text.

One important change is the subject of line 121. The Japanese caretaker
says that someday *she herself must tell the girl*. The existing line
asks the girl to accept the loss and move on before anyone has told her.
The revised page keeps that responsibility with the speaker. The next
two pages still express her worry about how the girl will carry on.

These pages are separate from the default `--revised` menu changes.
To apply just the additional wording in an English build, pass
`--edits build/english/revisions/after-count.json`. To enable the restored
story path, apply `build/restorations/after-count.ips` as well. It only
changes the four story comparisons. Story 55 is an editorial choice.
