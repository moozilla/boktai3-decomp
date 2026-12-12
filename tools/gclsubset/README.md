# Editable GCL for U33J

The compiler recovers every procedure and main as source, resolves the project's
bindings and rebuilds the directory in physical order. It also runs without a
ROM as a standalone compiler for individual numeric declarations. Neither path
accepts raw packets, stored widths or opaque operands.

For the first game’s keyed directory, the second game's slot table
or an independent numeric check of all three, see the
[trilogy editor](../trilogy/README.md).

## Edit a scene

Run these commands at the repository root with the original U33J image as
`baserom.gba` or in `BOKTAI3_ROM`. Use Node with full ICU and EUC-JP support.
No package install is required.

~~~sh
build/venv/bin/python -m tools.gclsubset check
build/venv/bin/python -m tools.gclsubset show 5761
build/venv/bin/python -m tools.gclsubset extract 5761 --to build/quiz
~~~

Edit `build/quiz/src/5761.gcl` in a text editor. Follow the
[scale puzzle exercise](../../gcl/examples/scale_quiz.md#let-jack-accept-one-less)
to change what Johnny accepts for the first question. Then run

~~~sh
build/venv/bin/python -m tools.gclsubset build --from build/quiz -o build/quiz/easier.gba
build/venv/bin/python -m tools.gclsubset locate 08E88146 --report build/quiz/easier.json
~~~

The output includes an image and a report of changed ROM ranges, call IDs and
statement locations. A source line and column are one-based. Columns use UTF-16
code units as in browser editors. With no report, `locate` uses the original
layout. To test a change earlier, edit `1430` and call `@show_publisher_logo();`
in place of `@start_boot_tutorial();`. A fresh no-save boot should show the
publisher presentation at frame 300. Or change `-index(0)` to `-index(1)` in
`6551` to start one page later at the first crawl in `tests/prologue.txt`.

To edit mission times, rewards and statue layouts, follow the
[mission exercise](../../gcl/examples/missions.md). Use `missions --info`
to see table ranges and the scripts that read them.

To edit a cutscene wait, camera motion or music cue, follow the
[director example](../../docs/CUTSCENES.md#change-a-scene).
`scene ID --info` also shows the GCL callers, callbacks and choice targets.

## Work on the whole game

~~~sh
build/venv/bin/python -m tools.gclsubset extract
build/venv/bin/python -m tools.gclsubset build --layout linked
cmp baserom.gba build/gcl/edited.gba
~~~

Leave the sources unchanged for this test. Extraction creates one UTF-8
declaration per `build/gcl/src/<call-id>.gcl` and `main.gcl`, together with
`symbols.json` (names and evidence) and `bank.json` (physical order, cross
references and unresolved names). A repeat export refuses to replace edits.
Keep the entire workspace in ignored `build/`. Source, images, patches and
debug reports contain game material.

Pass individual files after `build` to compile just those edits over the rest
of the verified stock source. Pass `--rom PATH` to preserve unrelated edits in
a caller image. It must retain the original U33J size, signature, procedure
directory, section offsets, gap, code and main. The full original ROM is still
needed to recover the sources. Keep each rebuild based on that same stock
script layout and supply all desired changes together.

### Names and syntax

* A declaration keeps the call ID. `proc 5761 judge_scale_answer` and
  `proc 5761` identify the same procedure. `@judge_scale_answer(choice: 0);`
  and `@5761(0);` make the same call. Labels check positional arguments.
  Changing their order is an error. `ref(judge_scale_answer)` passes the
  procedure as a value.
* Use `arg.choice`, `local.name`, `$scale_weight` or the numeric descriptors
  below. A named array takes a subscript, as in `$flags[2]`. Its binding
  supplies the count. A named native command looks like
  `command ChoiceMenu_Reload() -text(text(5324));`. It uses the registered
  key and keyword letters. The compiler never hashes an English translation.
* `show ID --json` reports call targets, text and field references, registry
  keys and every remaining naming blocker. `check --record` writes only IDs,
  extents, status and counts to [gcl/progress.csv](../../gcl/progress.csv).
  See [the evidence rules](../../docs/DATA_TRACKING.md). Existing provisional
  names and C callbacks are useful in source even when they earn no credit.
* The Python entry point is `from tools.gclsubset import project`. Use
  `project.catalog()`, `project.describe(id)` and `project.locate(address, report)`.
  `image, report = project.rebuild({5761: source}, rom=bytes_or_none)`
  writes no files. ID zero denotes main. Other IDs are table slot plus one.

### Callback arguments

`arg.name` reads the current procedure frame. A trap, delayed task, key
trigger or repeated block supplies its own callback arguments. Named slots
in those blocks use `callback.name`. The compiler resolves them after all
options are parsed, so the capture list can follow the body.

* `Trap_DispatchEvent` passes actor kind, box ID, event and contact X/Y/Z,
  then four words and four names from the trap. Its capture slots store 16 bits.
* A delayed task or key trigger copies up to eight arguments. Inside the
  deferred block, only those copies are available. The original locals have
  gone out of scope.
* A repeated block receives one group of arguments per iteration. The
  printer recognizes a column counting up from zero as `callback.index`.

Unidentified slots remain numeric. In particular, a slot never receives
credit for a name inferred solely from the outer procedure's parameter at
the same position.

### Edit individual arguments

Each packet in `describe`, `locate` or `report["changes"]` includes an
`arguments` array. For example the call to 914 in procedure 6161 has four
integer arguments named `x`, `z`, `facing` and `entrance`. Use
`project.arguments(6161, address, source=None, base=None)` for the innermost
statement under a cartridge address. Pass both the exact edited source and
its live procedure block address after moving or recompiling it.

* `start` and `end` select just the literal via JS `source.slice(start,end)`.
  These are UTF-16 code units. Apply multiple edits in descending order and
  recompile to refresh all offsets. Line and column are one-based.
* `operandAddress`, byte `size` and procedure-relative byte `offset` describe
  the encoded operand. Changing a literal may resize its enclosing packets.
* `value` is signed. `index` starts at zero within a call or option, excluding
  a registry key. `name` is the known procedure parameter or null. `option`
  (its friendly name when known) and `letter` identify a native option.
* Only direct integer literals are replaceable. Computed values, references,
  callbacks, conditions and signs separated from digits by comments are skipped.
  Their positions still count toward `index`.

### Find an original stage

A door picks a procedure, a numbered entrance and a persistent stage.
The same room can be reached under several stages. A stage can also
have separate scenes for a boss introduction and the fight itself.

~~~python
from tools.gclsubset import project, rooms

stage = rooms.stage("st06_16")     # or rooms.stage(512)
assert stage["scenes"] == [6160, 6165]
for edge in stage["arrivals"]:
    print(edge["id"], edge["line"], edge["scene"], edge["entrance"])
print(rooms.stages(2814))           # stages 25 and 26
print(project.describe(2758)["evidence"])
~~~

Stage 512 gives Vanargand's retry advice in 979, when the dungeon is 6
and story is below 188. Procedure 6162 sends the player to procedure
6165 at entrance 47 with that stage. Keeping only the correct map and
player position can lose the hints.

The IDs come from literal transition arguments in the original game.
`scenes` lists direct destinations. A redirect such as 2203 can schedule
a call to 1775. The latter appears separately under `forwardScenes`.
Each arrival records the original caller, address, line and entrance,
whether it is a retry, and any alternative stage IDs for the destination.
Conditions still apply. Dynamic routes have no inferred stage.

`project.catalog()` and `describe()` expose `stageIds`, `stageKeys`,
`stageOwners`, `stageRole` and `stageShared` when known. The room view's
`stage` field is still the map, tileset and HP data. `stageIds` and
`stageKeys` retain stock provenance during editing. A door site's
`destination` reports the stage selected by its current arguments.
See [the stage evidence](../../notes/gcl_2026-12-12.md) for the rules
used to assign names and preserve aliases.


### Change a destination

`rooms.route(scene_id, entrance, stage_id=None)` checks a direct stock
arrival against a player placement at the destination. It returns the
stage number, original key, matching transitions and placement guards.
For 6195 at entrance 102, specify a stage such as `stage_id=523` or
`stage_id="battle_drive_st03"`. All five share the entrance.

~~~python
from tools.gclsubset import project, rooms

door = next(site for site in rooms.scene(2799)["sites"]
            if site["kind"] == "door" and site["args"]["scene"] == 2794)
change = rooms.retarget(door["id"], door["address"], 2759, 7)
assert change["route"]["stage"] == 16
image, report = project.rebuild({door["id"]: change["source"]}, layout="redirect")
~~~

For a second edit, pass the current `source` and, if moved, `base` as
the current address of the containing procedure. Use the door's new
address from the latest room inspection. This edits only the scene ref,
entrance and stage of a literal call. The box, facing, surrounding branch,
callbacks and any other exits stay as written. Shared callers require
`allow_shared=True`. Missing evidence, dynamic exits and ambiguous
destinations fail before changing the source.

On a copy of save 0004, walking down and left through this door led to
the weight switch junction. Substituting 6165 and 47 started Vanargand
on stage 512. The dungeon still read 0 and story 23. This API cannot
make a save meet story conditions, change the dungeon, guarantee the
return route or make a guarded arrival unconditional. Check those
before committing a new route to a playthrough.


### Change one room object

`build/venv/bin/python -m tools.gclsubset room 3161` finds four floor traps
in a helper called by the scene. To change the first one, inspect the exact
source and edit its cell coordinates. The helper adds 128 on X and Z.

~~~python
from tools.gclsubset import project, rooms

room = rooms.scene(3161)
trap = next(s for s in room["sites"] if s["kind"] == "floor_trap")
edit = rooms.edit(trap["id"], trap["address"], {"x": 1280, "z": 1024})
edits = {trap["id"]: edit["source"]}
image, report = project.rebuild(edits, layout="redirect")
updated = rooms.scene(3161, edits, report)
~~~

Every site gives the caller ID, statement address, source line, helper name,
target call ID, path from the scene, enclosing tests, argument types and values,
and the names of replaceable integer literals. `center` is present for helpers
known to use cell coordinates. A forwarded value may be known at the call
site while the operand itself is dynamic. Such a value is read-only. Raw
coordinates can still be invalid terrain or overlap a neighbor. Verify
placements in play before keeping them.

For reward containers, `position` records the terrain-adjusted initial X, Y,
Z and flip, given a unique HP resource and literal arguments. Pass an HP
key or an edited `hp.decode` map to `rooms.item_position(hp, x, z, facing)`
to preview the same computation. See the [prison reward example](../../gcl/examples/containers.md)
for spawn modes, callback arguments and the placed and collected flag tables.

For supported patrols, inspect `variants` for dispatch choices and
`selected` for the first procedure called by the switch. `position` records
the initial point on a known path. `rooms.enemy_position(hp, path, point)`
accepts the same HP representations as item placement. A numeric key
inside `key(...)` can be edited as `name` for verified enemy sites.
Check `warnings` and `nameConflicts` on the revised scene. The latter
lists other enemy addresses using the same ID, including alternate
branches. See the [White Forest patrol](../../gcl/examples/patrol.md).

`rooms.scene(id, edits, report, actor_state=state)` accepts optional
`records` (occupied slots with integer `scene`, `name`, `ticks`), boolean
`tracking`, current registry `count`, and live `actors` with integer `name`.
Omit `tracking` for a preboot save. `rooms.actor_records(game)` extracts
records from its GameState bytes. For an on-device check use
`rooms.actor_state(ewram)` locally and pass just the small state dictionary.
Warnings describe snapshot conditions and possible conflicts. Other
scripts may remove or create records or actors before this call runs.

`rooms.ids()` returns the sorted stock scene entry IDs without building the call graph.
`rooms.scene` walks direct calls, retaining alternate routes and marking
deferred inline code. It does not simulate the script VM. Stored procedure
references contribute to possible owners without being treated as placement
calls. Stages with different conditional map loads have no unique top-level
`stage`. Inspect their individual sites instead. Before linking preview edits,
addresses are relative to each original block. With a rebuild report pass the
same edit dictionary for relocated addresses. Re-edit with the exact current
source and the live procedure base, using `base + edit["offset"]`.

`rooms.edit` refuses known shared scripts by default. Use
`allow_shared=True` only to deliberately change all callers. Dynamic calls
and unknown native callbacks can introduce additional users. Use the more
specific entrance API below to move the player independently of a box.

### Change one entrance

Use the address of a call in the entrance *caller*, such as the 914 packet in
6161. `project.place_player` returns revised source. It leaves the shared
helper and every other entrance untouched.

~~~python
caller = project.describe(6161)
call = next(q for q in caller["packets"] if q.get("target") == 914)
edit = project.place_player(6161, call["address"], 880, 1440)
image, report = project.rebuild({6161: edit["source"]}, layout="redirect")
start = report["changes"][0]["address"]
again = project.place_player(6161, start + edit["offset"], 900, 1450,
                             edit["source"], base=start, changed=[6161])
~~~

* Direct calls to 914–918 get new X/Z literals. 917 and 918 retain the saved
  facing direction, reported as null. Coordinates must fit signed 16-bit words.
* At a box (909–913, 921, 922, 924, 925) the edit expands the callee in place,
  preserving the appearance-point test, box export and callbacks. It inserts
  one call to 932 to override X/Z and recompute floor height before 928 starts
  the entrance motion. With doors (919, 920) it keeps the existing call to
  961 outside the guard and sets coordinates on the existing 932 call.
* The result identifies the original `target`, the entrance number, facing,
  `kind` (direct, box, door or override), line, column and next editable byte
  offset relative to the new procedure block. For repeated edits use the exact
  current source, block address and changed procedure IDs. The helper rejects
  dynamic arguments, callback contexts, interior comments it would erase, and
  known changes to the position or motion helpers.
* These coordinates specify initial placement. Walking, an arrival callback,
  a collision or knockback can move the player afterwards. Check the floor and
  nearby walls in the scene before saving an edit.

### Watch variables

`project.fields(pid)` lists type and storage descriptors. Omit the ID for the
whole bank. For an edit, use the `descriptors` in its rebuild change record.
The corresponding `fields` array lists the storage keys. Each record has `storage`, optional `name`, `verified`, `evidence`,
`region`, `pointer`, `offset`, `type`, `width`, `signed`, `bit` and `count`.
Temporary slots can have different meanings in different procedures.
For example, `r700.word[0xf6]` is `$statue_layout` in 1218 and
`$shutter_x` in 2787. The whole-bank descriptor exposes `contexts` for these
fields instead of a single name. Each context has `procedures`, `name`,
`verified` and `evidence`. Use the numeric spelling outside those procedures.

Dereference the little-endian pointer in EWRAM first. The engine moves the
three regions based on a timer. For an EWRAM snapshot of 256 KiB, use

~~~python
weight = next(f for f in project.fields(5761) if f["name"] == "scale_weight")
address, value = project.read_field(ewram, weight)
~~~

Indices start at zero. Add `width * index` to the field offset, or add
`(bit + index) // 8` and select bit `(bit + index) % 8` for packed flags.
The signed types are word and key (16 bits) and int (32 bits).

### Layout and limits

The [structural fields](../../notes/gcx-layout_2026-12-12.md) include a
Unix timestamp that the game checks against the main save. Every build
defaults to `2005-06-03T12:50:31Z` for U33J compatibility, regardless of the
current date. `bank.json` reports this under `saveSignatureUtc`.
To **deliberately require a separate save**, set `--save-signature-utc`
(or `project.rebuild(..., save_signature_utc=...)`) on an offline image
and use a separate save file. Changing it invalidates existing main saves
for that image. Live redirects reject this option.

`overlay` keeps fitting blocks in their original locations. Old unused suffixes
are unreachable because the VM respects the packet length. A growing procedure
moves to word-aligned tail space and the compiler updates its 24-bit offset.
The body size still locates the original main. `linked` instead generates a
contiguous directory, size words, procedures and main. If that layout grows,
the entire body moves with the word before it and the GCX section offsets are
updated. Use a fresh boot for this case. The game caches section pointers in
RAM. `auto` prefers overlay and switches to linked when main or ID 1 changes
size. ID 1 must remain first with zero locals. Every other zero slot falls
through to its offset. To define a new call ID, put a new declaration in one
of those slots and explicitly use `--allow-new`. The compiler rejects calls
to zero slots without definitions.

The default allocation starts at `08E88144`. Use `--free-start 08F10000`, or
`free_start=0x08F10000` in Python, to reserve space for another patch. Occupied
or out-of-image allocations fail. Claims that consist entirely of zero bytes
cannot be detected, so reserve them explicitly. Returned ranges use half-open
GBA addresses. For a running session, install moved bodies before changing
slots and wait for a new call. Use `--layout redirect` to append every edit,
including equal-size and smaller blocks. Redirect mode rejects main and ID 1.
It leaves every old packet intact for suspended continuations and reports
bodies first, then pointer writes. Pause the emulator during installation.
A prior redirection still executes old code until it returns. Keep earlier
allocations reserved and use a fresh `free_start` on subsequent installs.

Verification follows each directory entry and main through the engine's
layout. It checks registry keys, static procedure targets, text indices,
constant array bounds and storage limits. It cannot check dynamic bounds,
handler contracts, every indirect call, or the gameplay consequences of an
edit. The optional mGBA test drives the real scale judge over all 19 weights,
three questions and cancellation. It stubs the scene side effects.

## Standalone numeric compiler and lab

From this directory with Node 19.7 or a recent Node with full ICU and EUC-JP support. No package install or generated files are needed.

~~~sh
nice -n 19 node test.js
printf '%s\n' 'proc 42 { eval(62); @7(arg0); }' | nice -n 19 node cli.js
nice -n 19 node test_lab.js
ROM="$(git rev-parse --show-toplevel)/baserom.gba"
nice -n 19 node audit.js "$ROM"
nice -n 19 node test_edit.js "$ROM"
~~~

`tools/test_all.py` runs all of these through `test_gclsubset.mjs`; the ROM audit is skipped when `baserom.gba` is absent. The audit is the strong check: every one of the 5,616 procedures (including the zero-offset ID 1), the main block and the relinked directory recompile from printed source to the ROM's exact bytes.

The first two commands work independently of the report. The optional page smoke test exercises the scripts with minimal stand-ins for controls. The last two require the local Japanese game image. They open it read-only, print aggregate results and never create extracted scripts, patches or images. The audit checks the cartridge code and assumes the repository's original image, without a full-file digest check.

The CLI reads one source unit from standard input and prints normalized source, byte count and hex for that unit. It does not read a game file. Open the adjacent `index.html` for a live editor. Keep the files together for offline use.

## Authoring

Synthetic example with a variable, a call, a native command and two kinds of block.

~~~text
proc 42 locals 1 {
  local1 = arg1 + 3 * 2;
  if (local1 > 80) {
    @7(local1);
  } elif (arg2) {
    command(key("demo")) -p(4, -3, 100) -e({ @5(ref(3)); });
  } else {
    r708.bit[0x34, 1](8, arg1) = 1;
  }
}
~~~

Values are symbolic where the encoding distinguishes roles. For example, 7 is an integer, key(7) is a 16-bit hash, ref(7) is a procedure reference, text(7) is a bank index and @7() calls a procedure. The native command call(7) has a different encoding. arg0 reads the current VM result. Inline block values in expressions execute and supply a result according to Script_EvalExpression. No execution occurs here.

The project printer shortens a block returning a single call when it supplies a
value. `if (@scene_is_set_up() == 0)` compares the returned value. In
`if (@scene_is_set_up())` the compiler still emits the expression wrapper so
`Script_EvalExpression` executes the block. Likewise, an uppercase registry
name such as `Solar_GetLevel()` calls a native command and reads the result.
A query accepts positional arguments followed by named, single-value options.
Use a full block to pass multiple values to one option. Braces on their own
preserve a block address for a deferred callback, for example
`-on_trigger({ @7(); })`.

The standalone grammar (without project-specific bindings) is

~~~text
unit      ::= "main" block | "proc" uint ["locals" uint] block
block     ::= "{" statement* "}"
statement ::= "@" uint args ";"
            | name args ("-" letter args)* ";"
            | expression ";"
            | "if" "(" expression ")" block
              ("elif" "(" expression ")" block)* ["else" block]
            | "switch" "(" expression ")" "{"
              ("case" expression block)* ["default" block] "}"
args      ::= "(" [expression ("," expression)*] ")"
atom      ::= uint | "-" uint | string | argN | localN | variable | block | "@" uint args
            | "key" "(" (uint | string) ")" | ("ref" | "text") "(" uint ")"
            | "expr" "(" expression ")" | "(" expression ")"
variable  ::= region "." ("word" | "byte" | "key" | "int") "[" uint "]" [index]
            | region "." "bit" "[" uint "," uint "]" [index]
index     ::= "(" expression "," expression ")"
region    ::= "gs" | "r708" | "r700"
name      ::= eval | call | return | print | mesg | chara | trap | load
            | map | restart | command
~~~

Use decimal or lowercase 0x-prefixed hexadecimal integers. Strings use JSON double quotes and escapes. A # comment runs to newline. Option letters are single ASCII letters. Repeats, case, order and empty option lists matter. The control forms lower to native if and switch with positional arguments and ordered i/e or c/d options.

Expressions use atoms with these operators, lowest precedence first.

~~~text
=                  right associative, local or variable on the left
||
&&
|
^
&
== !=
< <= > >=
<< >>
+ -
* / %
- ! ~              prefix
~~~

Other binary operations associate left. An expression statement always emits one expression packet. Inside an argument, condition or index, an operator tree automatically becomes an expression packet. Use expr(x) to require a packet even for a leaf or to nest one. Parentheses alone just group. A minus immediately before a numeric token makes a signed literal. Write -(3) to emit unary negation instead. The VM uses postfix evaluation, including both operands for logical operations. No constant folding or algebraic rewriting occurs. Canonical printing shows expression wrappers in operand positions, decimal integers and numeric hashes even when the author used names.

## New dialogue and choices

Build single pages, a sequence, or a choice. Existing text records can be
replaced by ID. New IDs start at 9977 and must be consecutive. A message
uses one ID per page followed by a completion record. A NUL by itself tells
`MessageWindow_UpdatePageAdvance` to read the **next** text ID. The book
appends the completion record for each message. For raw edits the builder
adds one at the end of the new range if missing.

~~~python
from tools.gclsubset import dialogue, project

book = dialogue.Book()
start = book.message("<LABEL=OTENKO>Master Otenko</LABEL>:\nHold still, Django.",
                     "That stone just skipped\na beat. So did you.")
ask = book.choice("What will wake the stone?", "A heartbeat", "A sunbeam")
talk = f"""proc 16000 {{
  @begin_event(0, 1);
  command MessageWindow_SetMessageTable() -text(text({start}));
  @message_then(ref(16001));
}}"""
menu = f"""proc 16001 {{
  $message_pending = 1;
  @open_choice_menu_default(key(0x4bb5), ref(16002), 0, 0, 0);
  command ChoiceMenu_Reload() -text(text({ask}));
}}"""
response = """proc 16002 {
  if (arg1 == 0) {
    @place_life_crystal(key(0x68da), 768, 1024, 20, 3, 7);
  } elif (arg1 == 1) {
    @place_orb_source(key(0xe811), 0, 4, 896, 1152, 7, 600, 60);
  }
  @end_dialogue();
}"""
image, texts = dialogue.rebuild(book.texts)
edits = {16000: talk, 16001: menu, 16002: response}
image, report = project.rebuild(
    edits, rom=image, allow_new=True, layout="redirect",
    free_start=texts["freeStart"] + texts["freeUsed"], text_count=texts["textCount"])
~~~

This adds the conversation without changing the story route. To enter it in
the Solar Station passage, also set procedure 2800 to
`proc 2800 { @enter_at_position_then(896, 1408, 0, 16, 57, ref(16000)); }`
and remove the original crystal placement from 2801. This short test replaces
the normal exits in that room. Start from entrance 57 on a temporary save.
Selection uses zero-based `arg1`, with −1 for cancel. Strike the new prop with
B, then hold A to collect its pickups. Doll 2 randomizes the effect in 1180.

`dialogue.inspect(page)` checks the native three-row message window and
returns the measured widths. English uses the stock narrow font. Characters
in the wide font occupy two cells. Use line breaks or `\n`, `<WEIGHT>` for
emphasis, and `<LABEL=OTENKO>` for a speaker. Close paired tags. This API
supports checked dialogue markup, without arbitrary byte escapes or binary
record replacement. Keep literal `-text(text(N))` operands on the commands.
The window stores the script pointer and reads two bytes from the operand at
display time. `-text(arg1)` reads unrelated bytes even when the caller passes
a valid page. The full bank editor remains in `tools/datafmt/text_bank.py`.

Apply course edits before text changes. Reserve the used prefix of the tail
at every step. A Studio project's `texts` array is `book.rows()`. A fresh boot
resolves the directory via the section word at 08D6B1E8. When adding strings
to a paused game, apply the returned `ranges` in order then update the cached
`gScriptSectionBases.stringOffsets` at 0200044C to `texts["table"]` before
the next lookup. An already open message can still hold an old page pointer.


## New actors with original sprites

`sprites.rebuild` adds original art to the CB05 resource archive. Give the
project a `sprites` array of preset names and JSON objects. `preset("cursor")`
returns an editable object. For example, change `colors[0]` to recolor the
outline, or substitute your own character using the same resource ID.

~~~python
from tools.gclsubset import sprites

glint = dict(id=0x7cd1, name="glint", colors=["#ff9933", "#70e0ff"], origin=[1, 1],
             frames=[dict(name="idle", rows=[".1", "22"])])
image, art = sprites.rebuild(["cursor", glint])
print(art["changes"][0]["frames"])
~~~

Each color is `#RRGGBB`, reduced to five bits per channel. A dot is transparent
and `123456789ABCDEF` index the 1–15 colors in order. Use equal rectangular
frames, each no larger than 32 by 32 pixels. `origin` gives the distance right
and down from the upper left corner to the point placed at the script's world
position. Names and frame names begin with a letter or underscore and may
also contain digits and hyphens. The 16-bit `id` must be free in CB05.

An instance tag is separate from a resource ID. The following actor walks
over the stairs in 2799. A second projected sprite can reuse the resource
to show a glint as the first one points.

~~~gcl
chara ProjectedSpriteManager(key(0x11c1)) -capacity(2);
command ProjectedSprite_Add() -tag(key(0x7ad0)) -resource(key(0x7cd0))
  -frame(1) -position(288, 512, 1568) -priority(2);
command ProjectedSprite_MoveTo() -tag(key(0x7ad0))
  -position(736, 512, 1568) -frames(68);
chara Script_ScheduleOnce(key(0x7ad1)) -delay(68) -block({
  command ProjectedSprite_SetFrame() -tag(key(0x7ad0)) -frame(6);
});
~~~

The native manager interpolates positions in three dimensions. Frame selection
is manual. Alternate frames 1 and 2 for steps. The cursor has these indices.

| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Idle | Step | Skip | Blink | Question | Reach | Point | Pinch | Hold | Spark | Shine | Burst |

Create the manager once in each room. Increase its first allocation if the
stock room already creates one. Another request reuses the existing capacity.
The native engine trusts IDs and frame indices. An unknown resource or a
frame outside the sheet can produce an invalid read. Hiding an actor retains
its slot. The display follows its target through obstacles, without collision
or terrain checks.

Apply sprite additions after course edits and before dialogue and script
edits. Pass the current `rom` and next free address at each step, advancing to
`art["freeStart"] + art["freeUsed"]` for the following edit. Original package
addresses and palette numbers remain valid. Cold boot reads the extended pool
from 9B1B/C5E9. To install before a scene loads in a paused game, apply the
ROM ranges in order and update `sprites.LIVE_COUNT` (u16) to `paletteCount`
and `sprites.LIVE_DATA` (u32) to `paletteData`. Actors already on screen
retain their old pointers.

### Try the cursor scene

~~~sh
build/venv/bin/python -m tools.gclsubset.cursor_scene --travel > build/cursor.json
~~~

This is a disposable trial for U33J at the Solar Station passage, scene 2799,
entrance 57. It replaces the normal exits and begins with low life and energy.
The example references a private test save by filename only. For another save,
use `cursor_scene.trial(save="...", travel=True)` with a copy at that entrance.
Its recorded button polls depend on the exact starting save and boot route.
Keep the resulting JSON under `build/` because it includes your room script.

The cursor walks to the player and offers a spark. Choose the heart or sword,
strike the resulting prop with B and hold A. Cancel leaves the spark with
the cursor. Use `--choice energy` or `--choice cancel` to try the other
recordings. With `--travel` the cursor leads the player through the exit
to 2803, where the ordinary challenge is disabled. The player follows two
waypoints using `ScriptActor_MoveTo`. Arrival at the door triggers the stage
change. A new instance of the same cursor walks out of the gate and speaks.

To reuse the parts, call `cursor_scene.scripts(book, travel=True)` with an
existing `dialogue.Book`. It appends pages and returns editable GCL by ID.
The example reserves 16000 through 16009 for the new callbacks. Inspect
those IDs before combining with other mods. `cursor_scene.transition(book)`
builds just the two-waypoint exit and the arrival in the next room. Start it
with `@16005();` when the cursor is already on screen in 2799.

### Change equipment during a boss fight

~~~
build/venv/bin/python -m tools.gclsubset.intervention > build/borrowed.json
~~~

Open this temporary project in Play with a **copy** of the Vanargand entrance
save (0070, entrance 47). At the first stage boundary a visitor offers four
pieces in exchange for a slow life drain. Press A to accept or B to decline.
At 390 life the visitor offers to undo the swap and restore life. The included
recording chooses both. Use `--decline` or `--keep` to record either refusal.
The normal fight resumes after each choice.

Add `--fetch` to deliver a real pickup during the fight. Accept both
offers. The suit comes off first. You can move as the cursor flies over
to the far side, grabs the bag and brings it to you. The original 20%
healing item restored 70 at 390/460 life in the recorded walk. Moving left
into an attack instead gave 92 at 366/460. Removing the movement commands
left the bag behind and the same walk recovered nothing.

To use the delivery on its own, show the cursor, include
`intervention.delivery(item=0, ticks=32)` in your procedure map and call
`@16049($player_x + 408, $player_y + 336, $player_z - 408);`. These are
world coordinates. Start above the floor so the falling pickup stays airborne
while the cursor approaches. The four callbacks occupy 16049 through 16052.
The return flight homes on the moving player. Collection uses the engine's
normal proximity check, so a missed bag remains in the room. This does not
spend an inventory item.

`Drop_Create` needs `-movable(1)` for `Drop_Move` to affect it. Supply all
three position coordinates on each move. The native updates every movable
drop matching the category and item pair. Only use one carrier at a time
with that pair. Category six permits a script-only reward without a free
inventory slot outside form six. Its callback receives X, Y, Z, category,
item, three custom arguments, player index and event. `Player_ApplyItem`
uses action 1 for percentage healing. For example, change item 0 to 2 to
recover 5% (23 from a maximum of 460).

The trial edits accessory 10 for the whole cartridge and temporarily overwrites
the four worn records. They remain changed if you keep the suit, leave the
room or defeat the boss before the warning. Keep this out of a persistent
save. The script checks for pieces 9/25/36/46 in slots 0..3 and player mode 0.
A different initial loadout takes the original first-phase callback. Changing
equipment yourself during the loan can prevent the repair.

Use `intervention.scripts(book, offer=..., repair=...)` with a pair of
`(prompt, yes, no)` triples. It produces editable 13052 and 16040–16047.
Supply `sprites=["cursor"]`, the Book's text rows and the gear edit from
`intervention.trial()["gear"]`. The callbacks also work without that edit,
but blue gear alone does not drain life.

* `vanargand(callback)` changes just the first stage callback. The trial
  adds `damage=86, clear_sides=True`. The threshold counts body damage.
  While either side has HP, `Vanargand_ApplyPendingDamage` caps that counter
  one below the threshold. Part damage may lower HP without advancing it.
  `@resume_vanargand_phase_one();` returns to the native phase sequence.
* `watch_life(390, 16044, capture=...)` queues GCL for the current map.
  It retries every three ticks until the player is alive at or below the
  threshold and outside control flag 0x200 and player kind four. The callback
  gets the values captured when scheduling. This works for up to eight
  values. ChoiceMenu forwards four, after the choice in `arg1`.
* Guard `equip(pieces)` with `wearing(expected)` inside a controlled event.
  Both take four accessory IDs in head/body/arms/feet order and an optional
  `slots=` tuple of distinct inventory indices. After writing the records,
  the script queues motion 11 with command 28. Standing two ticks later runs
  `Player_OnMotion11Exit` to refresh effects and resistances. Allow several
  more ticks before resuming play. This sequence was tested in mode 0.
  The inventory loading command resets the list and leaves active modifiers
  stale, so it is unsuitable for this swap.

On the included route the first hit deals 86. With the suit, the second
deals 103. Effect 86 raises the initial attack calculation from 86 to 103
at 392/460 life, and consumes one life per 15 active updates. Removing
that effect still gives the same displayed second hit. The moving attack
collider recomputes its power from 86, then applies the suit's contact
scale. See `Player_CalculateTotalAttackPower`, `Player_UpdateAttackColliderMotion`
and `Player_ComputeActionScale` before using the HUD stat as a damage estimate.

### Build a connected episode

~~~
build/venv/bin/python -m tools.gclsubset.episode --path north > build/episode.json
~~~

Use Play and a temporary copy of 0004 at entrance 57. Say yes to the heart
and break the stone. Follow the cursor. In the next room, strike the guardian
and walk onto the dropped letter to open both gates.

* The north gate leads to a short Vanargand fight. The starting player gets
  a full refill and four worn pieces if both the equipped slots and first
  four inventory entries are empty. Hit the boss to earn the offer. If you
  accept, take the repair at low life to see the cursor fetch a real pickup.
  Beat the boss to reach Coach.
* The south gate skips the boss. Both doors lead to the same shop eventually.
  Approach Coach and press A to finish. You can still walk around afterward.

`--path south` changes the supplied controller recording. Both routes share
the same cartridge. North takes 5,849 polls, south takes 4,248. Timing
depends on the save and the script. The changes to inventory and story
progress belong to a temporary copy only. Leave the original save untouched.

Build each scene with a single `dialogue.Book()`. Combine
`episode.prologue(book) | episode.arena() | episode.battle(book) | episode.home(book)`
and edit any returned GCL by procedure ID. Supply `book.rows()`, the
`intervention.gear_edit()` and the sprites `["cursor", letter.preset()]` to
Play. The following points are good places to change the route.

| Place | Entry or callback | Action |
| --- | --- | --- |
| Prison passage 2799 | 16000–16007 | First choice, spark and a walk that transfers at the destination |
| Gate room 2803 | 2804, 2805, 2807 | Bind exits, arm the event, show the helmet rider and pan to Armor |
| Defeat and pickup | 16071, 16072 | The first drops the letter at actual XYZ. Only the second advances the gate count |
| Gates open | 2809, 16074 | The letter runs north as player control returns |
| Arena 6165 | 6161, 16040–16052, 16082 | Staged equipment, native fight and departure after the defeat animation |
| Shop 2201 | 2178, 16091, 16092 | Coach's actual talk action, then the letter falls asleep |

`episode.Entrance(2201, 49, 533)` keeps a destination scene, entrance and
stage together. Use `.door(0xcd22)` for a physical map exit or `.transfer()`
inside an event callback. The box and arrival handler must exist on the
respective maps. Pass a different `north=` or `south=` to `arena` to rewire
just that gate. `follow_actor(actor, tag, offset=(x, y, z))` produces GCL
for a tracking procedure. Run it as shown in 2807 and stop it at handoff
as shown in 16071. Its position query writes real storage references.
Native outputs such as `$point_x` cannot be replaced with `local1` or `arg1`.

### Add a relay after Coach

A bonus route keeps the previous episode intact. Run the following on a
copy of 0004 to offer the race at the end of the shop conversation.

~~~sh
build/venv/bin/python -m tools.gclsubset.relay --path south > build/relay.json
~~~

Choose **Let's race**. Hold L and R together. Steer down to the first
green orb and switch lanes after each pair of obstacles. Orange orbs
refill energy. Each green pickup lights an arrow and advances the letter
one step toward Cursor. Collect six to pass it onto the finish flag and
win a bike color. Coach gives the reward when you come back. Talk to him
again to race for a faster time. Rest and B both return control in the shop.

For authors, use one text allocator and append the race last.

~~~py
from tools.gclsubset import dialogue, episode, intervention, letter, relay

book = dialogue.Book()
edits = episode.scripts(book) | relay.scripts(book)
project = dict(version=1, save="0004.sav", startAt="save",
               sprites=["cursor", letter.preset(), relay.marks()],
               courses=[relay.course()], gear=intervention.gear_edit(),
               texts=book.rows(), scripts=[dict(id=k, source=v) for k, v in edits.items()])
~~~

Only the ending callback 16092 overlaps the episode. The relay adds
procedures in 16101–16126 and edits 2201, 6271 and 6354. Supply
`lines=relay.Lines(...)` to change the writing. Pass `on_win=16200` and
provide your own procedure 16200 to run a scene after either win message.
End that scene with `@16114();` to close the conversation and give control
back. A missed relay and a declined offer still return through 16112.

The course replaces the first time trial. Its high score and normal
trial count can change. The prize uses the same color flag as 6363 on
course zero, category 5 bit 1. The green pickup detector reserves one
point of **rider** life until the sixth pickup. It samples GCL 055A every
three ticks and waits one more sample to reject sustained writes during
the recovery flash. Keep other sources of healing out of this course.
`$saved_rider_life` holds the original snapshot between commands.
`$finished_course` temporarily carries 32 plus the number collected across
the result screen. Shop entry consumes that value and restores course zero.
The nine projected sprites use EAB4 option `m` to work in screen pixels
throughout the race.

The recording selects a route through controller input. In mGBA the south
and north paths took 6,712 and 8,272 polls from power-on. Both collected
16 pickups and finished in 1,119 active ticks, displayed as S 18.659.
Holding L and R without steering took 1,299 active ticks, collected five
orange orbs, and left the color locked. These timings apply only to the
default dialogue, loadout and save.

## Compose music

`score.preset("boots")` opens with two quick steps, a leap and a whistle.
`score.preset("music_box")` slows that tune to a waltz, and `score.preset("race")`
takes it through Six Switches. They use slots 114–116, all empty on U33J.
Each call returns an independent JSON object. Put those in a Studio project's
`songs` list, or write a new score.

```python
from tools.gclsubset import project, score

race = score.preset("race")
relay_intro = project.describe(6269)["source"].replace("-song(50)", "-song(116)")
mod = dict(version=1, songs=[race], scripts=[dict(id=6269, source=relay_intro)])
image, music = score.rebuild(mod["songs"])
image, changes = project.rebuild({6269: relay_intro}, image, layout="redirect",
                                free_start=music["freeStart"] + music["freeUsed"])
```

This change affects course introductions that call 6269. For a normal scene use
`@play_bgm(id: 114);` or `command Sound_StartTrackedSong() -song(114);`
in a script. The former also updates the scene's BGM state.
The music player can keep the same song running if it is already playing.

```python
song = dict(id=117, name="Steps", bpm=120, loop=True, ticks=96, tracks=[
    dict(instrument="bell", volume=54, notes="D5:9 A4:3/78 D5:6 F#5:6 A5:24 | D5+F#5:36 r:12"),
    dict(instrument="pizzicato", pan=10, notes=[
        dict(at=0, pitch="D3", length=18), dict(at=24, pitch=57, length=12),
        dict(at=48, pitch="D3", length=36, velocity=108),
    ]),
])
```

Use 24 ticks per quarter note and even tempos. The string notation accepts
`pitch:step/velocity`, with optional step (default 24) and velocity.
`+` joins chords, `r` is a rest and barlines help show rhythm.
Track `gate` (1–100) sets how much of each step sounds. For exact durations or
overlapping phrases, use event lists like the bass above. A track's pitch can
be numeric (C4 = 60), sharp or flat. `score.instruments()` gives editable
sample selections and envelopes. The `anchor` chooses a key in an existing
split or drum map. The new music refers to those samples in the local ROM.
`score.empty_ids()` lists slots with no tracks. Check an ID's other uses in
Studio Sound before giving it a new meaning.

`rebuild` places native MP2K headers, instrument tables and tracks in the
tail, then repoints only the selected slots. Pass the next aligned address
to subsequent sprite, text and script builds. The report gives addresses,
note counts, nominal seconds and peak simultaneous notes. Sustained release,
sound effects and CPU time matter too. Test polyphony in the target scene.

On the relay's fast line, six ascending bells in the race score meet the
green pickups. With save 0004 and the southern relay inputs, mGBA reached
all six within three video frames of those notes. Different lines or speeds
will shift the timing. The music plays independently of the pickups.


## Interfaces

~~~js
const {parse, print} = require("./source");
const {compile} = require("./encode");
const {decode} = require("./decode");
const proc = parse("proc 42 { eval(63); @7(arg0); }");
const code = compile(proc);            // Uint8Array of one complete block
const fresh = decode(code, proc.id, proc.locals);
console.log(print(fresh));
~~~

- model.js holds the vocabulary, operator precedence, EUC-JP mapping and name hash.
- source.js supplies the parser and canonical printer. Use compile(parse(source)) for full validation. The encoder expects ASTs produced by this front end.
- encode.js measures children before emitting their parents. decode.js uses a bounded cursor per packet. The two sides share vocabulary, with separate length and value algorithms.
- bank.js supplies readBank(path) and link(slots, units, mainBytes). Each unit has id, locals and bytes. List units in desired physical order, beginning with ID 1 and zero locals. Pass the directory slot count. The linker creates fresh section buffers with no gaps in the body. project.py owns placement in a caller image.
- audit.js compares each recompiled block and declaration, excludes failures before counting nested nodes and skips linking if any procedure fails. Main or linked-section errors fail the command. test_edit.js tries one reversible in-memory edit.
- inspect.js interprets synthetic byte spans for the page. lab.js handles controls. test.js and test_lab.js cover language, layout and UI logic independently of the ROM.

## Exact boundaries

- Procedure IDs and ref values 1–32767. Local count 0–15, local slots 1 through that count, arg0 through arg270. Direct calls accept at most 16 arguments. Main has zero locals. Native routine signatures, actual argument availability, dynamic targets and all frame lifetimes remain unchecked.
- Integer range −2147483648 through 2147483647. Shortest encoding wins in priority order of immediate −1…62, byte 63…255, signed 16-bit, then signed 32-bit. Overlong numeric forms are rejected. Hashes, text indices and descriptor offsets are unsigned 16-bit. Bit index 0–7. Types word, byte, bit, key, int map to 1, 2, 4, 6, 9. Region nibbles r708, r700, gs map to 0, 1, 8. Indexed variables take a count and an index. The standalone lab leaves bounds and storage unchecked.
- Inline strings use a one-byte size including one final NUL. At most 254 encoded bytes, no embedded NUL. Encoding inverts the platform EUC-JP decoder over nonzero ASCII, halfwidth kana and two-byte plane pairs. First spelling wins. Three-byte plane, undecodable and noncanonical encodings fail. key("name") rotates a 16-bit accumulator left five bits and adds each encoded byte modulo 65536. Hash collisions cannot recover names.
- Expression stack limit eight. Unary forms emit a dummy zero left operand. Unknown operators, including VM operation 23, and irregular stacks fail. Native positional byte counts use up to 15 bits. Other packet lengths use up to 24 bits. Shortest headers only. Procedure body and main are each limited to 0xffffff bytes by the bank tool. Deeply recursive or oversized hostile inputs can exceed JS resource limits. The editor caps input at 4096 characters.
- This dialect covers the observed packets in the audited spans. It omits other VM tags, implicit name resolution, type checking against handlers, the external text codec, GCX container serialization and runtime safety checks. Byte equality does not recover original source spelling or prove that an edit can run.
