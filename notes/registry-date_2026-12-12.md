# The date after the actor registry

Tags: #actors #data #comparison #scripts #gcx #boktai1 #boktai2

Boktai 3 has an unexplained four-byte word at `08604998`. The actor
registry ends with two zero words, then comes `42B541A1`, then a table
of palette callbacks. No direct reader of the word is known. Looking
for another copy of that value in one ROM tells us little.

The same four-byte slot exists in each of nine local builds. Interpreting
it as unsigned little-endian seconds after the Unix epoch gives the
following UTC times. The last column comes from a different object,
the header at the start of the compiled scripts.

| Build | Keys | Word address | After the sentinel, UTC | Script header, UTC |
|---|---:|---|---|---|
| B1 sample A3IJ | 626 | 08430810 | 2003-04-24 02:21:36 | 2003-04-20 04:41:28 |
| B1 U3IJ | 628 | 08577250 | 2003-05-08 11:45:01 | 2003-04-25 07:59:34 |
| B1 U3IE | 628 | 08585FA4 | 2003-06-15 03:24:08 | 2003-04-25 07:59:34 |
| B1 U3IP | 628 | 08564628 | 2003-09-24 02:02:24 | 2003-07-22 11:39:33 |
| B2 U32J rev 0 | 642 | 085AA574 | 2004-06-04 05:36:58 | 2004-05-17 01:42:04 |
| B2 U32J rev 1 | 642 | 085AA620 | 2004-07-08 04:06:15 | 2004-05-17 01:42:04 |
| B2 U32E | 643 | 085A5450 | 2004-07-30 13:57:04 | 2004-06-28 07:06:58 |
| B2 U32P | 646 | 085AAD18 | 2004-08-26 11:53:43 | 2004-08-05 11:58:43 |
| B3 U33J | 722 | 08604998 | 2005-06-19 09:57:53 | 2005-06-03 12:50:31 |

## Independent checks

* [The scanner](../tools/trilogy/layout.py) finds a large run of
  increasing 16-bit keys paired with Thumb callbacks. It walks backwards
  from a null pair. The date has no role in selecting a table. The next
  object changes between B1 and B2, while the trailer stays in place.
* It independently follows the resource directory. The same font and
  AF05 keys flank a GCX type with a title-specific lower half. The script
  directory must resolve, the section offsets must be in order, and the
  entire procedure bank and main must fit. There is no date filter.
* Across the nine builds the trailer is between 3 and 64 days later
  than the script header. In the two Japanese B2 revisions even the
  number of actor keys and the timestamp in the script header stay the
  same, while the trailer advances by 34 days.
* The byte format is a high-confidence inference. The producing command,
  whether this is registry generation or some other build step, and the
  original time zone remain unknown. No claim of an exact release date
  follows. In B3 the save signature comes from the separate GCX header
  read by `Script_LoadScript`.

The earlier [file boundary investigation](rodata6_2026-12-09.md) remains
valid. The cross-game evidence gives the field a representation without
assigning the object to an unproven translation unit.

## Reproduce

Pass local images or ZIPs with one image each. The scan emits metadata
only. The second command extracts B3's date as editable UTC text. The last
two check an edit and a round trip independently.

~~~sh
build/venv/bin/python -m tools.trilogy scan baserom.gba
build/venv/bin/python tools/romsource.py extract build/dates registry-time
build/venv/bin/python tests/tools/test_trilogy.py
build/venv/bin/python tools/data_roundtrip.py --dry
~~~

A possible trap in the previous `b12text.py gcx` search was taking a
timestamp-shaped word inside another object. For the US B2 image the
search could begin at `08C8B1EC`, 892 bytes before `08C8B568`, and
still consume the right directory terminator. On the first title, the
heuristic could also hit its loop limit without a terminator. Its actual
directory uses sorted pairs of a key and a descriptor, followed by a null
pair. The reader now follows the file pointer for all three titles.
