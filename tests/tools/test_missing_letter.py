"""Keep the example playable and editable with a fresh local build."""
import hashlib
import json
from pathlib import Path
import shutil
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/studio"), str(ROOT / "tools"), str(ROOT)]
from tools.gclsubset import letter, stage
from tools.showcase.letter import scenes, sky, story
from tools.showcase.letter.__main__ import OUT, link
from tools.studio.play import projects, ROM


class Episode(unittest.TestCase):
    def test_paths(self):
        north, south = [story.tape(route) for route in ("north", "south")]
        self.assertEqual(north[:31], south[:31])
        self.assertEqual([north[31]["keys"], south[31]["keys"]], ["up+right", "down+left"])
        for path, total in ((north, 10795), (south, 9235)):
            self.assertEqual(sum(s["frames"] for s in path), total)
            self.assertEqual(projects.playback(dict(stepsFrom="power-on", steps=path, ready=1292))["steps"], path)
        self.assertEqual(story.tape("north"), north)

    def test_editable_ending(self):
        first = letter.preset()
        twin = scenes.sister()
        self.assertNotEqual(first["frames"][0], twin["frames"][0])
        self.assertEqual(first, letter.preset())
        art = sky.build()
        self.assertEqual((len(art["rows"]), {len(row) for row in art["rows"]}), (160, {240}))
        assets = dict(sprites=[first, twin, "cursor"], backdrops=[art])
        end = scenes.curtain()
        edits = stage.build(end, assets)
        assets["scripts"] = [dict(id=k, source=v) for k, v in edits.items()]
        read = stage.read(assets, end["entry"])
        self.assertEqual(stage.build(read, assets), edits)

    @unittest.skipUnless(ROM.is_file() and (OUT / "capture.json").is_file() and shutil.which("node"),
                         "run python -m tools.showcase.letter to generate a local capture")
    def test_compiled_episode(self):
        capture = json.loads((OUT / "capture.json").read_text())
        north = story.make(capture)
        south = story.make(capture, "south")
        self.assertEqual(north, dict(south, **story.route("north")))
        for draft in (north, south):
            self.assertEqual(projects.playback(draft)["chapters"], draft["chapters"])
        for key in (2799, 16204):
            shot = stage.read(north, key)
            scripts = {row["id"]: row["source"] for row in north["scripts"]}
            for pid, source in stage.build(shot, north).items():
                self.assertEqual(scripts[pid], source)
        _, patch = link(north)
        self.assertEqual(hashlib.sha256(patch).hexdigest(), hashlib.sha256((OUT / "letter.ips").read_bytes()).hexdigest())


if __name__ == "__main__":
    unittest.main()
