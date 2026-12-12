# The save key and the gap after the last string

Tags: #gcx #scripts #gcl #text #save #comparison #boktai1 #boktai2 08D5A85C 08DD6B96 08DD6B98 0821AE04 0821AED0 0822BC6C

## The first word controls whether a save loads

At `0821AE04`, `Script_LoadScript` stores the first GCX word in
`gSaveStateSignature` (`0200060C`). `Save_WriteMainState` stamps the main
save with it and `Save_ReadMainState` requires an exact match. The word
interpreted as a little-endian Unix timestamp gives a plausible date in
each of nine builds. The producing command and local time zone are unknown.
The [linker](../tools/gclsubset/structure.py) regenerates it from UTC,
keeping U33J's `2005-06-03T12:50:31Z` by default.

In mGBA, loading a copy of local save 0004 reached the compare at
`0822BCC0` on frame 1249. The stock image passed `42A05217` in both r0
and r2 and returned 1 at `0822BCDE`. Building with
`--save-signature-utc 2005-06-03T12:50:32Z` changed only the signature.
The game compared `42A05218` to `42A05217` on the same frame and returned
0, then returned 0 on retry. Keep separate saves for such experiments.

## The fill has a length rule

For a stock contiguous image, follow the script directory sentinel.
The four words at the resolved base point to the body size, text index,
string data and a fourth section. Mask off bit 31 of the final text
offset and scan through the last NUL, with the fourth pointer as a bound.
Every gap to the next word is the corresponding prefix of `FON`.
Both Japanese B2 revisions align naturally. The European releases give
the longest observable prefix. No claim about the next letter follows.

| Game | GCX UTC date | Fill | Fourth section header |
|---|---|---|---|
| A3IJ sample | 2003-04-20 | FO | `610A0ED8` |
| U3IJ, U3IE | 2003-04-25 | FO | `610A0ED8` |
| U3IP | 2003-07-22 | FON | `610A0ED8` |
| U32J both revisions | 2004-05-17 | empty | `610A0ED8` |
| U32E | 2004-06-28 | F | `610A0ED8` |
| U32P | 2004-08-05 | FON | `610A0ED8` |
| U33J | 2005-06-03 | FO | `61120F1C` |

To repeat with local images, use the resolved positions from the trilogy
scanner. The checks reject moved banks, missing terminators and changed fill.

~~~python
from tools.trilogy import layout
from tools.gclsubset import structure

def inspect(path):
    data = layout.read(path)
    bank = layout.scripts(data)
    report = structure.inspect(data, bank.image, bank.base)
    assert structure.signature(report["saveSignatureUtc"]) == data[bank.image:bank.image+4]
    return report
~~~

## One word remains unexplained

All nine fourth sections contain one header and zero payload bytes.
In U33J, `Script_GetSectionThreeData` at `0821AED0` returns the fourth
pointer plus four, which is the body size at `08DD6B9C`. No direct call
or stored Thumb pointer was found. The two different words above are
outside the cartridge and RAM address ranges. Their origin remains open.

As a control, I cleared just this word in the local English relay image
and replayed all 6,712 inputs from save 0004 with race music 116.
No call hit `0821AED0`. The 6,369 probe records, final EWRAM and final
pixels agreed with the unmodified header run. This tests one route.
The linker retains this word, including when relocating the body.
The GCL manifest counts it as **unknown**. Neither the structural
recovery nor this control adds to the named code total.
