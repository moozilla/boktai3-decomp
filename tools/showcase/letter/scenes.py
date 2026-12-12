"""Blocking for The Missing Letter. Each beat is a normal GCL command."""
from tools.gclsubset import letter, stage
from tools.gclsubset.cursor_scene import _procedures, _speak

from . import sky


def person(name, sprite, pose, x, y, hidden=False):
    return dict(name=name, sprite=sprite, pose=pose, at=[x, y], hidden=hidden)


def sister():
    # The second letter has a different pair of boots, a curl and a bow.
    twin = letter.preset()
    twin.update(name="sister", id=0x7cd7,
                colors=["#FF9842", "#FFD86B", "#FFFF8C", "#411C39", "#BB4C37",
                        "#FFFFE7", "#ADFCFF", "#3C9AC2", "#FFFF99", "#F34A78"])
    for pose in twin["frames"][:6]:
        rows = [list(line) for line in pose["rows"]]
        top = 3 if pose["name"] == "caught" else 0
        for y, row in enumerate(("44.44", "4A4A4", "4A6A4", "44.44")):
            for x, c in enumerate(row):
                if c != ".":
                    rows[y+top][x+9] = c
        pose["rows"] = ["".join(row) for row in rows]
    return twin


class Track:
    def __init__(self):
        self.cues = []

    def act(self, at, actor, pose=None, x=None, y=None, ticks=None, *, show=None, sound=None, flip=None):
        data = dict(at=at, actor=actor, pose=pose, to=[x, y] if x is not None else None,
                    over=ticks, visible=show, sound=sound, flip=flip)
        self.cues.append({k: v for k, v in data.items() if v is not None})

    def run(self, at, duration, actor, every=6):
        for i, tick in enumerate(range(at, at + duration, every)):
            self.act(tick, actor, "step" if i % 2 == 0 else "skip")

    def scene(self, entry, track, background, cast):
        return dict(entry=entry, track=track, background=background,
                    cast=cast, cues=sorted(self.cues, key=lambda q: q["at"]))


def opening():
    # The first actor is the actual glyph captured from the old menu.
    cast = [person("type", "small_n", "still", 36, 80),
            person("n", "letter", "print", 36, 80, True),
            person("pointer", "cursor", "idle", 260, 96, True)]
    t = Track()
    t.cues.append(dict(at=0, music=114))
    t.act(71, "pointer", "idle", 47, 117, 31, show=True)
    t.act(103, "pointer", "point")
    t.act(128, "pointer", "pinch", 46, 103, 8, sound=221)
    t.act(136, "type", show=False)
    t.act(136, "n", "sparkle", 36, 76, 4, show=True)
    t.act(141, "n", "pop", 34, 63, 7, sound=662)
    t.act(141, "pointer", "question", 60, 116, 7)
    t.act(149, "n", "caught", 34, 82, 7)
    t.act(157, "n", "idle")
    t.act(175, "n", "blink")
    t.act(180, "n", "idle")
    t.act(190, "pointer", "reach", 53, 111, 12)
    t.act(197, "n", "step", 178, 80, 60)
    t.run(203, 54, "n")
    t.act(215, "pointer", "pinch", 37, 103, 4)
    t.act(225, "pointer", "question")
    t.act(257, "n", "idle")
    t.act(274, "n", "blink")
    t.act(280, "n", "idle")
    t.act(305, "pointer", "point", 110, 116, 25)
    t.run(307, 21, "pointer")
    t.act(330, "n", "pop", 209, 58, 13, sound=221)
    t.act(334, "pointer", "reach")
    t.act(344, "n", "step", 222, 81, 14)
    t.act(355, "pointer", "point", 191, 114, 27)
    t.run(357, 24, "pointer")
    t.act(360, "n", "skip", 270, 80, 18)
    t.act(384, "pointer", "question")
    t.act(424, "pointer", "skip", 270, 98, 24)
    t.run(429, 19, "pointer")
    t.cues.append(dict(at=463, load=16201))
    return t.scene(2799, 16210, 0x7cd3, cast)


def homecoming(book, project):
    """Let each player finish reading before advancing the next track."""
    first = book.message('n:\n"You fixed the line break\nby deleting Button?"',
                         'Cursor:\n"Well... both of them."')
    second = book.message('n:\n"Oh. Hi, sis."',
                          'Cursor:\n"Wait. I know a line that\nneeds two of you."')
    cast = [person("pointer", "cursor", "idle", 162, 102),
            person("n", "letter", "idle", 93, 100),
            person("sis", "sister", "caught", 191, -6, True)]
    edits = _procedures({
        16212: "  @begin_event(0, 1);\n  " + _speak(first, 16213),
        16213: "  @end_dialogue();\n  @16216(0);",
        16214: "  @begin_event(0, 1);\n  " + _speak(second, 16215),
        16215: "  @end_dialogue();\n  load(ref(16204));",
    })
    start = Track()
    start.act(14, "pointer", "point", 134, 98, 14)
    start.act(20, "n", "blink")
    start.act(29, "n", "idle")
    start.act(58, "pointer", "hold")
    start.act(63, "n", "caught")
    start.cues.append(dict(at=72, call=16212))
    edits.update(stage.build(start.scene(16202, 16211, 0x7cd4, cast), project))

    # The other n tumbles out of the second deleted Button. A second
    # callback starts this track with the same cast and same backdrop.
    drop = Track()
    drop.act(0, "pointer", "question")
    drop.act(6, "sis", "pop", 180, 100, 20, show=True, sound=662)
    drop.act(25, "n", "idle")
    drop.act(26, "sis", "caught", 179, 79, 10)
    drop.act(37, "sis", "caught", 176, 100, 11)
    drop.act(42, "pointer", "reach")
    drop.act(49, "sis", "idle")
    drop.act(69, "n", "blink")
    drop.act(76, "n", "idle")
    drop.act(82, "sis", "blink")
    drop.act(87, "sis", "idle")
    drop.cues.append(dict(at=94, call=16214))
    edits[16216] = stage.build(drop.scene(16202, 16216, 0x7cd4, cast), project)[16216]
    return edits


def curtain():
    floor = sky.PAVING
    left, right = sky.headline(sky.Sky())
    cap = sky.BASELINE + 1
    cast = [person("pointer", "cursor", "idle", 46, floor), person("n", "letter", "idle", 85, floor),
            person("sis", "sister", "idle", 102, floor), person("star", "cursor", "shine", -22, 30, True)]
    t = Track()
    t.cues.append(dict(at=0, music=115))
    t.act(42, "pointer", "point")
    t.act(65, "n", "blink")
    t.act(69, "n", "idle")
    t.act(76, "sis", "blink")
    t.act(80, "sis", "idle")
    # A running start. One of the letters jumps too early.
    t.act(95, "pointer", "step", 87, floor, 49)
    t.run(101, 45, "pointer")
    t.act(101, "n", "step", left, floor, 47)
    t.run(107, 42, "n")
    t.act(104, "sis", "step", right, floor, 47)
    t.run(110, 42, "sis")
    t.act(147, "pointer", "idle")
    t.act(151, "n", "idle")
    t.act(153, "sis", "idle")
    t.act(165, "n", "caught")
    t.act(175, "n", "skip", left, 114, 8)
    t.act(184, "n", "pop", left, 109, 6)
    t.act(191, "n", "step", left, 114, 6)
    t.act(198, "n", "caught", left, floor, 8)
    t.act(209, "pointer", "question")
    t.act(215, "sis", "blink")
    t.act(220, "sis", "idle")
    t.act(238, "n", "idle")
    # Cursor's point becomes a lift.
    t.act(260, "pointer", "point", 105, floor, 22)
    t.act(290, "n", "caught")
    t.act(302, "pointer", "reach", 107, 112, 10)
    t.act(302, "n", "pop", left, 102, 11)
    t.act(313, "pointer", "hold")
    t.act(313, "n", "skip", left, 72, 12)
    t.act(325, "n", "step", left, 46, 12)
    t.act(337, "n", "skip", left, 26, 13)
    t.act(350, "n", "pop", left, 21, 7)
    t.act(357, "n", "caught", left, cap, 14)
    t.act(374, "n", "idle")
    t.act(383, "pointer", "idle", 130, floor, 24)
    t.act(393, "n", "blink")
    t.act(401, "n", "idle")
    t.act(404, "sis", "caught")
    t.act(418, "pointer", "reach", 134, 108, 12)
    t.act(418, "sis", "pop", right + 2, 96, 13)
    t.act(431, "pointer", "hold")
    t.act(431, "sis", "step", right + 4, 58, 14)
    t.act(445, "sis", "skip", right + 2, 33, 14)
    t.act(459, "sis", "pop", right, 23, 11)
    t.act(470, "sis", "caught", right, cap, 15)
    t.act(486, "sis", "idle")
    t.act(495, "pointer", "idle", 127, floor, 26)
    t.act(540, "pointer", "blink")
    t.act(548, "pointer", "idle")
    t.act(580, "pointer", "step", 72, floor, 51, flip=True)
    t.run(586, 46, "pointer")
    t.act(633, "pointer", "idle")
    t.act(690, "pointer", "point", 58, floor - 12, 11, flip=False)
    t.act(690, "n", "pop", left, cap - 6, 10)
    t.act(695, "sis", "pop", right, cap - 6, 10)
    t.act(702, "pointer", "idle", 58, floor, 11)
    t.act(703, "n", "idle", left, cap, 9)
    t.act(706, "sis", "idle", right, cap, 9)
    t.act(720, "star", "shine", 264, 18, 42, show=True)
    t.act(765, "star", show=False)
    t.act(780, "n", "blink")
    t.act(787, "n", "idle")
    t.act(802, "sis", "blink")
    t.act(809, "sis", "idle")
    t.cues.append(dict(at=908, load=2201))
    return t.scene(16204, 16217, sky.SET, cast)
