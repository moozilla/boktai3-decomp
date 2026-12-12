# Edit the scripts in any of the three games

This is a GCL compiler for the Game Boy Advance trilogy. It takes your
own 16 MiB cartridge image, or a ZIP with one such image. It rebuilds
the procedure dictionary, every executable script and the game startup
block. It leaves graphics, sound, dialogue banks, script headers and
native ARM code in the original image. A changed bank can also move to
unused space at the end of the image.

Start in the repository root with the project Python and Node. No game
files are distributed with this tool.

~~~sh
build/venv/bin/python -m tools.trilogy scan build/b1.gba build/b2.zip baserom.gba
build/venv/bin/python -m tools.trilogy check build/b1.gba build/b2.zip baserom.gba
build/venv/bin/python -m tools.trilogy show build/b1.gba main 34209
build/venv/bin/python -m tools.trilogy find build/b2.zip --caller 13805
~~~

`scan` locates the registry and GCX headers. See the
[date evidence](../../notes/registry-date_2026-12-12.md).
`check` executes the full source round trip. Add `--json` for one
result per image. `show` prints numeric source. `find` searches for a
direct call or reference (`--caller`), a literal registry key used by
`command` or `chara` (`--actor 0x272`), a text index (`--text 100`)
or a string in the source (`--contains`). For B3-specific names,
variable bindings and relocation of individual procedures use the
[U33J project editor](../gclsubset/README.md).

## Change the time before the opening tutorial

The two US games wait in different places. In B1 the actor takes a
duration option. In B2 a script returns the duration to a caller.

~~~sh
build/venv/bin/python -m tools.trilogy extract build/b1.gba 16060 --to build/first
build/venv/bin/python -m tools.trilogy extract build/b2.zip 13805 --to build/second
~~~

* In U3IE, change `-o(120)` to `-o(60)` in `build/first/16060.gcl`.
* In U32E, change `return(120)` to `return(60)` in `build/second/13805.gcl`.

~~~sh
build/venv/bin/python -m tools.trilogy build build/b1.gba --from build/first -o build/earlier1.gba
build/venv/bin/python -m tools.trilogy build build/b2.zip --from build/second -o build/earlier2.gba
~~~

Boot without a save or buttons. Each new image shows its original
frame 450 at frame 390. Replacing 120 with **300** instead makes a
longer packet. The entire executable section moves, and the original
frame 450 now appears at frame 630. These checks use the actual mGBA
screen, down to the last pixel. [The integration test](../../tests/tools/test_trilogy_project.py)
compares both timings and checks the original and relocated versions
of the unmodified scripts.

Select `.ips` as the output extension for an IPS file. This compiler
packs the whole executable section in the original order. Even a
one-line change can therefore shift many offsets. A relocation can
copy much of the game's script into the patch. Keep those results
local. Sharing the source change alone is usually smaller.

## What gets checked

* The first game uses sorted pairs of a full 16-bit key and a
  descriptor, ending with two zero words. Its physical block order is
  different from its key order. The later games use indexed slots, a
  single all-ones sentinel and a shared zero entry. The linker rebuilds
  both formats from the newly compiled blocks.
* The high byte of a descriptor is the local count, and the low 24
  bits are an offset within the executable body. All three games
  support the same command packets, expressions and length prefixes.
  The opt-in keyed dialect also accepts the full range of procedure
  keys inside calls and references. Integer encoding is unchanged.
* Only the decoder sees the original packets. Its output is printed
  as source, reparsed and recompiled. The original layout must compare
  byte-for-byte, including the directory and length words. Literal calls,
  references, text indices and actor keys are checked against their
  own cartridge. A shared number alone does not prove shared behavior.
* Omit the procedure numbers on `extract` to write a complete source
  tree. A project belongs to a specific input SHA-256. Create outputs
  in new paths under `build/`. The compiler refuses missing files,
  undeclared edit targets and new unresolved literal references.
* Growth moves only the procedure section including main. The loader
  follows the first section offset from the end of the directory.
  The copy goes after the last nonzero byte with a page of clearance.
  Use stock images. Modified images can have their own claims on unused
  space. The tool does not infer such claims, verify script semantics,
  or check the types and argument conventions of every game object.
* A complete numeric round trip establishes a script encoding. Many
  keys, variables and calls still need good names. The results do not
  count as native C matches or as additional fully named B3 procedures.

## Test locally

~~~sh
node --test tools/trilogy/test.js
build/venv/bin/python tests/tools/test_trilogy.py
BOKTAI_TRILOGY=build/cartridges build/venv/bin/python tests/tools/test_trilogy_project.py
~~~

The optional directory should contain only the trilogy images being
tested. The integration check starts mGBA with a temporary local image
and keeps no save, image or dump. Across the nine tested revisions
the comparison sampled 31 frames in each US retail game and U33J, and
five in each remaining image. This checks boot and the opening sequence.
Other scenes require their own play tests.
