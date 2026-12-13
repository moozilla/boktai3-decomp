"""A runaway lowercase n. Original 16-pixel poses for a Studio project.

The arch leaves room for two little boots. The same ground contact
at (8, 13) works for a projected actor and as a carried pickup.
"""
RESOURCE = 0x7CD1
COLORS = [
    "#FF4A4A", "#FF9C84", "#FFD6C6",  # prompt ink and its two shades
    "#411C39", "#AE2845", "#FFFFE7", "#FFBF21", "#E4610D", "#FFFC8C",
]


def _frame(name, *layers):
    canvas = [list("." * 16) for _ in range(16)]
    for left, top, block in layers:
        for dy, line in enumerate(block.strip().splitlines()):
            for dx, color in enumerate(line):
                if color != ".":
                    canvas[top + dy][left + dx] = color
    return {"name": name, "rows": ["".join(row) for row in canvas]}


_ARCH = """
.44..4444.
4664433324
43223111124
41221111114
41111155114
41111551114
41154..4114
41154..4114
41554..4154
.444....444
"""
_EYES = (4, 5, "64.64\n64.64")
_BLINK = (4, 6, "44..44")
_CHEEKS = (4, 7, "2....2")
_FEET = (2, 11, ".444....444\n47784..48774\n.444....444")
_STILL = (2, 2, _ARCH)
_RUN = (2, 1, _ARCH)
_FRONT = (2, 10, "..44...44444\n.4784..477784\n..484...4444\n..44")
_BACK = (0, 10, ".44444....44\n477774...4874\n.4444....484\n..........44")
# Match the stem and light right edge of a small narrow-font n.
_TINY = (5, 5, """
213113.
211211.
213321.
21..21.
21..21.
21..213
21..212
22..322
""")
_GLEAM = (1, 0, """
..6........9.
.696......969
..6........9.
.............
.............
.............
.............
.............
9.............
.............6
""")
_FOLDED = (3, 5, """
.44.4444.
463422224
4321111124
4122111114
4111115114
4155544114
47774.4774
.444...44.
""")


def preset():
    frames = [
        _frame("idle", _STILL, _EYES, _CHEEKS, _FEET),
        _frame("blink", _STILL, _BLINK, _CHEEKS, _FEET),
        _frame("step", _RUN, (4, 4, "64.64\n64.64"), _FRONT),
        _frame("skip", _RUN, (4, 4, "64.64\n64.64"), _BACK),
        _frame("caught", _FOLDED, (4, 8, "44..44")),
        _frame("pop", _RUN, _GLEAM, (4, 4, "64.64\n64.64"), _BACK),
        _frame("print", _TINY),
        _frame("sparkle", _TINY, _GLEAM),
        _frame("sleeping", _FOLDED, (4, 9, "44..44"), (11, 0, "999\n..9\n.9.\n999")),
    ]
    return dict(id=RESOURCE, name="letter", origin=[8, 13], colors=list(COLORS), frames=frames)
