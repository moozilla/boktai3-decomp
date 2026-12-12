"""An original two-room Studio trial on U33J.

Print a local project with --travel and optionally --choice energy or cancel.
The resulting JSON includes a room script read from the user's ROM. Keep it
in build/. No save is distributed or modified by this script.
"""
import argparse
from dataclasses import dataclass
import json

from . import dialogue, project, sprites

CURSOR = 0x7CD0
SPARK = 0x7A12
FRAMES = {row["name"]: i for i, row in enumerate(sprites.preset("cursor")["frames"])}
CHOICES = ("life", "energy", "cancel")


def pose(name, tag=CURSOR):
    """One GCL command for a named cursor frame."""
    return f"command ProjectedSprite_SetFrame() -tag(key({tag:#x})) -frame({FRAMES[name]});"


def after(delay, commands):
    """Queue a snippet on the current map. The callback runs in a fresh frame."""
    return (f"chara Script_ScheduleOnce(key({0x8DF0+delay:#x})) -delay({delay}) "
            f"-block({{ {commands} }});")


def steps(start, end, interval):
    """Alternate the two walking poses while the engine interpolates position."""
    return "\n  ".join(after(n, pose("skip" if i % 2 else "step"))
                       for i, n in enumerate(range(start, end, interval)))


def _procedures(parts):
    return {number: "proc %d {\n%s\n}" % (number, body.strip("\n"))
            for number, body in parts.items()}


def _speak(page, callback):
    # MessageWindow stores the inline operand's address. A script argument
    # cannot stand in for a literal text reference here.
    return (f"command MessageWindow_SetMessageTable() -text(text({page})); "
            f"@message_then(ref({callback}));")


@dataclass(frozen=True)
class Lines:
    hello: tuple = ('Cursor:\n"I meant to click PLAY.\nI missed."',
                    '"I knocked a spark loose.\nWas it yours?"')
    question: tuple = ("Where does the spark go?", "My heart", "My sword")
    life: str = '"Catch! Break the stone\nand hold A. That should\nget your heart going."'
    energy: str = '"There! Cut it open,\nthen hold A to soak up\nthe sunlight."'
    cancel: str = '"Mind if I keep it?\nI could use a nightlight."'


def scripts(book, *, travel=False, arrival=True, lines=Lines()):
    """Append dialogue to a Book and return editable {procedure ID: GCL}.

    Room 2799's normal exits are replaced for the trial. The temporary low
    meters make both pickups visible on the same starting save.
    """
    hello = book.message(*lines.hello)
    ask = book.choice(*lines.question)
    life = book.message(lines.life)
    energy = book.message(lines.energy)
    later = book.message(lines.cancel)
    room = project.describe(2799)["source"]
    entrance = "@" + project.describe(2800)["name"] + "();"
    if room.count(entrance) != 1:
        raise ValueError("expected the entrance call in 2799")
    room = room.replace(entrance, "gs.word[0x28] = 20;\n    gs.word[0x2c] = 80;\n    " + entrance)

    # The spark gets its own tag and uses frames 9–11 of the same art.
    # Finish the gesture before opening the menu so a quick selection
    # cannot be overwritten by an outstanding frame change.
    heart = ("@place_life_crystal(key(0x68da), 768, 1024, 20, 3, 7); "
             f"command MessageWindow_SetMessageTable() -text(text({life})); @16004();")
    sun = ("@place_orb_source(key(0xe811), 0, 4, 896, 1152, 7, 600, 60); "
           f"command MessageWindow_SetMessageTable() -text(text({energy})); @16004();")
    scene = _procedures({
        2800: "  @enter_at_position_then(896, 1408, 0, 16, 57, ref(16000));",
        2801: "  @1182(256, 768, 0);",
        16000: f"""
  @begin_event(0, 1);
  chara ProjectedSpriteManager(key(0x11c1)) -capacity(2);
  command ProjectedSprite_Add() -tag(key(0x7cd0)) -resource(key(0x7cd0)) -frame(0)
    -position(288, 512, 1568) -priority(2);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd0)) -position(736, 512, 1568) -frames(68);
  {steps(4, 67, 7)}
  {after(67, pose("idle"))}
  {after(75, pose("blink"))}
  {after(82, pose("question"))}
  {after(44, "command Player_Face() -direction(6);")}
  {after(98, _speak(hello, 16001))}
""",
        16001: f"""
  {pose("reach")}
  {after(12, pose("point"))}
  {after(28, pose("pinch"))}
  chara Script_ScheduleOnce(key(0xa001)) -delay(42) -block({{
    {pose("hold")}
    $message_pending = 1;
    @open_choice_menu_default(key(0x4bb5), ref(16002), 0, 0, 0);
    command ChoiceMenu_Reload() -text(text({ask}));
  }});
""",
        16002: f"""
  if (arg1 == 0 || arg1 == 1) {{
    {pose("point")}
    command ProjectedSprite_Add() -tag(key(0x7a12)) -resource(key(0x7cd0)) -frame(9)
      -position(832, 512, 1504) -priority(1);
    command ProjectedSprite_MoveTo() -tag(key(0x7a12)) -position(800, 680, 1280) -frames(14);
    {after(7, pose("shine", SPARK))}
    {after(10, "command Player_Face() -direction(0);")}
    if (arg1 == 0) {{
      {after(14, "command ProjectedSprite_MoveTo() -tag(key(0x7a12)) -position(768, 448, 1024) -frames(16);")}
      {after(32, heart)}
    }} else {{
      {after(14, "command ProjectedSprite_MoveTo() -tag(key(0x7a12)) -position(896, 448, 1152) -frames(16);")}
      {after(32, sun)}
    }}
    {after(26, pose("burst", SPARK))}
  }} else {{
    {_speak(later, 16003)}
  }}
""",
        16004: """
  command ProjectedSprite_Hide() -tag(key(0x7a12));
  command Sound_StartSongDirect() -song(662);
  @message_then(ref(16003));
""",
        16003: f"""
  {pose("idle")}
  @end_dialogue();
""" + (f"  {after(380, '@16005();')}" if travel else ""),
    })
    if travel:
        scene.update(transition(book, arrival=arrival))
    return {2799: room, **scene}


def transition(book, *, arrival=True):
    """Guide the player through the exit and stage a second arrival.

    ScriptActor_MoveTo calls the next procedure at its destination. Bind
    the transition to completion, since movement speed can vary. The next
    map creates a fresh manager and a fresh instance using the same CB05 ID.
    Pass arrival=False to supply your own destination room scripts.
    """
    depart = _procedures({
        16005: f"""
  @begin_event(0, 1);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd0)) -position(640, 512, 384) -frames(72);
  {steps(1, 72, 6)}
  {after(72, "command ProjectedSprite_Hide() -tag(key(0x7cd0));")}
  {after(16, "command ScriptActor_MoveTo() -position(640, 512, 896) -on_finish(ref(16006));")}
""",
        16006: "  command ScriptActor_MoveTo() -position(640, 512, 384) -on_finish(ref(16007));",
        16007: "  @door_transition_default(ref(2803), 57, 24);",
    })
    if not arrival:
        return depart
    greeting = book.message('Cursor:\n"That was a very small\ndoor. You all right?"')
    return depart | _procedures({
        2804: "  @enter_at_position_then(1408, 2688, 1, 16, 57, ref(16008));",
        2805: "",  # omit the original timed challenge
        2806: "",  # and its enemy spawns
        16008: f"""
  @begin_event(0, 1);
  chara ProjectedSpriteManager(key(0x11c1)) -capacity(2);
  command ProjectedSprite_Add() -tag(key(0x7cd0)) -resource(key(0x7cd0)) -frame(1)
    -position(1408, 256, 3200) -priority(2);
  command ProjectedSprite_MoveTo() -tag(key(0x7cd0)) -position(1248, 256, 2848) -frames(28);
  {after(7, pose("skip"))}
  {after(14, pose("step"))}
  {after(21, pose("skip"))}
  {after(28, pose("question"))}
  {after(18, "command Player_Face() -direction(6);")}
  {after(42, _speak(greeting, 16009))}
""",
        16009: f"""
  {pose("idle")}
  @end_dialogue();
""",
    })


def inputs(choice="life", *, travel=False):
    """Button polls from power-on for the local entrance 57 trial."""
    if choice not in CHOICES:
        raise ValueError("expected life, energy or cancel")
    route = [("", 950), ("a", 6), ("", 144), ("start", 6), ("", 144), ("a", 6), ("", 363),
             ("a", 5), ("", 280), ("a", 5), ("", 140),
             ("right" if choice == "energy" else "", 6), ("", 20),
             ("b" if choice == "cancel" else "a", 5), ("", 305), ("a", 5), ("", 72),
             ("b", 2), ("", 108), ("a", 138)]
    if travel:
        route.extend([("", 499), ("a", 5), ("", 74), ("up", 24), ("", 30)])
    return [dict(keys=key, frames=frames) for key, frames in route]


def trial(choice="life", *, travel=False, save="0004.sav"):
    book = dialogue.Book()
    edits = scripts(book, travel=travel)
    return dict(version=1, sprites=["cursor"], texts=book.rows(),
                scripts=[dict(id=pid, source=src) for pid, src in edits.items()],
                save=save, stepsFrom="power-on", steps=inputs(choice, travel=travel))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--choice", choices=CHOICES, default="life")
    parser.add_argument("--travel", action="store_true")
    args = parser.parse_args()
    print(json.dumps(trial(args.choice, travel=args.travel), indent=2))
