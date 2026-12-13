"""Optional Coach relay for the connected episode.

The cartridge counts the player's green pickups. Neither the HUD nor the
reward needs a host-side trigger. This example occupies the first time trial
and assumes the entrance 57 save. Store generated project JSON under build/.
"""
import argparse
from dataclasses import dataclass
import json

from . import courses, dialogue, episode, intervention, letter, project
from .cursor_scene import CURSOR, FRAMES, _procedures, _speak, after, pose

MARKS = 0x7CD2
_FIRST = 0x7AC0
_FLAG = _FIRST + 6
_N = letter.RESOURCE


@dataclass(frozen=True)
class Lines:
    prompt: str = "Try a relay?"
    join: str = "Let's race"
    leave: str = "Rest"
    hint: str = "Hold L + R. Down, then up.\nCatch all six green orbs\nto pass n to Cursor!"
    win: str = "That's six! You earned\na new bike color!"
    again: str = "Six again! Can you beat\nyour best time?"
    retry: str = "A few turns short!\nTry again for all six."


_DOWN = """
.....111111.....
.....122221.....
.....124321.....
.....124321.....
.....124321.....
.11111243211111.
.12444444333321.
..124444433321..
...1244443321...
....12444321....
.....124321.....
......1231......
.......11.......
................
................
................
""".strip().splitlines()

# The little runner's last pose becomes the ink on the checkered flag.
_BANNER = """
1111111111111111
1522552255225521
1555225522552251
1526666666666251
1556666666666551
1526666666666251
1556666666666551
1526666666666251
1556666666666551
1526666666666251
1556666666666551
1522552255225521
1555225522552251
1111111111111111
151.............
.1..............
""".strip().splitlines()


def _flag(wave):
    rows = [list(row) for row in _BANNER]
    ink = letter.preset()["frames"][6]["rows"]
    for y in range(3, 11):
        for x in range(5, 12):
            c = ink[y+2][x]
            if c != ".":
                rows[y][x] = str(int(c)+6)
    if wave:
        for y in reversed(range(15)):
            rows[y][11:] = rows[y-1][11:] if y else list(".....")
    return ["".join(row) for row in rows]


def marks():
    """Third projected sprite resource alongside cursor and letter."""
    frames = []
    for i, name in enumerate(("dim_down", "dim_up", "down", "up")):
        rows = _DOWN[::-1] if i % 2 else _DOWN[:]
        if i < 2:
            rows = [row.translate(str.maketrans("234", "455")) for row in rows]
        frames.append(dict(name=name, rows=rows))
    frames += [dict(name="flag", rows=_flag(False)), dict(name="wave", rows=_flag(True))]
    return dict(name="relay", id=MARKS, colors=[
        "#141026", "#C5FFFF", "#14C674", "#00EB65", "#415485", "#FFF5A3", *letter.COLORS[:3],
    ], origin=[8, 8], frames=frames)


def course():
    """One green pickup at each gate. All other orbs replenish energy."""
    row = courses.preset("switchback")
    for event in row["events"]:
        if event["kind"] in (2, 3):
            event["kind"] = 3 if event["x"] in range(41*4, 162*4, 24*4) else 2
        if event["y"] == 16 and event["x"] in (131*4, 155*4):
            # Follow the starting bike's tighter turn late in the run.
            event["x"] -= 3*4
    row["target"] = 3000  # rank S at 1,200 active ticks without a recovery
    return row


def _add(tag, resource, frame, x, y):
    # EAB4 -m(1) uses screen coordinates even when the camera still points into the shop.
    return (f"command ProjectedSprite_Add() -tag(key({tag:#x})) -resource(key({resource:#x})) "
            f"-frame({frame}) -position({x}, {y}, 0) -priority(0) -m(1);")


def _move(x, y, ticks):
    return (f"command ProjectedSprite_MoveTo() -tag(key({_N:#x})) "
            f"-position({x}, {y}, 0) -frames({ticks});")


def _frame(tag, frame):
    return f"command ProjectedSprite_SetFrame() -tag(key({tag:#x})) -frame({frame});"


def _start():
    # $finished_course is the native result callback's one-byte scratch
    # slot (r708, not a save field). Normal indices are 0..10. Keep 32..38
    # through the results scene and consume the marker on shop entry.
    return "\n  ".join([
        "chara ProjectedSpriteManager(key(0x11c1)) -capacity(9);",
        _add(CURSOR, CURSOR, FRAMES["question"], 201, 56),
        _add(_N, _N, 0, 18, 43),
        *(_add(_FIRST+i, MARKS, i % 2, 36+26*i, 36) for i in range(6)),
        _add(_FLAG, MARKS, 4, 226, 38),
        f"command ProjectedSprite_Hide() -tag(key({_FLAG:#x}));",
        "$finished_course = 32;",
        after(32, "@16103($saved_rider_life);"),
    ])


def _advance(index):
    actions = [
        _frame(_FIRST+index, index % 2 + 2),
        pose("reach"), _frame(_N, 2), _move(49+26*index, 43, 17),
        after(6, _frame(_N, 3)), after(12, _frame(_N, 2)), after(18, _frame(_N, 0)),
    ]
    if index < 5:
        actions += [after(21, pose("idle")), after(96, pose("blink")), after(101, pose("idle"))]
    else:
        actions += [
            after(20, pose("pinch")), after(21, _frame(_N, 4)),
            after(21, _move(194, 34, 13)), after(34, _move(216, 44, 12)),
            after(46, pose("hold")), after(48, _move(226, 43, 7)),
            after(51, _frame(_N, 6)),
            after(55, f"command ProjectedSprite_Hide() -tag(key({_N:#x})); "
                      f"command ProjectedSprite_Show() -tag(key({_FLAG:#x})); @16126(0);"),
        ]
    return "  " + "\n  ".join(actions)


def _race():
    """The engine offers no pickup callback in a course event triple.

    SaveRiderLife reads the bike participant, independently of Django's HP.
    Reserve one point so even a clean run reports every heal. Carry previous
    life, the stock snapshot, maximum and a confirmation state through the
    timer. Only accept a rise that settles on the next sample. A recovery
    flash rewrites full life every frame for two seconds. State 2 filters
    such sustained writes. Restore the stock snapshot before yielding.
    """
    return _procedures({
        16103: """
  command CoffinBike_SaveRiderLife();
  @16107($saved_rider_life, arg1);
""",
        16107: """
  if (arg1 > 1) {
    $saved_rider_life = arg1 - 1;
    command CoffinBike_RestoreRiderLife();
    @16105($saved_rider_life, arg2, arg1, 0);
  } else {
    $saved_rider_life = arg2;
  }
""",
        16104: """
  command CoffinBike_SaveRiderLife();
  if ($saved_rider_life > arg1) {
    if ($saved_rider_life >= arg3) {
      $saved_rider_life = arg3 - 1;
      command CoffinBike_RestoreRiderLife();
    }
    if (arg1 > 0 && arg4 == 0) {
      @16105($saved_rider_life, arg2, arg3, 1);
    } else {
      @16105($saved_rider_life, arg2, arg3, 2);
    }
  } else {
    if (arg4 == 1) {
      @16106($finished_course - 32);
      $finished_course = $finished_course + 1;
      if ($finished_course == 38) {
        if ($saved_rider_life == arg3 - 1) {
          $saved_rider_life = arg3;
          command CoffinBike_RestoreRiderLife();
        }
        $saved_rider_life = arg2;
        return(0);
      }
    }
    @16105($saved_rider_life, arg2, arg3, 0);
  }
""",
        16105: """
  $saved_rider_life = arg2;
  chara Script_ScheduleOnce(key(0x8822)) -delay(3) -arguments(arg1, arg2, arg3, arg4)
    -block({ @16104(arg1, arg2, arg3, arg4); });
""",
        16106: "  switch (arg1) {\n" + "\n".join(
            f"    case {i} {{ @{16120+i}(); }}" for i in range(6)
        ) + "\n  }",
        **{16120+i: _advance(i) for i in range(6)},
        16126: f"""
  {_frame(_FLAG, '4 + arg1 % 2')}
  if (arg1 < 20) {{
    chara Script_ScheduleOnce(key(0x88a2)) -delay(7) -arguments(arg1 + 1)
      -block({{ @16126(arg1); }});
  }}
""",
    })


def scripts(book, *, lines=Lines(), on_win=16114):
    """Overlay after episode.scripts(book). Only 16092 replaces an episode callback."""
    if type(on_win) is not int or not 1 <= on_win <= project.summary()["slots"]:
        raise ValueError("on_win must be a procedure ID")
    ask = book.choice(lines.prompt, lines.join, lines.leave)
    hint = book.message(lines.hint)
    win = book.message(lines.win)
    again = book.message(lines.again)
    retry = book.message(lines.retry)

    # Preserve the normal results screen and trial counter.
    start = "  @start_bike_riders(mode: arg.mode);"
    setup = episode._change(project.describe(6271)["source"], start, start + "\n  " + _start())
    count = episode._change(project.describe(6354)["source"], "  $finished_course = arg.course;", """
  if ($finished_course >= 32 && $finished_course <= 38) {
    @return_to_bike_shop();
    return(0);
  }
  $finished_course = arg.course;""".strip("\n"))
    layout = "    @set_hud_layout();"
    shop = episode._change(project.describe(2201)["source"], layout, layout + """
    if ($finished_course >= 32 && $finished_course <= 38) {
      @16113($finished_course);
    }""")
    return {2201: shop, 6271: setup, 6354: count} | _race() | _procedures({
        16092: f"""
  $message_pending = 1;
  @open_choice_menu_default(key(0x441b), ref(16101), 0, 0, 0);
  command ChoiceMenu_Reload() -text(text({ask}));
""",
        16101: f"""
  if (arg1 == 0) {{
    {pose("reach")}
    {_speak(hint, 16102)}
  }} else {{
    @16112();
  }}
""",
        16102: """
  @end_dialogue();
  $bike_result_index = 0;
  @load_selected_course();
""",
        # Use the same category and bit as 6363 for trial zero's paint.
        # Returning players keep the color and can chase a faster time.
        16111: f"""
  if (arg1 == 38) {{
    {pose("hold")}
    {_frame(_N, 5)}
    command GameFlag_Test(r700.byte[0x288]) -category(5) -bit(1);
    if (r700.byte[0x288] == 0) {{
      command GameFlag_Set() -category(5) -bit(1);
      {_speak(win, on_win)}
    }} else {{
      {_speak(again, on_win)}
    }}
  }} else {{
    {pose("reach")}
    {_speak(retry, 16112)}
  }}
""",
        16112: f"""
  @end_dialogue();
  {pose("idle")}
  {_frame(_N, 8)}
""",
        16113: """
  @begin_event(0, 1);
  chara Script_ScheduleOnce(key(0x8912)) -delay(59) -arguments(arg1)
    -block({ @16111(arg1); });
  $finished_course = 0;
""",
        16114: "  @16112();",  # optional epilogue returns here after the award
    })


def inputs(path="south"):
    """From power-on through the return to Coach. Timing is for the default lines."""
    steps = episode.inputs(path)
    if path == "north":
        # Keep the conversation open at the relay choice instead of walking away.
        steps = steps[:-3] + [dict(keys="", frames=82)]
    race = [("a", 5), ("", 264), ("a", 6), ("", 140),
            ("l+r+down", 257), ("l+r+up", 178), ("l+r+down", 178),
            ("l+r+up", 178), ("l+r+down", 178), ("l+r+up", 238),
            ("l+r", 370), ("a", 5), ("", 262), ("a", 5), ("", 200)]
    return steps + [dict(keys=k, frames=n) for k, n in race]


def trial(path="south", *, save="0004.sav", lines=Lines()):
    """A single Studio project. Only the recorded controller input selects the path."""
    book = dialogue.Book()
    edits = episode.scripts(book) | scripts(book, lines=lines)
    return dict(version=1, save=save, startAt="save", stepsFrom="power-on",
                steps=inputs(path), courses=[course()], gear=intervention.gear_edit(),
                sprites=["cursor", letter.preset(), marks()], texts=book.rows(),
                scripts=[dict(id=i, source=s) for i, s in edits.items()])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--path", choices=["north", "south"], default="south")
    print(json.dumps(trial(parser.parse_args().path), indent=2))
