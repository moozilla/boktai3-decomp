"""Independent decoding and cartridge execution of original CB05 additions."""
import os
from pathlib import Path
import shutil
import struct
import unittest

from tools.gclsubset import cursor_scene, dialogue, project as p, sprites, vmcheck
from tools.assets import archive
from tools.assets.sprites import Package


BASE = Path(os.environ.get("BOKTAI3_ROM", p.ROOT / "baserom.gba"))


def glint(**edits):
    return dict(dict(name="glint", id=0x7CD1, colors=["#ff9933", "#70e0ff"], origin=[1, 1],
                     frames=[dict(name="idle", rows=[".1", "22"])]), **edits)


def resources(rom, kind):
    """Follow the directory and offsets exactly as the 32-bit VM sees them."""
    base = dict(archive.directory(rom))[archive.TYPE_KEYS[kind]]
    count, keys, offsets = struct.unpack_from("<III", rom, base-p.ROM)
    ids = struct.unpack_from(f"<{count}H", rom, base+keys-p.ROM)
    addresses = struct.unpack_from(f"<{count}I", rom, base+offsets-p.ROM)
    return [(key, (base+offset) & 0xFFFFFFFF) for key, offset in zip(ids, addresses)]


class ArtTest(unittest.TestCase):
    def test_preset(self):
        first = sprites.preset("cursor")
        self.assertEqual(first["id"], archive.strhash("cursor01"))
        first["frames"].clear()
        second = sprites.preset("cursor")
        self.assertEqual(second["frames"][8]["name"], "hold")
        with self.assertRaisesRegex(ValueError, "preset"):
            sprites.preset("../cursor")

    def test_obj_layouts(self):
        for w, h in ((8, 7), (11, 5), (8, 16), (15, 9), (31, 8), (4, 31),
                     (31, 13), (9, 21), (32, 32)):
            with self.subTest(width=w, height=h):
                frames = [dict(name=f"pose_{i}", rows=[("." * (w-1)) + "F"] * h)
                          for i in range(17)]
                sprite = glint(frames=frames, origin=[w, h], colors=["#abcdef"] * 15)
                data, info = sprites._package(sprite, 1)
                self.assertEqual(info["frames"]["pose_16"], 16)
                package = Package(data)
                for frame in package.frames():
                    self.assertEqual((frame["w"], frame["h"]), (w, h))
                    part, = package.parts(frame)
                    self.assertEqual((part["x"], part["y"]), (-w, -h))
                    self.assertEqual(part["w"], max(8, 1 << (w-1).bit_length()))
                    self.assertEqual(part["h"], max(8, 1 << (h-1).bit_length()))
                    last = part["tile"] + ((h-1)//8)*16 + ((w-1)//8)
                    self.assertEqual(package.pixel_rows(last)[(h-1)%8][(w-1)%8], 15)


@unittest.skipUnless(BASE.is_file() and shutil.which("node"), "needs baserom.gba and node")
class SpriteTest(unittest.TestCase):
    def test_extensions(self):
        before = bytearray(BASE.read_bytes())
        self.assertEqual(sprites.rebuild([])[0], before)
        old = dict(resources(before, 0xCB05))
        first = dict(resources(before, 0x9B1B))[0xC5E9]
        before[first-p.ROM+6] ^= 1  # caller's palette edit must survive
        before[p.FREE-p.ROM] = 1
        start = p.FREE + 4
        data = bytearray(before)
        image, report = sprites.rebuild(["cursor", glint()], data, free_start=start)
        self.assertEqual(data, before)
        self.assertEqual(report["freeStart"], start)
        self.assertEqual(report["freeUsed"] % 4, 0)
        added = {r["id"]: r["start"] for r in report["changes"]}
        self.assertEqual(resources(image, 0xCB05), sorted({**old, **added}.items()))
        pool = dict(resources(image, 0x9B1B))[0xC5E9]
        self.assertEqual(report["paletteData"], pool+4)
        self.assertEqual(report["paletteCount"], 957)
        self.assertEqual(struct.unpack_from("<H", image, pool-p.ROM)[0], 957)
        self.assertEqual(image[pool-p.ROM+2:pool-p.ROM+4+955*32],
                         before[first-p.ROM+2:first-p.ROM+4+955*32])
        colors = struct.unpack_from("<16H", image, pool-p.ROM+4+956*32)
        self.assertEqual(colors, (0, 31 + 19*32 + 6*1024, 14 + 28*32 + 31*1024) + (0,)*13)
        for row in report["ranges"]:
            lo, hi = row["start"]-p.ROM, row["end"]-p.ROM
            self.assertLessEqual(row["end"], start+report["freeUsed"])
            self.assertEqual(data[lo:hi], before[lo:hi])
            data[lo:hi] = image[lo:hi]
        self.assertEqual(data, image)

        # The independent viewer must reconstruct every source pixel.
        for change, sprite in zip(report["changes"], (sprites.preset("cursor"), glint())):
            package = Package(image[change["start"]-p.ROM:change["end"]-p.ROM])
            self.assertEqual(package.h0, change["palette"])
            self.assertEqual(package.nframes, len(sprite["frames"]))
            for frame in package.frames():
                part, = package.parts(frame)
                expected = sprite["frames"][frame["id"]]
                self.assertEqual(change["frames"][expected["name"]], frame["id"])
                for y, row in enumerate(expected["rows"]):
                    pixels = []
                    for x in range(0, len(row), 8):
                        pixels += package.pixel_rows(part["tile"]+16*(y//8)+x//8)[y % 8]
                    self.assertEqual("".join(".123456789ABCDEF"[i] for i in pixels[:len(row)]), row)

    def test_refusals(self):
        base = BASE.read_bytes()
        existing = resources(base, 0xCB05)[0][0]
        bad = [dict(), glint(name=""), glint(id=True), glint(id=-1), glint(id=65536),
               glint(id=existing), glint(origin=[3, 0]), glint(origin=[1.0, 1]),
               glint(colors=["#xxx"]), glint(colors=["#abcdef"]*16), glint(colors=[]),
               glint(frames=[]), glint(frames=glint()["frames"]*2),
               glint(frames=[dict(name="f", rows=["."]*33)]),
               glint(frames=[dict(name="f", rows=[""])]),
               glint(frames=[dict(name="f", rows=["3"])]),
               glint(frames=[dict(name="f", rows=["11", "."])]),
               glint(frames=[dict(name=f"f{i}", rows=["."*32]*32) for i in range(257)])]
        for item in bad:
            with self.subTest(sprite=item), self.assertRaises(ValueError):
                sprites.rebuild([item])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            sprites.rebuild(["cursor", glint(name="cursor")])
        with self.assertRaisesRegex(ValueError, "already exists"):
            sprites.rebuild(["cursor", glint(id=0x7CD0)])
        with self.assertRaisesRegex(ValueError, "overflow"):
            sprites.rebuild(["cursor"], free_start=p.LIMIT - 16)
        with self.assertRaisesRegex(ValueError, "aligned"):
            sprites.rebuild(["cursor"], free_start=p.FREE + 1)
        active, report = sprites.rebuild(["cursor"])
        with self.assertRaisesRegex(ValueError, "redirected"):
            sprites.rebuild([glint()], active, free_start=p.FREE+report["freeUsed"])
        occupied = bytearray(base)
        occupied[p.FREE-p.ROM+0x5000] = 1
        with self.assertRaisesRegex(ValueError, "occupied"):
            sprites.rebuild(["cursor"], occupied)

    def test_two_room_trial(self):
        trial = cursor_scene.trial("energy", travel=True)
        self.assertEqual(sum(step["frames"] for step in trial["steps"]), 3342)
        self.assertEqual(sum(step["frames"] for step in cursor_scene.inputs("cancel")), 2710)
        with self.assertRaises(ValueError):
            cursor_scene.inputs("other")
        image, art = sprites.rebuild(trial["sprites"])
        pages = {entry["id"]: entry["text"] for entry in trial["texts"]}
        edits = {entry["id"]: entry["source"] for entry in trial["scripts"]}
        image, text = dialogue.rebuild(pages, image, free_start=p.FREE+art["freeUsed"])
        image, gcl = p.rebuild(edits, image, allow_new=True, layout="redirect",
                               text_count=text["textCount"], free_start=text["freeStart"]+text["freeUsed"])
        self.assertEqual(len(image), p.LIMIT-p.ROM)
        self.assertEqual(len(gcl["changes"]), len(edits))

    @vmcheck.needs_harness
    def test_boot_lookup_and_frame_change(self):
        image, art = sprites.rebuild(["cursor"])
        image, text = dialogue.rebuild({dialogue.FIRST: "I missed."}, image,
                                       free_start=p.FREE+art["freeUsed"])
        edits = {1430: """proc 1430 {
          chara ProjectedSpriteManager(key(0x11c1)) -capacity(1);
          command ProjectedSprite_Add() -tag(key(0x7ad0)) -resource(key(0x7cd0)) -frame(4)
            -position(12, 23, 34) -priority(2);
          command ProjectedSprite_MoveTo() -tag(key(0x7ad0)) -position(45, 56, 67) -frames(7);
          command ProjectedSprite_SetFrame() -tag(key(0x7ad0)) -frame(8);
        }"""}
        image, _ = p.rebuild(edits, image, layout="redirect", text_count=text["textCount"],
                             free_start=text["freeStart"]+text["freeUsed"])
        rows = vmcheck.probes(image, rebase=0x082196C4, glyph=0x08219728, tick=0x08055828)
        # The original archive lookup passed this package to ResourceHeader_Relocate.
        # AnimSprite_SelectGlyph then selected both frames on that header copy.
        start = art["changes"][0]["start"]
        copy, = [r["r0"] for r in rows if r["probe"] == "rebase" and int(r["r1"], 16) == start]
        self.assertEqual([int(r["r2"], 16) for r in rows
                          if r["probe"] == "glyph" and r["r1"] == copy], [4, 8])
        self.assertGreater(sum(r["probe"] == "tick" for r in rows), 7)
