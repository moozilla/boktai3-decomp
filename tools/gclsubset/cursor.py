"""Original 32x32 character art for the 'cursor' sprite preset.

The character's origin is between its boots. A common outline, swappable
expressions and separate gloves keep pose changes on the same pixel grid.
"""

COLORS = (
    "#17142F", "#25396B", "#326FE4", "#22C3DF", "#85F8F0",  # 1–5
    "#FFFFF8", "#FFC034", "#EF6F28", "#FA6E8E", "#FFF8A1",  # 6–A
    "#D8F5FF",  # B
)

BODY = """
11
161
1661
16561
165561
1665561
16665561
166665561
1666665561
16666665561
166666665561
1666666665561
16666666665561
1B6666666665561
15B6666666665561
15BB6666666665561
145BBBB666BBBB5551
1455BBBBBBBB5555441
1455555555554411111
145554445555541
144411144555541
1411...144555541
11......14455541
........144555541
.........1444411
..........1111
"""
BOOT = """
.111.
.1311
134531
144331
123321
.1111.
"""
TOE = """
.1111.
.13451
.13341
..1221
..111.
"""
GLOVE = """
.111.
1AA71
1A771
17781
.181.
..1..
"""
LOOK = """
.11111.
1AAAA71
1711171
.1.1771
..1771.
..171..
...1...
..171..
...1...
"""
REACH = """
...11....
..1A71.1.
..1A711A1
.11777A71
1A7A77771
.17777781
.1888881.
..11111..
"""
POINT = """
...111111
..1AAAA71
.11777111
1A7A7781.
17777781.
.188881..
..1111...
"""
PINCH = """
..11111.
.1AAA871
.177111.
11771...
1A777111
17788A71
.188881.
..1111..
"""
STAR = """
..1..
.171.
17A71
.171.
..1..
"""


SHINE = """
....1....
...171...
...1A1...
.117A711.
17AA6AA71
.117A711.
...1A1...
...171...
....1....
"""
BURST = """
......5......
.7....6....7.
..A...6...A..
...6..A..6...
......A......
.....7.7.....
56AA7...7AA65
.....7.7.....
......A......
...6..A..6...
..A...6...A..
.7....6....7.
......5......
"""


def _pose(name):
    canvas = [["."] * 32 for _ in range(32)]

    def stamp(x, y, drawing):
        for dy, line in enumerate(drawing.strip("\n").splitlines()):
            for dx, c in enumerate(line):
                if c != ".":
                    canvas[y+dy][x+dx] = c

    for effect, stamp_art in (("spark", STAR), ("shine", SHINE), ("burst", BURST)):
        if name == effect:
            radius = len(stamp_art.strip().splitlines()) // 2
            stamp(13-radius, 16-radius, stamp_art)
            return dict(name=name, rows=["".join(row) for row in canvas])

    stride = name == "step"
    hop = name == "skip"
    y = 1 if hop else 2
    stamp(5 if stride else 7, 25, TOE if hop else BOOT)
    stamp(17 if stride else 15, 25 if stride else 26, TOE if stride else BOOT)
    stamp(1 if hop else 2, y+15, GLOVE)
    stamp(5, y, BODY)
    if name == "blink":
        stamp(8, y+13, "111..111")
    elif name == "hold":
        stamp(8, y+12, ".1....1.\n1.1..1.1")
    else:
        eye = "11...11\n61...61\n11...11\n11...11"
        stamp(9, y+10 if name == "question" else y+11, eye)
    stamp(7, y+15, "99...A...99" if name == "hold" else "99...1...99")
    if name == "question":
        stamp(20, 1, LOOK)
    if name in ("reach", "point", "pinch", "hold"):
        stamp(19, y+16, "111111\n145551\n134441\n.1111.")
        stamp(22, y+13, {"reach": REACH, "point": POINT}.get(name, PINCH))
        if name == "hold":
            stamp(27, y+14, STAR)
    else:
        stamp(18 if stride else 19, y+17 if hop else y+15, GLOVE)
    return dict(name=name, rows=["".join(row) for row in canvas])


def preset():
    """An independently editable description for sprites.rebuild()."""
    poses = "idle step skip blink question reach point pinch hold spark shine burst"
    return dict(name="cursor", id=0x7CD0, colors=list(COLORS), origin=[13, 32],
                frames=[_pose(name) for name in poses.split()])
