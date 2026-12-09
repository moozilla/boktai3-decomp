# The eneexin.h strings as translation-unit markers (2026-12-09)

Lane rodata2. Evidence only: no unit was split on the strength of this note.

## What a copy means

The enemy code includes a header named `eneexin.h` with a `static inline` function that
passes `__FILE__` to a report function. agbcc emits that string literal at the point where
the inline is defined, even when no function in the file calls the inline. The scratch
test `t1.c` in this lane confirmed it. Two rules follow:

* Each copy in `.rodata` is one translation unit (TU) that included the header. String
  merging happens only inside a TU, so two copies cannot come from the same file.
* The header is included before the file's own definitions, so a copy marks the **start**
  of a TU. When a copy follows a file-name string such as `"axcom.c"`, the name ends one
  TU and the copy opens the next.

The path in each copy also records where the including file sat in the original tree:

* `eneexin.h` means the file sits in the header's own directory.
* `../system/eneexin.h` and `../enemy/system/eneexin.h` mean the file is one directory
  away from it.
* `../../skoba/enemy/system/eneexin.h` and `../../skoba/enemy/sword/../system/eneexin.h`
  mean a file under another directory tree (`skoba`), or a sword file.

The strings are unreferenced. Our build cannot reproduce them with `__FILE__` (it gives our
paths), so they stay in asm. A matching header would need `#line` or a selector macro,
and both are ruled out.

## The runs

Produced by `eneruns.py` (rodata2 scratchpad). "Before" and "after" give who owns the
ROM on either side of the run.

| Run | Copies | Name string just before | Before | After | Paths |
|---|---|---|---|---|---|
| `0824DFA4-0824E114` | 16 | none | roaming_object.c | `gSourceFileEneexC` (asm) | 11 `../enemy/system/`, 5 bare |
| `0824E11C-0824E128` | 1 | `eneex.c` | `gSourceFileEneexC` | `gSourceFileEneactC` | bare |
| `0824E134-0824E15C` | 2 | `eneact.c` | `gSourceFileEneactC` | `gSourceFileBokucomC` (ghoul.c) | `../system/` |
| `0824E168-0824E1A4` | 3 | `bokucom.c` | ghoul.c | ghoul.c | `../system/` |
| `0824E1A8-0824E20C` | 5 | none | ghoul.c | vorn.c (`vonact.c`) | `../system/` |
| `0824E23C-0824E250` | 1 | `voncom.c` | vorn_common.c | `gSourceFileSkeletoncomC` | `../system/` |
| `0824E260-0824E274` | 1 | `skeletoncom.c` | skeleton_main.c | golem_main.c | `../system/` |
| `0824E280-0824E2A8` | 2 | `golemcom.c` | golem_main.c | dog.c | `../system/` |
| `0824E2B4-0824E318` | 5 | `dogcom.c` | dog.c | `gSourceFileAxcomC` (axe.c) | `../system/` |
| `0824E320-0824E6A4` | 35 | `axcom.c` | axe.c | scene_combat_actor.c | 25 `../enemy/system/`, 7 bare, 3 `skoba` |
| `0824F124-0824F150` | 1 | none | Armor_InitCombatColliders.c | Armor_InitPartDescent.c | `skoba/enemy/sword` |
| `0824F9A4-0824F9C8` | 1 | none | play_stats.c | challenge_menu.c | `skoba/enemy/system` |
| `0824FBF8-0824FC1C` | 1 | none | SceneCharacter_GetResourceVariant.c | PaletteTransition_LoadSource.c | `skoba/enemy/system` |
| `0824FC80-0824FCA4` | 1 | none | BestiaryDisplay_CreateEntryAnimations.c | text_sequence.c | `skoba/enemy/system` |
| `08602CAC-08602CD0` | 1 | none | EffectQuad_UpdateEntries.c (asm) | librfu_rfu.c | `skoba/enemy/system` |

## What the runs imply

Clear-cut, and done in this lane:

* `vorn_main.c` held three files. This came from its three name strings (`vonfind.c`,
  `vonthk.c`, `voncom.c`), not from eneexin copies. It is now vorn_find.c, vorn_think.c
  and vorn_common.c.

Implied, but not clear-cut: the code boundaries are unknown.

* **ghoul.c** (`bokucom.c`). Eight copies sit between `"bokucom.c"` and vorn.c's
  `"vonact.c"`, so eight more TUs (enemy files with no other `.rodata`) start between the
  end of ghoul's common file and vonact.c. Also, ghoul.c's `.rodata` holds a string run
  that spans other files' strings. That run was why the ghoul table move was reverted.
* **axe.c** (`axcom.c`). 35 TUs start after `"axcom.c"` and before scene_combat_actor.c's
  `.rodata`. Their paths say they come from at least three directories: the enemy
  directory itself, a sibling, and the `skoba` tree, including one sword file. The code
  that runs from axe.c to scene_combat_actor.c is therefore about 35 source files. The
  split points need code-side evidence (call graph, literal pools, the alignment padding
  between functions) before any unit is cut.
* **roaming_object.c to eneex.c.** 16 TUs (11 one directory away, 5 in the header's own
  directory) start before the `eneex.c` name. That suggests the run before `eneex.c` (the
  header's own directory) is the enemy "system" code: eneex.c, eneact.c and their
  siblings.
* **dog.c** (`dogcom.c`, 5 after it) and **golem_main.c** (`golemcom.c`, 2 after it) are
  followed by 5 and 2 TUs before the next monster's name.
* **Single `skoba` copies** inside UI and effect ranges (play_stats/challenge_menu,
  SceneCharacter/PaletteTransition, Bestiary/text_sequence, before librfu) mark one TU
  boundary each at that point in `.rodata`. The units on either side are candidates for
  a boundary check, not a split.
* **Armor.** The sword-path copy at `0824F124` separates Armor_InitCombatColliders.c
  from Armor_InitPartDescent.c. A TU boundary lies between those two units' `.rodata`.
