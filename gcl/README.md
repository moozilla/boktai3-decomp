# GCL: the game's scripts

Boktai 3's scene scripts are compiled **GCL**, the scripting language Konami
(KCEJ) made for Metal Gear Solid: the hash function, the command hashes
(`if`, `eval`, `return`, `chara`, `mesg`, `trap`, `load`, ...) and the
command-and-block interpreter all match (docs/ENGINE.md, "Command names";
docs/MGS_GCL_MATCHING.md). The compiled image is the `gcx` resource
(`08D5A85C`, `tools/assets/gcx.py`); the asset type's own hash is `gcl`.

This directory holds what we recover of the source:

* `names/`: names of hashed identifiers, one CSV per kind (below).
* `prints.csv`: English for the scripts' Japanese debug `print` strings
  (`text` as `gcx.py` prints it, `english`), shown as comments by `gcx.py dis`
  and in the Studio. `print` outputs nothing in this ROM: its handler
  (`0821B858`) evaluates the operands and converts strings to Shift-JIS into a
  stack buffer, then drops them; the output call was compiled out.
* [progress.csv](progress.csv) records byte extents and naming status. The
  [compiler](../tools/gclsubset/README.md) verifies the directory, every
  declaration and main before recording anything.

Recover editable source from a local U33J ROM with
`build/venv/bin/python -m tools.gclsubset extract`. The files go in
`build/gcl/src/`. Run `build/venv/bin/python -m tools.gclsubset build` to
compile them into a new image. For a targeted edit, try the
[scale quiz](examples/scale_quiz.md#let-jack-accept-one-less),
[Vanargand's arena](examples/vanargand.md),
[mission ranks and rewards](examples/missions.md),
[treasure chests](examples/containers.md),
[a patrolling hound](examples/patrol.md) or
[Wanted encounters and bounties](examples/wanted.md).

`names/native.csv` maps a key to a descriptive script name backed by a
specific native callback. `names/vectors.csv` records shared native option
names and the positions within each keyword. The named arguments in
`-stats(health: ..., 0, defense: ..., contact_reward: ...)` follow the
native reader. Empty positions preserve fields whose meaning is unclear.
`names/storage.csv` names a variable by its region,
offset, bit, type and array extent. A scratch slot can serve several unrelated
purposes. `names/scoped.csv` records each name with the specific procedures
that use it. The compiler rejects an alias outside its scope. The bank
check requires every listed procedure to actually access the slot.
`names/frame.csv` records hand-reviewed
names for local and argument slots with their consumers. These bindings supplement hash matches
and the names extracted from debug prints. They describe observed behavior
without claiming to recover Konami's spelling.

## Names and hashes

GCL hashes a name with `h = rotl16(h, 5) + byte` (`sub_08219BD8`) over its
**EUC-JP** bytes. GCL source was EUC-JP (KCEJ GCL reference), and the actor
keys confirm it: the game's katakana words hit 46 registry keys hashed as
EUC-JP, against 12 as Shift-JIS, 6 as UTF-8 and 13 expected by chance.

| File | Keys | Used by |
|---|---|---|
| `names/chara.csv` | `data/actor_registry.csv`, the script command table (722) | `chara KEY NAME ...` creates the entry's object; `command KEY ...` calls its routine and keeps the result |
| `names/command.csv` | native command ids | the block interpreter |

Columns: `key, name, english, confidence, evidence`. `name` is the original
GCL spelling (Japanese where the original was), `english` a translation for
reading, using the fan translation's terms where it has them (the monster list,
strings 9838-9921). A key may have several rows when different words hash
alike; the first with the best confidence is shown, the rest stay as
alternatives.

* **high**: the hash and independent evidence agree: the sprite the actor
  loads, its callback's behavior, or a debug print in the same procedure
  that creates it.
* **medium**: a coherent game word plus weaker context (a monster-list name, a
  cluster of related callbacks such as the bank, loan and storage at
  `081BC`-`081BF`).
* **low**: a hash match only.

A random word hits one of the 722 keys about 1.1% of the time, so a hit alone
is a lead. `python3 tools/assets/gclnames.py check` verifies every row;
`crack chara` lists corpus words that hash to unnamed keys (the text bank and
the scripts' debug prints) with the chance rate; `find HASH` and `hash TEXT`
help by hand. The Studio shows the names on the Actors and Scripts pages, and
`gcx.py dis` prints them with the key and English in a comment:

```
chara 扇風砲マネージャ 0x9cc2  # 9CC2 Fan Cannon Manager
local1 = (({ command ランダム p: (arg2 << 4) /* 3469 Random */ } >> 4) % arg2)
```

## Options

A command's options are a letter and values, written Konami-style by
`gcx.py dis` (`-p 2688,512,2432 -d 128`). The compiled script keeps only the
letter, so letters are the source spelling (MGS1's GCL also used letters).
What a letter means belongs to the routine that reads it:
`tools/assets/gcloptions.py KEY|COMMAND` scans the routine's code for
`Script_SeekToKeyword('p')` / `Script_GetKeywordValue('d', 256)` calls (the
letter, its default, how many values) and takes names from the matched C
(`radius = Script_GetKeywordValue('d', 256)`). `names/option.csv` (owner,
letter, name, english, evidence) adds names by hand and wins. The comment
lists what is known:

```
chara 0x99ca 0x355f -p 2688,512,2432 -d 128 -t 15 -T 4  # 99CA OrbitingParticles_CreateFromScript: -p pos, -d radius, -t duration, -T type
trap arg1 プレイヤー -m 0x14c9 -s $:P_ブロック名  # F5EB Player: -m event, -s names, -e run block
command 0x1c64 -r text#1800  # 1C64 sub_08030D9C: -r text; text#1800 "Destroy the bats on the 4 windows in the north …"
```

Keys without a recovered name show their callback's function name. `text#N`
operands get a short excerpt of the string (English when
`build/text/english.tsv` exists). About a third of the option uses in the
scripts are explained so far; the two most used routines without names are
`1C64` (message window) and `7348` (`SceneMessages_ScriptStart`).

Operand roles worth knowing:

* `chara TYPE NAME`: the registry key, then the instance's own name hash
  (MGS's `chara TYPE NAME` too; `mesg` addresses instances by that name).
* `trap AREA WHO`: `WHO` is a registry key, usually プレイヤー (F5EB, 82 of 101
  traps). `-m` is the event, default `0DD2`; `？` (14C9) and `＊` (1516) are
  the EUC-JP hashes of the full-width wildcards the source wrote.
* "chara" is GCL's word for any scripted object (キャラ); the Studio's Actors
  page is the same registry.

## The readable view

`tools/assets/gclview.py PROC` (and the Studio's Scripts page, "readable",
on by default) renders the same bytecode for reading rather than as source:
English names, named arguments, `match`/`case`, and debug prints as `# log:`
comments (they do nothing at runtime):

```
trap(area=arg1, who=Player, event=ANY, names=[block_name]):
    on_trigger:
        if arg3 == 0xdd2:
            # log: Crest on! {block_name}
            SceneObjects_SwitchPalette(id=block_name, mode=1, sound=0)
load_stage(map=0xcf70, tileset=0xf8ea, hp=0x7239)
spawn OrbitingParticles(name=0x355f, pos=(x=2688, y=512, z=2432), radius=128, duration=15, type=4)
```

It decodes into nodes (statements, values, expressions) instead of text, so it
does not depend on the Konami-style printer. `chara` is shown as `spawn
Type(name=...)`, `command` as a call; callables use the English of
`names/chara.csv` (high and medium confidence), else the callback's function
name. Procedure calls use `names/proc.csv` (our names and parameters for
library procedures: `load_stage`, `door`, `entrance_at_box`, the enemy
spawners...); a procedure's own named parameters replace `argN` inside it.

Worked examples: a whole puzzle read end to end, [examples/scale_quiz.md](examples/scale_quiz.md);
the prologue from New Game to the Sealed Prison, with its cutscene tables,
[examples/prologue.md](examples/prologue.md) (the tables: [docs/CUTSCENES.md](../docs/CUTSCENES.md));
the first dungeon room by room, [examples/sealed_prison.md](examples/sealed_prison.md).

**Story progress.** `r708[0x3C]` (`story`) is the quest log: `advance_story(value=N)`
(proc 875) raises it to N, and doors, events and conversations test it. 173
values from 0 to 194 appear, 165 of them set; `python3 tools/assets/story.py`
lists each with where it is set, its cutscene and what tests it, and the
Studio's Browse › Story shows them by chapter. A door before a one-time event
leads to the room's first-visit entrance (57) while progress is below the
event's value.

Procedure references are their own value type (GCL type 8, as against type 6
for hashes), so callbacks show by name: `on_press=open_east_door`,
`script=judge_scale_answer`, `door(scene=...)` (a scene is its entry
procedure). Every type-8 value is a valid procedure id.

## Source files

`tools/assets/gclfiles.py` (and the Studio's Scripts page, "Files") groups
the procedures into the source files Konami compiled. Procedure ids are table
slots assigned in source order, and a scene's private procedures sit right
before and after its entry procedure: 287 of the 492 scene files have all of
theirs in one contiguous run, and 89% of procedures called once are within
50 ids of their caller. So:

| File | What goes in it |
|---|---|
| scene (492) | a scene entry procedure and every procedure only it reaches, through calls and callbacks |
| library (15) | an id range in `names/files.csv`, with a category; ids 2-1875 are ordered by topic (scene setup, doors, events, objects, items, enemies...) |
| shared (101) | a contiguous run of what is left: procedures several scenes use (the largest, 1876-2595, holds 595 rooms and helpers used by 35 scenes) |

A file prints as Python-style `def`s in table order, each carrying its id:

```
def scale_setup():  # proc 5757
    spawn_scene_objects_manager(mode=1)
    ...
def proc_5764():  # proc 5764, the scene entry
    ...
```

The ID comment connects the readable view to an editable source file.
The linker keeps table IDs and physical layout separate. Over a hundred times
the next block in ROM has a smaller ID than the previous block. `--inline` (the Studio's "inline single-use helpers") expands
calls to procedures that are private to the file and called once, marked
`# inlined: name(args)`. That is for reading only: the ROM has a real call
there, and the inlined body keeps its own parameter names.

## Konami's naming, from the game's own debug prints

The scripts' `print` strings are EUC-JP developer messages that often print a
variable with its source name, in GCL's own syntax. Each label comes right
before the variable it names, so they tie names to storage:

| Source form | Example | Storage it labels |
|---|---|---|
| `$f:NAME` | `$f:st02_53_燭台シャッターフラグ` | `r708[...]:t4` (flag) |
| `$b:NAME` | `$b:st05_140エリア脱出利用カウンタ` | `r708[...]:t2` (byte) |
| `$w:NAME` | `$w:story`, `$w:現在ステージ` | `r708[0x3c]:t1`, `gs[0x740]:t1` (word) |
| `$$f:` / `$$b:` | `$$f:切替レバー中央状態` | `r700[...]` (the `$$` variables live at `02000700`) |
| `$:P_NAME` | `$:P_ブロック名`, `$:P_階数` | `argN`: procedure parameters take a `P_` prefix |
| `$:NAME` / `$$:NAME` | `$:キャラ名`, `$$:燭台状態` | arguments and locals |
| `NAME[INDEX]` | `$f:燭台点灯フラグ[d:st02_燭台スイッチ番号:53_燭台１]` | an indexed flag array |
| `d:GROUP:NAME` | `d:STORY_05_130:氷パズル正解_終了` (= 5) | a define; values print beside it |
| `@NAME` | `@st01_43_ruins_after` | a procedure (`@` calls, as in MGS4 source) |

### Variables, defines and parameters from the prints

`python3 tools/assets/gclnames.py labels` walks every `print` in the image and
pairs a label at the end of a string operand with the operand that follows
it; `labels --write` regenerates the tables below, keeping any English
already in them (English comes from `prints.csv`, then hand edits).

| File | Rows | Columns |
|---|---|---|
| `names/var.csv` | `$x:` / `$$x:` labels on `r708`, `r700` and `gs` storage | `storage` (`r708:0x66.6:t4`; an indexed flag array as `r708:0x145.0:t4(16)`), `name`, `english`, `confidence`, `conflict`, `evidence` |
| `names/define.csv` | `d:GROUP:NAME` printed beside a literal, and the `d:` index labels of flag arrays (`[d:st02_燭台スイッチ番号:27_燭台１]` with `(16,1)` = 1) | `define`, `value`, ... (`evidence` names the array for index defines) |
| `names/param.csv` | `$:P_NAME` / `$:NAME` on `argN` and `$$:NAME` on `localN`, per procedure | `proc` (call id), `storage`, `name`, ... |

Pairing rules: the label must end its string (trailing spaces, `！？・…`
allowed; the sentence tails `です` and `が不正な値になっている` are cut and
lower the row to medium); the sigil must agree with the storage (`$$` =
`r700`, `$` = `r708` or `gs`; `f` = t4, `b` = t2, `w` = t1), or the row is low.
An array description (`$b:敵設置数登録配列[]の、`) and a label with no operand
(`$f:st04_08_重量スイッチオン`) are skipped. A slot with several names, or a
name on several slots, keeps every row and says so in `conflict` (defines
compare within their group, parameters within their procedure): `proc 4969`
prints `$:P_ブロック名` for `arg2` and, inside a `trap` event block, `arg11`.

The three `@` prints (`@st01_43_ruins_after`, `@st01_43伯爵戦前へ` in
`proc_3239` and `proc_3255`) describe a common-load destination; the code
does not tie them to one procedure, so there is no `proc.csv` yet.

With names, `gcx.py dis` (and the Studio's Scripts page) prints named storage
Konami-style, the raw storage and English in the trailing comment; an index
prints as its define when the procedure's prints (or a unique define) say
which, or as a named parameter:

```
$f:st02_27_燭台シャッターフラグ = 1  # r708[0x66.6]:t4 st02_27_candle shutter flag
if (($f:燭台点灯フラグ[$:P_燭台スイッチ番号] == 1)) {  # r708[0x145.0]:t4(16) candle-stand lit flag; arg2 candle switch no.
proc_1084 0xae2c 2816 2304 7 $f:床スイッチフラグ[d:st05_床スイッチ番号:東シャッター連動134] ...
```

`gcx.disassemble(..., names=False)`, which tools parse, is unchanged.

Patterns worth following when we name things:

* Stage-scoped names start with the stage and area: `st02_27_`, `st05_130`
  (stage 05, area 130), `tw00_09_town`, `rd00_J`.
* Names are mostly Japanese nouns with English loanwords in katakana:
  `...フラグ` (flag), `...状態` (state), `...番号` (number), `...種類` (kind),
  `...カウンタ`, `...マネージャ` (a manager actor: `デモマネージャ`,
  `扇風砲マネージャ`), `..._終了` (finished).
* Procedure names seen so far are ASCII (`st01_43_ruins_after`); actor and
  routine names are Japanese (`スライム`, `ランダム`, `名前入力`).

Community MGS sources show the same shapes: `proc NAME { ... }`, `@NAME`
calls, `-x` options, `$b:`/`$i:` typed variables, `d:` defines, `'...'`
strings, `#` comments ([KCEJ GCL examples](https://github.com/metalgeardev/KCEJ_Wiki/blob/master/common/gcl/examples.md)).
The editable dialect uses numeric fallbacks such as `key(0x2502)`,
`r708.word[0x70]` and `@884()` where a spelling is unknown.

### Naming procedures (`names/proc.csv`)

Our procedure names are ASCII `snake_case`, verb first, so a script reads as
commands: `place_slime(...)`, `open_choice_menu(...)`. Native routines stay
noun first (`Slime(...)`, `NamedActor_SetRoute(...)`), which keeps the two
layers apart. Grouping by subject comes from always using the same noun for
one thing (`slime`, never also `ooze`), so a search for it finds the family.

| Verb | Meaning |
|---|---|
| `spawn_` | create an actor at the position given |
| `place_` | work out the position first (floor height, path point, box), then spawn |
| `set_` / `get_` / `is_` | write / read / test state |
| `open_` / `close_`, `start_` / `end_`, `begin_` | paired actions |
| `play_`, `add_`, `load_`, `show_` | as in English |

Variants of one procedure take a descriptive suffix (`_by_kind`,
`_at_path_point`, `_default`) or, when nothing tells them apart yet, a
number (`spawn_slime_3`). Procedures for one stage or area take Konami's
stage prefix (`st05_440_`); library procedures used across the game take
none. A Konami name from a debug print (`@st01_43_ruins_after`) wins over
ours.

### Generated names for scene procedures

`tools/assets/gclroles.py` fills in names for what `proc.csv` leaves unnamed
in the scene files, so a scene reads without `proc_N`. A scene file has a
fixed shape: the entry calls a stage setup, the doors, the enemies, the
objects, the music, and hands callbacks to cutscenes, message windows and
entrances. So:

* a scene entry takes its area's prefix (the labeling pass's area labels,
  `data/labels/areas.csv`) and its id: `white_forest_3880`, `sealed_prison_2744`,
  `scene_1928` where the area has no label;
* a procedure private to one scene takes the scene's name and its role:
  `white_forest_3874_stage`, `_doors`, `_enemies`, `_objects`, `_music`,
  `_cutscene_198` (starts it), `_after_cutscene_198` (its `onfinish=`),
  `_on_arrival` (an entrance's callback), `_after_message`, `_on_press`,
  `_exit_to_3107` (one `door_transition`), `_talk`, `_story_96`.

The role comes from how other procedures refer to it first, then from its
body (the library files of its calls, `names/files.csv`, and the native
routines it starts); `gclroles.py` lists the rules in order and counts what
each names, `gclroles.py PROC` gives one name's evidence. Repeats in a scene
take `_2`, `_3` in id order. When no role fits, a procedure is named after
its first call that is not bookkeeping (`_game_state_set_area_flag`,
`_show_stage_icon`), or `_calc` when it only computes a value. Today that is
all 492 scene entries and 93% of the 3,930 private procedures; the rest
(mostly calls to other unnamed procedures) keep `proc_N`.

```
def white_forest_3874():  # proc 3874
    scene_start(flags=1)
    ...
    if scene_is_set_up() == 0:
        white_forest_3874_stage()
        white_forest_3874_doors()
        scene_apply_reset()
        white_forest_3874_enemies()
        white_forest_3874_objects()
        white_forest_3874_music()

def white_forest_3874_doors():  # proc 3875
    entrance_at_box_911(box=0xcd22, facing=1, 2, 0, 57, white_forest_3874_on_arrival)
    door(box=0xcd23, scene=white_forest_3880, entrance=10, stage=144)
```

They are computed from the scripts each time (nothing ROM-derived is
stored) at confidence `auto`, and `gclview.Names` adds them under the
`proc.csv` rows, so the readable view, `gclfiles.py` and the Studio's Scripts
page (file titles, links on callbacks and door targets) show them. A row in
`proc.csv` always wins: to give a procedure a real name, add it there, and
the scene's other generated names stay as they are. `gclroles.py --csv`
prints them all as `proc.csv` rows to start from.

## Not names

Script procedures are table slots, not hashes: a procedure's number cannot be
cracked, so its name will be one we choose (in the style above) unless a debug
print gives the original. The font is not in JIS order either: its glyph
order is the game's own, roughly by radical (`data/charmap.tsv`).
