"""Assemble one playable mod. Both routes install the same content."""
from tools.gclsubset import cursor_scene, dialogue, episode, intervention, letter, project, relay, score, stage
from tools.gclsubset.cursor_scene import _procedures, _speak

from . import scenes, sky

OPENING = cursor_scene.Lines(
    hello=('Cursor:\n"I was asked to fix\none line of text."',
           '"Nobody told me it\ncould run."'),
    question=("Need a refill first?", "Life", "Energy"),
    life='"Cut the crystal and\nhold A. I\'ll keep the\ndoor open."',
    energy='"Cut the light orb\nand hold A. Watch\nfor tiny footprints!"',
    cancel='"You\'re right. No time.\nAfter that n!"',
)
RELAY = relay.Lines(
    prompt="Give him a ride?", join="I'm in", leave="Later",
    hint="Hold L + R. Down, then up.\nFollow the arrows for all\nsix green lights!",
    win='Coach:\n"By the tip of a boot!\nYou won a new color!"',
    again='Coach:\n"Another lap? Your legs\nare getting longer."',
    retry='Coach:\n"Lost him on a turn!\nTry for all six lights."',
)


def scripts(book, assets):
    edits = episode.prologue(book, lines=OPENING)
    # Continue normally lands in 2799. The opening leads back into the
    # same corridor with its own ID to avoid playing the introduction twice.
    name = project.describe(2799)["name"]
    edits[16201] = episode._change(edits.pop(2799), f"proc 2799 {name} {{", "proc 16201 {")
    edits.update(stage.build(scenes.opening(), assets))
    edits.update(episode.arena())
    rescue = book.message('n:\n"Don\'t put me back! I had\na whole line to myself."',
                          '"Let me cross a finish\nline first. Please?"')
    edits[2809] = episode._change(edits[2809], "  @16074(0);", """  @16074(0);
  chara Script_ScheduleOnce(key(0xa982)) -delay(102) -block({ @16220(); });""")
    edits.update(_procedures({
        16220: "  @begin_event(0, 1);\n  " + _speak(rescue, 16221),
        16221: "  @end_dialogue();",
    }))
    edits.update(episode.battle(book, offer=("I patched your coat.\nIt costs a little life.", "Try it", "No thanks"),
                                repair=("Oh. THAT much life?\nUndo my last edit?", "Undo", "Keep it")))
    edits.update(episode.home(book, greeting='Coach:\n"A race? On those legs?\nYou\'ll need a lift."'))
    edits.update(relay.scripts(book, lines=RELAY, on_win=16200))
    edits[6269] = episode._change(project.describe(6269)["source"], "-song(50)", "-song(116)")
    edits.update(_procedures({16200: "  @16114();\n  load(ref(16202));"}))
    edits.update(scenes.homecoming(book, assets))
    edits.update(stage.build(scenes.curtain(), assets))
    return [dict(id=i, source=source) for i, source in edits.items()]


def tape(path):
    """The only difference between the north and south examples."""
    def steps(*items):
        return [dict(keys=k, frames=v) for k, v in items]

    route = relay.inputs(path)
    # Enter, free the little n and let it finish talking before running.
    if route[6]["keys"] or route[26]["keys"] not in ("up+right", "down+left") or route[-1]["keys"]:
        raise ValueError("check the cue points in the relay recording")
    route[6]["frames"] += 474
    route[26:26] = steps(("", 280), ("a", 4), ("", 225), ("a", 4), ("", 35))
    route[-1:] = steps(("", 258), ("a", 5), ("", 131), ("a", 5),
                       ("", 181), ("a", 5), ("", 206), ("a", 5), ("", 905))
    return route


def chapters(path):
    """Input reads, not movie frames. The two gates meet at the shop."""
    marks = [(1520, "Catch the n"), (2340, "The cursor’s offer"), (3916, "Free the letter"),
             (4742, "Choose a gate")]
    if path == "north":
        marks += [(4958, "Vanargand")]
    detour = 1560 if path == "north" else 0
    marks += [(poll + detour, label) for poll, label in
              [(5140, "Coach"), (5685, "Six Switches"), (7750, "The new line"), (8760, "Curtain call")]]
    return [dict(at=at, name=name) for at, name in marks]


def route(path):
    return dict(title="The Missing Letter · " + ("North gate" if path == "north" else "Shortcut"),
                steps=tape(path), chapters=chapters(path))


def make(capture, path="north"):
    """Use the imported menu, not a reconstruction of its text or font."""
    before, after = capture["backdrops"]
    # The lower prompt would print through a transparent dialogue box.
    # Supply a clean writing area in the same native background color.
    blank = after["rows"][102][5] * 240
    if after.get("banks") and set("".join(after["banks"])) != {"0"}:
        raise ValueError("capture the revised Sleep prompt with a single palette")
    dialogue_space = dict(after, rows=after["rows"][:102] + [blank] * 58)
    result = dict(version=1, **route(path), save="0004.sav", startAt="save",
                  stepsFrom="power-on", ready=1292, english="revised",
                  courses=[relay.course()], gear=intervention.gear_edit(),
                  sprites=["cursor", letter.preset(), relay.marks(), scenes.sister(), *capture["sprites"]],
                  backdrops=[before, dialogue_space, sky.build()],
                  songs=[score.preset(name) for name in ("boots", "music_box", "race")])
    book = dialogue.Book()
    result["scripts"] = scripts(book, result)
    result["texts"] = book.rows()
    return result
