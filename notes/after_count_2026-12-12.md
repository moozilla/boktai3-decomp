# The conversations after the Count retreats

Tags: GCL, 3004, 3120, 3121, 3122, 8796, 1155, 0802E188, 0802E698, 081CE1BC, 08E0DA87, 08E0FFA1, 08E1001F, 08E100CA, 28B7, Studio

Five conversations are present in the U33J script and text banks but
unreachable along the normal story path. A girl thinks her absent
brother might have saved the town. Her caretaker has yet to tell her
what happened to him. A man in a different room talks about his son and
the Count's withdrawal. The game already has these lines in Japanese.
The optional restoration changes four comparison operands. It adds no
dialogue and requires no replacement art.

## The evidence for a cutoff

All four tests use `$story < key(0x28b7)`. In the VM, operand tag 6
decodes the next two bytes as an unsigned literal. The encoded `06 B7 28`
therefore compares directly with 10,423. There is no name lookup at the
test. These are the only four occurrences of this key in the decoded GCL
bank. A name could have hashed to that value. Neither the name nor
whether the condition was a deliberate cut is known.

A survey of script writes to r708 word 3C found constants 1 in 541 and
543, 19 in 2787 and 194 in 1664. The other two writers are 537 and
875. Explicit setter calls top out at 193. The exception in 5079 passes
its sixth argument, supplied as 157, 162, 164 or 166 by 5075 through
5078. Loading an altered save or running modified scripts could of
course change the field. This is a claim about the stock quest.

**55 is an inferred restoration point.** In the boss setup 12941, the
Vampire callback group includes 3250, which runs 1151 and advances story
to 55. The first-dungeon case of 1151 also advances to 55. Nearby rooms
change on exactly this boundary, including 3014, 3110, 3128 and 3138.
Text 54 says that the Count seems to have retreated. The patch allows
an alternate threshold via `after_count.edits(threshold=...)`.

| Procedure | ROM address of operand payload | Effect after the change |
| --- | --- | --- |
| 3004 | 08E0DA87 | Character 11 alternates texts 53 and 60 |
| 3120 | 08E0FFA1 | Character 13 starts facing 32 and receives turning pair 6, 6 |
| 3121 | 08E1001F | Character 12 selects text 118 |
| 3122 | 08E100CA | Character 13 alternates texts 82 and 90 |

Each payload changes from `B7 28` to `37 00`. Keeping tag 6 leaves
the script sizes and directory intact. 3120 also contains two unused
comparisons of the dialogue switches against zero. They are left intact.
Changing just the story tests suffices to expose the later lines.

## Can a different path reach these lines?

The only direct GCL text references for each base are in the indicated
procedure. 3121 uses 118 twice. The other literal bases through 125 belong
to these actors and early UI scripts 1187, 1188, 1196, 1198 and 1221.
Each of the five offsets is unique in the text directory and none has a
direct ROM pointer. The message window starts at index zero. Normal page
advance increments the index, but entries 52, 59, 81, 89 and 117 all end
in `<END>`, which marks playback complete before it can advance into
these bases. No alternate C or script path was found. The general text
lookup accepts computed indices, so this is evidence about these specific
callers, not a proof about every possible computed reference.

## How a talk procedure actually runs

1155 calls 8796. It passes the last argument to option `-t` of BB34
or 8EA3. Both creation routines reach `Actor_InitBehaviorFromScript`
(0802E698), which reads the talk procedure and the `-w` ranges.
This corrects the previous interpretation of three unused arguments.
The first range governs interaction in `Actor_UpdateTargetFacing`
(0802F298), with separate angle and height checks. The next two are
used by `SceneActor_IsNearTarget` and `SceneActor_IsNearBodyPosition`.
`Actor_UpdateInteractionCue` (0802E188) picks the nearest eligible actor
with flag 800 and a script, then calls it on input. It prepares operands
but passes a null argument block. Registering a hook is distinct from
calling it when the room loads.

## Play and verify

```python
from tools.gclsubset import after_count

# Local Studio projects. Pass fixed=False for the unmodified walk.
girl = after_count.trial(speaker="girl", fixed=True)
caretaker = after_count.trial(speaker="woman", fixed=True)
patch = after_count.ips()
```

On 2026-12-12 I ran the following route in mGBA with local checkpoint
0015 at story 58, unchanged. I then applied the four IPS records to a
copy of U33J, verified the result against the assembler output, and
repeated the same inputs. A separate run redirecting the four procedures
as Studio does gave the same messages.

```text
trace off
rtc 1735732800
lux 232
fasttick 08219B24
probe call 0821AD08
probe msg 08030C84
probe bind 0802E698
probe cue 0802E188
holdt NONE 950
holdt A 6
holdt NONE 144
holdt START 6
holdt NONE 144
holdt A 6
holdt NONE 363
holdt UP+RIGHT 48
holdt NONE 137
holdt UP+RIGHT 21
holdt UP+LEFT 84
holdt UP+RIGHT 43
holdt UP+LEFT 53
holdt NONE 120
shot house
holdt UP+LEFT 64
holdt UP+RIGHT 43
holdt UP+LEFT 86
shot prompt
holdt A 5
holdt NONE 120
shot conversation
```

For the caretaker, replace the final 43 and 86 poll movements with
`holdt UP+RIGHT 47`. Both walks enter 3107 on frame 1414, 3112 on 1812,
3118 on 2186 and place the two residents via 3120 on 2195. The projects
pause in the house after 2,125 polls, with a chapter at the prompt at
2,318 or 2,236. They finish on the first page at 2,443 or 2,361.

| Test | Message frame | Original | Restored |
| --- | ---: | --- | --- |
| Girl | 2509 | 69 at 08E100F0 | 82 at 08E10137 |
| Caretaker | 2427 | 97 at 08E10045 | 118 at 08E1008C |
| Townsman, staged entrance | 1990 | 39 at 08E0DAAD | 53 at 08E0DB02 |

The addresses are R0 at 08030C84. For the girl's second conversation,
I repeated 4 polls of A and 17 of idle after the first page. This
selected 75 on stock and 90 after restoration. On otherwise identical
copies of 0015 with `story=54`, the two women still chose 69 and 97 in
both builds. With `story=55` the corrected build selected 82 and 118.

The townsman test used a separate battery staged via
`tools/assets/saves.py set` with `scene=2999 entrance=8`. After the
same Continue inputs through the 363-poll wait, use UP+RIGHT for 29,
DOWN+RIGHT for 64, UP+RIGHT for 87, UP+LEFT for 30, A for 5 and
idle for 120. The same repeated A sequence revealed 45 versus 60.
The Studio projects for the two women require no staging.
