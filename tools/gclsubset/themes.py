"""Three original arrangements of a tune for a little letter in boots."""
from . import score


def _tone(name, attack, decay, sustain, release):
    return dict(score.instruments()[name], adsr=[attack, decay, sustain, release])


def _part(instrument, volume, notes, *, pan=0, gate=90, velocity=100):
    return dict(instrument=instrument, notes=notes, volume=volume, pan=pan,
                gate=gate, velocity=velocity)


def _boots():
    tune = """
        D5:9 A4:3/78 D5:6 F#5:6 A5:12 r:6 F#5:6 |
        E5:9 C#5:3/78 E5:6 G5:6 F#5:12 E5:12/80 |
        D5:6 D5:6/84 B5:12 A5:9 F#5:3/80 D5:12 |
        E5:6 G5:6 A5:6 B5:6 G5:12 r:12 |
        D5:9 A4:3/78 D5:6 F#5:6 A5:12 C#6:6/88 D6:6 |
        B5:12 G5:12 E5:12 D5:6 E5:6 |
        F#5:6 G5:6 B5:12 A5:9 E5:3/82 C#5:6 A4:6 |
        D5:12 F#5:6 A5:6/95 D6:18 r:6
    """
    beat = "C4:12/105 r:36 | C4:12 r:24 C4:6/65 C4:6/72 | " * 3
    beat += "C4:12/102 r:12 C4:12 r:12 | C4:12 r:12 C4:12 r:12"
    return dict(id=114, name="Little Boots", bpm=120, ticks=384, loop=False, tracks=[
        _part(_tone("bell", 255, 246, 0, 187), 62, tune, gate=87, pan=-5),
        _part("flute", 62, """
            r:24 A4:12 r:12 | r:24 F#4:12 E4:12 |
            D4:12 B4:12 A4:12 F#4:12 | E4:12 D4:12 B3:12 D4:12 |
            F#4:12 A4:12 D5:12 A4:12 | G4:24 B4:12 A4:12 |
            G4:12 B4:12 E4:12 A4:12 | F#4:24 D5:18 r:6
        """, pan=13, gate=91, velocity=86),
        _part("pizzicato", 35, """
            D3:12 r:12 A3:12 r:12 | C#3:12 r:12 A3:12 r:12 |
            B2:12 r:12 F#3:12 r:12 | G2:12 r:12 D3:12 A2:12 |
            F#2:12 r:12 D3:12 r:12 | G2:12 r:12 D3:12 r:12 |
            E3:12 B2:12 A2:12 E3:12 | D3:24 D3:12 r:12
        """, gate=68, pan=-10, velocity=86),
        _part("piano", 39, """
            r:12 F#4+A4:12 r:12 F#4+A4:12 | r:12 E4+A4:12 r:12 E4+G4:12 |
            r:12 D4+F#4:12 r:12 B3+F#4:12 | r:12 B3+D4:12 r:12 B3+D4:12 |
            r:12 A3+D4:12 r:12 D4+F#4:12 | r:12 B3+D4:12 r:12 G3+B3:12 |
            r:12 E4+G4:12 r:12 C#4+G4:12 | D4+F#4+A4:18 r:6 D4+F#4+A4:18 r:6
        """, gate=64, pan=12, velocity=90),
        _part("whistle", 46, """
            r:60 A5:6/78 G5:6 r:24 |
            r:72 G5:6 A5:6 B5:6 C#6:6 |
            r:48 r:18 D6:6 C#6:6 B5:6 r:12 |
            r:48 F#5:6 A5:6 D6:6 F#6:6 A6:12 r:12
        """, pan=-22, gate=75),
        _part("kick", 25, beat, velocity=74),
        _part("hat", 28, "r:12 C4:12/83 r:12 C4:12/96 | " * 7, pan=20, velocity=75),
    ])


def _music_box():
    melody = """
        D5:12 A4:6/67 D5:6/84 F#5:12 A5:24/108 F#5:12/71 |
        E5:18 C#5:6/64 E5:12 G5:12 F#5:12/87 E5:12/74 |
        D5:12 D5:12/77 B5:18 A5:6/84 F#5:12 D5:12/74 |
        E5:6 G5:6 A5:12 B5:12 G5:18 E5:6/70 D5:12/80 |
        C#5:12 D5:12/83 E5:12 A5:18 G5:6/77 E5:12 |
        D5:12 A4:6/60 D5:6/70 F#5:12/77 D6:24/84 r:12
    """
    return dict(id=115, name="Boots by the Door", bpm=72, ticks=432, loop=False, tracks=[
        _part(_tone("bell", 231, 249, 20, 229), 52, melody, pan=-4, gate=96, velocity=97),
        _part(_tone("piano", 224, 243, 31, 223), 39, """
            D3:12 A3:12/70 D4:12 F#4:12/65 A4:12/80 D4:12/62 |
            C#3:12 A3:12/70 C#4:12 E4:12/70 G4:12 A3:12/66 |
            B2:12 F#3:12 D4:12 F#4:12/70 A4:12 F#4:12/65 |
            G2:12 D3:12 G3:12 B3:12/75 D4:12 B3:12/61 |
            A2:12 E3:12 A3:12 C#4:12/73 G4:12 E4:12/62 |
            D3:12 A3:12/68 D4:12 F#4:12/65 A4:12/52 r:12
        """, pan=12, gate=99, velocity=83),
        _part(_tone("soft", 39, 251, 114, 231), 49, """
            F#3+A3:72 | E3+A3:72 | D3+F#3:72 |
            B2+D3:72 | C#3+E3:72 | D3+A3:60 r:12
        """, pan=-12, gate=97, velocity=79),
        _part(_tone("whistle", 66, 245, 56, 222), 58, """
            r:72 | r:36 E5:12 D5:12 C#5:12 |
            B4:24 r:24 D5:12/60 E5:12/65 | G5:24 r:48 |
            r:72 | r:24 F#5:6 A5:6 D6:24/69 r:12
        """, pan=18, gate=78, velocity=78),
        _part(_tone("choir", 22, 244, 129, 220), 31,
              "A3:72 | C#4:72 | D4:72 | G3:72 | E4:72 | D4:60 r:12",
              pan=21, gate=98, velocity=75),
    ])


def _race():
    melody = """
        r:24 D5:9 A4:3 D5:12 r:24 D5:9 A4:3 D5:12 |
        r:24 E5:9 B4:3 E5:12 r:24 F#5:9 C#5:3 F#5:12 |
        G5:12 r:12 G5:12 r:12 A5:12 r:6 A5:6 A5:12 A4:12 |
        D5:18 E5:6 F#5:12 A5:12 D6:12 C#6:12 B5:12 A5:12 |
        D5:9 A4:3 D5:6 F#5:6 A5:12 r:6 F#5:6 E5:9 C#5:3 E5:6 G5:6 F#5:12 E5:12 |
        D5:6 D5:6 B5:12 A5:9 F#5:3 D5:12 E5:6 G5:6 A5:6 B5:6 G5:12 r:12 |
        E5:9 B4:3 E5:6 G5:6 B5:12 r:6 G5:6 F#5:9 D5:3 F#5:6 A5:6 G5:12 F#5:12 |
        E5:6 E5:6 C#6:12 B5:9 G5:3 E5:12 A5:12 G5:12 E5:12 r:12 |
        F#5:18 A5:6 C#6:12 A5:12 F#5:12 D5:6 E5:6 F#5:12 A5:12 |
        B5:12 F#5:12 D5:12 F#5:12 E5:18 D5:6 C#5:12 D5:12 |
        G5:18 B5:6 D6:12 B5:12 G5:12 E5:6 F#5:6 G5:12 B5:12 |
        A5:12 G5:12 E5:12 C#5:12 A4:12 B4:12 C#5:12 r:12 |
        A5:9 E5:3 A5:6 C#6:6 E6:12 C#6:12 D6:12 B5:12 A5:12 G5:12 |
        F#5:12 E5:6 D5:6 E5:12 G5:12 A5:18 B5:6 C#6:12 A5:12 |
        D6:24 A5:12 F#5:12 D5:9 A4:3 D5:6 F#5:6 A5:12 C#6:6 D6:6 |
        B5:12 G5:12 E5:12 D5:6 E5:6 F#5:6 A5:6 D6:24 r:12
    """
    roots = ["D3", "E3", "G2", "A2", "D3", "B2", "E3", "A2",
             "F#2", "B2", "G2", "A2", "A2", "A2", "D3", "D3"]
    answers = ["A3", "B3", "D3", "E3", "A3", "F#3", "B3", "E3",
               "C#3", "F#3", "D3", "E3", "A3", "E3", "A3", "D4"]
    bass = " | ".join(f"{a}:18 {b}:6/77 {a}:12 {b}:12 {a}:12 r:12 {b}:12 {a}:12"
                      for a, b in zip(roots, answers))

    # On the fast line through Six Switches, meet each green with a bell.
    # The last two land a sixteenth after the downbeat. Leave the line
    # sparse here so the game can mix the pickup effects in real time.
    hits = [(384, "D6"), (576, "E6"), (768, "F#6"),
            (960, "G6"), (1158, "A6"), (1350, "D7")]
    bells = [dict(at=t, pitch=key, length=22, velocity=110) for t, key in hits]
    return dict(id=116, name="Six Merry Switches", bpm=160, ticks=1536, loop=True, tracks=[
        _part("flute", 82, melody, gate=85, pan=-4),
        _part(_tone("pizzicato", 187, 248, 49, 152), 38, bass, gate=69, pan=-7, velocity=95),
        _part(_tone("bell", 232, 249, 10, 204), 47, bells, pan=-12),
        _part("kick", 35, "C4:12 r:36 C4:12 r:36 | " * 16, velocity=88),
        _part("snare", 41, "r:192 " + "r:24 C4:12 r:36 C4:12 r:12 | " * 14, velocity=81),
        _part("hat", 39, "r:192 " + "r:12 C4:12/71 r:12 C4:6 C4:6/66 | " * 28,
              pan=23, velocity=94),
    ])


SONGS = {"boots": _boots, "music_box": _music_box, "race": _race}
