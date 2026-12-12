"""Evening at the aqueduct. Original 240 by 160 art for the last scene.

The letters in the two spaces are actors. Build the scenery as ordinary
background tiles so they can jump in front of the picture on hardware.
"""
from math import isqrt
from random import Random

from tools.gclsubset import backdrops

SET = 0x7CD6
PAVING = 132
SKY = [
    (0, "181830"), (5, "201840"), (10, "282050"), (15, "382060"), (21, "482870"),
    (27, "603078"), (33, "703878"), (39, "904080"), (44, "B04880"), (49, "C85078"),
    (54, "D86078"), (58, "E87070"), (63, "F88068"), (68, "F89868"), (72, "F8A868"),
    (76, "F8B860"), (80, "F8C870"), (84, "F8D888"), (89, "FFE088"),
]
WATER = [(94, "F8A868"), (98, "E87070"), (103, "C85078"), (110, "984870"),
         (117, "703868"), (121, "503058"), (127, "201840")]
NIGHT = "181028"
INK = "281038"
GILT = "FFE088"
STAR = "FFF8D8"


class Sky:
    def __init__(self):
        self.random = Random(73)
        self.pixels = [[NIGHT] * 240 for _ in range(160)]

    def dot(self, x, y, ink):
        if 0 <= x < 240 and 0 <= y < 160:
            self.pixels[y][x] = ink

    def line(self, x, y, width, ink):
        if 0 <= y < 160:
            a, b = max(0, x), min(240, x + width)
            if b > a:
                self.pixels[y][a:b] = [ink] * (b - a)

    def block(self, x, y, w, h, ink):
        for j in range(y, y + h):
            self.line(x, j, w, ink)

    def disc(self, x, y, r, ink):
        for v in range(-r, r + 1):
            w = isqrt(r*r - v*v)
            self.line(x - w, y + v, 2*w + 1, ink)

    def horizon(self):
        rng = self.random.randrange
        for rows, end in ((SKY, 94), (WATER, PAVING)):
            for (y, c), (bottom, _) in zip(rows, [*rows[1:], (end, NIGHT)]):
                self.block(0, y, 240, bottom - y, c)
                if y:
                    # Two rows of ordered dithering at each band boundary.
                    for x in range(y % 2, 240, 4):
                        self.dot(x, y - 1, c)
                        self.dot(x + 2, y, self.pixels[y - 2][x])
        for _ in range(130):
            x, y = rng(240), rng(62)
            if y > 33 and rng(2):
                continue
            self.dot(x, y, self.random.choice(("9888C8", "E8A8B0", STAR)))
        for x, y in ((11, 21), (48, 10), (213, 36), (153, 16), (79, 50), (120, 6), (184, 49)):
            self.line(x - 1, y, 3, "F89898")
            self.block(x, y - 1, 1, 3, "F89898")
            self.dot(x, y, STAR)
        # The long shafts of light hit the water in broken strips.
        self.disc(152, 84, 23, "F8C870")
        self.disc(152, 84, 19, "FFE088")
        self.disc(152, 84, 17, STAR)
        for y in range(94, 130):
            width = max(4, 33 - (y - 94))
            self.line(152 - width - rng(7), y, 2 * width + rng(9), "F89058")
            self.line(152 - width // 2 - rng(5), y, width + rng(9), GILT if y % 3 else STAR)
            for _ in range(22):
                x = rng(240)
                color = GILT if abs(x - 152) < 40 else "D86078" if y < 110 else "984870"
                self.line(x, y, rng(1, 9), color)

    def cloud(self, x, y, lumps, dark, light):
        # A continuous lit edge, with the cloud broken into horizontal terraces.
        gleam = "FFB878"
        rng = self.random.randrange
        for cx, rise, radius in lumps:
            for h in range(rise + 1):
                size = isqrt((rise * rise - h*h) * radius * radius) // rise
                self.line(x + cx - size, y - h, size*2 + 1, light if h >= rise - 1 else dark)
            self.line(x + cx - radius - 4, y, radius * 2 + 9, gleam)
            self.line(x + cx - radius + rng(10), y + 2, radius + rng(6), light)
            self.line(x + cx - radius, y - rise // 2, radius, dark)
        self.line(x - 16, y - 2, 30, dark)
        for n in range(4):
            self.line(x + rng(-18, 50), y + rng(3, 9), rng(2, 14), light)

    def clouds(self):
        self.cloud(-32, 48, [(15, 12, 25), (28, 9, 21), (46, 5, 11), (55, 3, 12)],
                   "683068", "C85078")
        self.cloud(182, 62, [(4, 3, 11), (24, 6, 15), (42, 12, 22), (55, 20, 22)],
                   "883870", "F88068")
        self.cloud(13, 69, [(1, 21, 23), (24, 12, 18), (42, 8, 19), (61, 4, 21)],
                   "B85070", "F89868")
        self.cloud(82, 78, [(10, 4, 21), (29, 8, 16), (47, 4, 14), (57, 1, 8)],
                   "E87070", "F8A868")
        for x, y, w in [(97, 58, 25), (100, 60, 11), (63, 53, 8), (143, 54, 19),
                        (123, 84, 32), (164, 73, 34), (174, 75, 23), (160, 80, 22)]:
            self.line(x, y, w, "FFB878")
        for x, y in [(113, 52), (122, 48), (102, 55)]:
            self.dot(x - 2, y - 1, "482040")
            self.line(x - 1, y, 3, "482040")
            self.line(x + 2, y - 1, 2, "482040")
            self.dot(x, y + 1, "482040")

    def tower(self, x, y, w, color, roof, light, spire):
        rng = self.random.randrange
        self.block(x, y, w, 95 - y, color)
        self.block(x + w - 2, y, 2, 95 - y, light)
        self.block(x - 1, y - 1, w + 2, 2, roof)
        self.line(x, y + 1, w, color)
        if spire:
            for i in range(spire):
                p = i * (w // 2 + 1) // spire
                self.line(x + w // 2 - p, y + i - spire, p*2 + 1, roof)
                self.dot(x + w // 2 + p, y + i - spire, light)
            self.block(x + w // 2, y - spire - 4, 1, 6, roof)
            self.line(x + w // 2 - 1, y - spire - 2, 3, roof)
        else:
            for j in range(x - 1, x + w, 3):
                self.block(j, y - 3, 2, 2, roof)
        for floor in range(y + 4, 94, 6):
            self.line(x - 1, floor + 3, w + 2, roof)
            for window in range(x + 2, x + w - 1, 3):
                self.block(window, floor, 1, 2, GILT if rng(3) else roof)

    def town(self):
        rng = self.random.randrange
        for x in range(-6, 246, 2):
            distance = abs(x - 152)
            peak = 92 - max(0, distance - 12) // 11 - (abs(x - 98) % 40) // 8 + rng(3)
            self.block(x, peak, 2, 94 - peak, "D06060")
        for x in range(-6, 240, 6):
            h = abs(x - 152) // 20 + rng(5)
            w = rng(5, 9)
            c = "A84860" if abs(x - 152) > 16 else "D06060"
            self.block(x, 95 - h, w, h, c)
            if rng(4):
                self.block(x + 3, 92 - h, 2, 4, c)
        for x in range(0, 86, 4):
            self.block(x, 82 + x // 8, 5, 19 - x // 8, "682850")
        for x, y, w, spire in [(62, 80, 8, 4), (5, 59, 20, 0), (13, 55, 9, 10),
                              (34, 69, 19, 0), (46, 65, 10, 11), (27, 48, 11, 17),
                              (18, 69, 12, 18), (55, 76, 7, 0), (1, 71, 10, 15)]:
            self.tower(x, y, w, "582048", "281038", "A84860", spire)
        self.line(26, 55, 13, "281038")
        self.disc(32, 51, 3, "281038")
        self.disc(32, 51, 2, GILT)
        self.block(32, 50, 1, 2, "582048")
        self.dot(33, 52, "582048")
        for x in range(178, 240, 3):
            h = (x - 177) // 5 + rng(5)
            self.block(x, 99 - h, 3, h, "682850")
        for x, y, w, s in [(197, 86, 7, 4), (214, 77, 16, 0), (209, 72, 8, 10),
                           (226, 64, 12, 14), (233, 78, 9, 0)]:
            self.tower(x, y, w, "682850", "482040", "984870", s)
        for x in range(98):
            edge = 89 + x // 8 - rng(5)
            self.block(x, edge, 1, 103 - edge, "281038")
            self.block(239 - x // 2, edge + 1, 1, 103 - edge, "482040")
            if not rng(3):
                self.line(x, edge + 4, 2, "F89058")
        for x in [10, 82, 86, 90, 174, 210, 227]:
            self.block(x, 91, 1, 3, GILT)
            self.line(x - 1, 98, 3, GILT)

    def bridge(self):
        # Arches behind the foreground path, with open water in each span.
        for x in range(-12, 240, 32):
            self.line(x, 103, 32, INK)
            for i in range(32):
                thickness = max(2, 16 - isqrt(256 - (i-16)**2))
                self.block(x + i, 104, 1, thickness, "482040")
                if thickness > 5:
                    self.block(x + i, 105, 1, thickness - 4, INK)
            self.line(x - 3, 119, 7, INK)
            self.block(x - 2, 115, 5, 6, INK)
            for i in range(10):
                self.line(x - 3 + i % 3, 121 + i, 4, "582048")
        rng = self.random.randrange
        for x in range(240):
            for y in range(PAVING, 160):
                if y % 6 == 0:
                    color = "482040" if y != PAVING else "D06060"
                elif (x + y // 6 % 2 * 9) % 18 == 0:
                    color = "482040" if y < 143 else "181028"
                else:
                    color = ("582048" if y == PAVING + 1 else INK if y < 144 else NIGHT)
                self.dot(x, y, color)
        for _ in range(190):
            x, y = rng(240), rng(PAVING + 2, 160)
            self.line(x, y, rng(1, 5), "482040" if y < 144 else "281038")
        for x in (22, 213):
            self.block(x - 2, 97, 5, 36, NIGHT)
            self.block(x - 3, 125, 7, 7, NIGHT)
            self.block(x - 1, 104, 1, 19, "A84860")
            for j in range(3):
                self.line(x - 3, 104 + 9*j, 7, "582048")
                self.line(x - 3, 103 + 9*j, 7, "281038")
            self.disc(x, 93, 7, "482040")
            self.disc(x, 93, 5, "D06060")
            self.block(x - 3, 88, 7, 10, "FFB040")
            self.block(x - 2, 89, 5, 7, STAR)
            self.line(x - 5, 98, 11, NIGHT)
            self.line(x - 3, 99, 7, NIGHT)
            self.line(x - 5, 87, 11, NIGHT)
            for i in range(5):
                self.line(x - i, 82 + i, 2*i + 1, NIGHT)
            self.line(x - 5, 86, 11, "A84860")
        for x in range(240):
            d = min(x, 239 - x)
            if d < 38:
                self.block(x, 132 - rng(2, 10 if d < 23 else 4), 1, 9, NIGHT)
                for y in range(139, 160):
                    if d < rng(22) - (y-139)//2:
                        self.dot(x, y, NIGHT)
            if d < 58 and not rng(4):
                self.line(x, rng(127, 132), 2, GILT)

    def scene(self):
        self.horizon()
        self.clouds()
        self.town()
        self.bridge()
        return self


# Five rows of lowercase at two-pixel scale match the letter sprite.
TYPE = {
    "T": ("1111111", "1..1..1", "...1...", "...1...", "...1...", "...1...", "..111.."),
    "o": (".111.", "11..1", "1...1", "1..11", ".111."),
    "b": ("11...", ".1...", ".111.", ".1..1", ".1..1", ".1..1", ".111."),
    "d": ("...11", "...1.", ".111.", "1..1.", "1..1.", "1..1.", ".1111"),
    "e": (".111.", "1...1", "11111", "1....", ".111."),
    "c": (".1111", "1...1", "1....", "1....", ".1111"),
    "t": (".1..", "1111", ".1..", ".1..", ".1.1", "..1."),
    "i": ("1", ".", "1", "1", "1", "1", "1"),
    "u": ("1..1.", "1..1.", "1..1.", "1..1.", ".1111"),
    "n": (".....",),
    ".": ("1",),
    " ": ("..",)
}
BASELINE = 34


def headline(sky):
    phrase = "To be continued..."

    def width(c):
        return len(TYPE[c][0]) * 2 + (3 if c == "." else 2)

    x = (240 - sum(map(width, phrase))) // 2
    ink, homes = set(), []
    for letter in phrase:
        rows = TYPE[letter]
        if letter == "n":
            homes.append(x + 5)
        for iy, row in enumerate(rows):
            y = BASELINE + 2 * (iy - len(rows))
            for ix, glyph in enumerate(row):
                if glyph == "1":
                    ink.update((x + ix*2 + i, y + j) for i in (0, 1) for j in (0, 1))
        x += width(letter)
    for x, y in ink:
        for j in (-1, 0, 1, 2):
            sky.line(x - 1, y + j, 3, INK)
    for x, y in ink:
        sky.dot(x, y, STAR if y < BASELINE - 3 else GILT)
    for x in homes:
        sky.line(x - 4, BASELINE + 2, 9, INK)
        sky.line(x - 4, BASELINE + 1, 9, "F89898")
    return homes


def build():
    sky = Sky().scene()
    headline(sky)
    return backdrops.from_pixels(SET, "aqueduct", [["#" + c for c in row] for row in sky.pixels])
