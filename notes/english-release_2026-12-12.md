# Recovering the English patch and testing its wording

Tags: #translation #studio #items #tooling 0817597C 08175A8C 08176020 08D6B1E4 08F00000

See [the new importer](../tools/trans/README.md) for the workflow.
The project is based on the cartridge after applying the release
`latest_translation.ips` to U33J. It was then checked against the
five individual historical patches.

| Component | Bytes different from stock | Editable source |
| --- | ---: | --- |
| game_script | 386,851 | English lines by ID |
| map_names | 3,500 | CB05 package A2DB |
| menu_titles | 3,127 | CB05 package 530D |
| yes_no | 513 | CB05 package 530D |
| config_menu_fix | 43 | Two functions and four map cells |

The combined changed-byte count is 394,034, SHA-1
`adf5e8ea861a2fb53f04fe673e54b5ac7b4e22ee`. Across the sheets
there are 41 frames and 137 uses of parts. The old map editor's
problem with fitting an English name into a short Japanese label
is a problem of part count as well as pixels. The cartridge first
reads the frame, then follows an offset relative to the package's
part table. The English patch can point outside that package.
Repacking the archive alone would lose those edits. The test grows
frame 30 from eight to nine parts and parses the resulting package.

## Text bank

The original offsets increase. The English offsets go backwards 22
times. The inserted text winds around fixed binary entries in the
same directory. Taking the following English offset as the end of
a binary entry can therefore destroy unrelated data. Establish all
82 binary bounds from the unmodified cartridge and protect them.
Decode 9,895 strings to their terminator, re-encode and compare each.
Preserve nine otherwise unaccounted zero fills. On this release
7,236 texts change spelling and 9,892 text pointers move. The clean
archive round trip checks all bytes including the gaps.

## Replacing the settings hook

The Japanese window for the first option began at column 17 with
its arrow at x=128. The widest English value needs column 14 and
x=104. Handling both in the existing functions costs 228 of the
272 bytes available for SelectionPanel_UpdateCursor, and 36 of 36
for Hud_SetConfigFirstValueBounds. The original hook's destination
at 08F00000 is untouched. Both versions entered the cursor routine
eight times and the bounds helper three times on the test route.
The cartridge frame buffers matched on all 13 samples.

The new English sleep prompt uses two lines within the 22-column
window set by PauseMenu_BeginSleepPrompt. The release split the
last letter of “Button” onto a line by itself. Nine recurring
pause labels fit the original 18 kana tile slots by sharing letter
pairs. In 530D the Japanese equivalent of BUY is a suffix of USE.
Frame 129 moves to four spare tiles so the English hints can differ.

## What takes damage?

Read IDs 1182 and 1186 alongside the Japanese. Both refer to the
damage *the sword* takes. To distinguish life loss from wear, start
from a copy of 0070, set the active sword to condition 1000, empty
all four accessory slots, then put only the indicated item on the
arms. After the usual entry inputs, repeat UP+B for 4 polls then UP
for 13. The first two contacts in mGBA gave the following readings.

| Arms | Start | Poll 1730 | Poll 1731 | Life after the enemy hit |
| --- | ---: | ---: | ---: | ---: |
| Empty | 1000 | 990 | 985 | 384 |
| Buckler (31) | 1000 | 995 | 993 | 384 |
| Power Wrist (27) | 1000 | 980 | 970 | 384 |

The wearer started at 460 life in every run. The shield halves
each wear cost before accumulation, so 10 and 5 become 5 and 2.
Effects 31 and 61 are now documented alongside the editor's
[accessory table](../tools/assets/accessory_effects.py).

The optional revision also distinguishes carrying speed (1063,
1064) from STR, keeps the sword qualifier for the magic gauntlet
(1187), and fixes the armor typo (1174). Those changes follow
the Japanese and have a different evidence basis from the two
contact tests. The rest of the script has not had a line edit.
