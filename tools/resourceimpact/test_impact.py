"""Synthetic unit tests. Optionally validate a local generated page as well."""
from collections import Counter
from contextlib import redirect_stderr, redirect_stdout
import io
import struct
import sys
from unittest.mock import patch
import base64
import json
import os
from pathlib import Path
import unittest
import zlib

import impact


def record(kind, bank, code):
    return dict(kind=kind, hash="ABCD", base=bank, addr=30,
                frames=[[0, 1, 1, 60, None, [code, 1]]], animations=[])


class AssignmentTests(unittest.TestCase):
    def test_duplicate_id_uses_first_even_when_later_default_matches(self):
        records = [record("large", 2, 6), record("large", 1, 1), record("package", 1, 5)]
        links = {(i, r["base"]): [True, []] for i, r in enumerate(records)}
        requests = {("ABCD", 1): {("run", 10): {1, -1}, ("trace", 20): set()},
                    ("ABCD", 0): {("code", 30): set()},
                    ("ABCD", 4): {("run", 10): {4}}, ("FFFF", 1): {("run", 50): {2}}}
        missing, callers = impact.project({"ABCD": [0, 1]}, records, links,
                                          requests, 4, lambda addr: None)
        self.assertEqual(links[1, 1], [True, []])
        self.assertIn((0, 1), links)
        self.assertIn((0, 0), links)
        self.assertFalse(records[2]["duplicate"])
        self.assertEqual({x[2] for x in missing}, {"missing", "range"})
        self.assertIn(10, callers)
        rows = impact.explain(dict(records=records, links=[
            [i, b, d, e] for (i, b), (d, e) in links.items()]), {1: {6}})
        by_id = {row["record"]: row for row in rows}
        self.assertEqual(by_id[0]["pixels"], 1)
        self.assertEqual(by_id[0]["scenes"], [1])
        self.assertTrue(by_id[0]["observed"])
        self.assertTrue(by_id[1]["shadowed"])
        self.assertEqual(by_id[1]["first_match"], 0)
        self.assertFalse(by_id[1]["observed"])
        self.assertEqual(by_id[1]["pixels"], 0)
        self.assertFalse(by_id[2]["observed"])

    def test_decoded_package_index_is_independent_of_frame_id(self):
        sprite = record("package", 2, 1)
        sprite["frames"] = [[0, 4, 1, 0, 99, [1, 2, 17, 1]]]
        sprite["animations"] = [[9, [(0, 3), (0, 7)], 0]]
        rows = impact.explain(dict(records=[sprite], links=[[0, b, True, []] for b in (2, 3)]),
                              {2: {1}, 3: {1}})
        self.assertEqual([(r["pixels"], r["frames"], r["keys"]) for r in rows],
                         [(2, 1, 2), (1, 1, 2)])

    def test_preserve_all_variants_and_named_references(self):
        observed = list(impact.variant_entries(
            "4@run 00000010 00000020 + trace sub_00000015 + script C=2 (base 2);5@code Example"))
        self.assertEqual(observed, [(4, "run", 16), (4, "run", 32), (4, "trace", 21),
                                    (4, "script", "C=2 (base 2)"), (5, "code", "Example")])
        with self.assertRaises(ValueError):
            list(impact.variant_entries("4@run invalid"))

    def test_absent_frames_and_unoccupied_slots_are_unchanged(self):
        buf = bytearray()
        frame = impact.indexed_frame(None, buf, 0)
        self.assertEqual(frame[1:3], [0, 0])
        r = record("large", 3, 1)
        r["frames"].append(frame)
        self.assertEqual(impact.touched(r, 3, {2}), {})

    def test_reject_outside_ignored_output(self):
        root = Path(__file__).resolve().parent
        for path in ("src", "build", "build/../tools", "build/foo/src/reports"):
            with self.assertRaises(ValueError):
                impact.output_directory(root, path)
        self.assertEqual(impact.output_directory(root, "build/demo"), root / "build/demo")


class IntegrationTests(unittest.TestCase):
    def test_flipped_opaque_part_hides_one_lower_pixel(self):
        # Synthetic 8x8 fixture. A one-pixel upper layer flips to x=7.
        sys.path.insert(0, str(impact.repository() / "tools/assets"))
        import sprites
        header = struct.pack("<6H5I", 12, 1, 0, 2, 0, 2, 32, 52, 52, 68, 68)
        frame = struct.pack("<HHIhhHHI", 80, 2, 0, 0, 0, 8, 8, 0)
        parts = struct.pack("<HhhH", 4, 0, 0, 0xF000) + struct.pack("<HhhH", 0, 0, 0, 1)
        tiles = bytes([15]) + bytes(31) + bytes([255]) * 32
        package = sprites.Package(header + frame + parts + tiles)
        colors = [[(16 * g + i, 0, 0) for i in range(16)] for g in range(16)]
        buffer = bytearray()
        image = package.render(next(package.frames()), colors)
        result = impact.indexed_frame(image, buffer, 0, 80)
        self.assertEqual(buffer[7], 255)
        self.assertEqual(result[5], [15, 63, 255, 1])
        sprite = dict(kind="package", base=12, frames=[result])
        self.assertEqual(impact.touched(sprite, 27, {15}), {0: 1})
        self.assertEqual(impact.touched(sprite, 12, {15}), {0: 63})

    def test_invalid_option_combinations_fail_before_opening_a_file(self):
        for args in (["inspect", "--slot", "3"], ["inspect", "--no-survey"],
                     ["build", "--bank", "0"], ["inspect", "--plan", "example.json"]):
            with patch.object(sys, "argv", ["impact.py", *args]), redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as exc:
                    impact.main()
            self.assertEqual(exc.exception.code, 2)

    def test_unlinked_edits_warn_without_breaking_json(self):
        data = dict(sha1="mock", banks=[[0]*16, [0]*16],
                    records=[record("large", 0, 1)], links=[[0, 0, True, []]])
        plan = dict(format=impact.FORMAT, base="mock", changes=[[0, 1, 0, 1], [1, 1, 0, 1]])
        out, err = io.StringIO(), io.StringIO()
        with (patch.object(impact, "repository", return_value=Path.cwd()),
              patch.object(impact, "read_page", return_value=data),
              patch.object(Path, "read_text", return_value=json.dumps(plan)),
              patch.object(sys, "argv", ["impact.py", "check-plan", "--plan", "fixture.json"]),
              redirect_stdout(out), redirect_stderr(err)):
            impact.main()
        self.assertEqual(json.loads(out.getvalue())[0]["pixels"], 1)
        self.assertIn("bank 1", err.getvalue())


class PlanTests(unittest.TestCase):
    def test_enforce_bounds_types_and_base(self):
        data = dict(sha1="synthetic", banks=[[0, 32768] + [0] * 14])
        plan = dict(format=impact.FORMAT, base=data["sha1"], changes=[[0, 1, 32768, 32769]])
        self.assertEqual(impact.plan_changes(data, plan), {(0, 1): 32769})
        for changes in ([[0, 0, 0, 2]], [[0, 1, 32768, 1]], [[0, 1, 1, 2]],
                        [[0, 16, 0, 1]], [[0, 2, 0, 0]], [[0, 2, 0, -1]],
                        [[False, 2, 0, 1]], [[0, 2, 0, 65536]], plan["changes"] * 2):
            with self.assertRaises(ValueError):
                impact.plan_changes(data, dict(plan, changes=changes))
        for key in ("base", "format"):
            with self.assertRaises(ValueError):
                impact.plan_changes(data, dict(plan, **{key: "other"}))
        self.assertEqual(data["banks"][0][1], 32768)


@unittest.skipUnless(os.getenv("RESOURCEIMPACT_HTML"), "optional local viewer")
class GeneratedPageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        page = Path(os.environ["RESOURCEIMPACT_HTML"]).read_text()
        cls.data = json.loads(page.split(impact.META_TAG, 1)[1].split("</script>", 1)[0])
        encoded = page.split(impact.PIXEL_TAG, 1)[1].split("</script>", 1)[0]
        cls.pixels = zlib.decompress(base64.b64decode(encoded, validate=True))

    def test_every_frame_matches_its_visible_histogram(self):
        end = 0
        for r in self.data["records"]:
            for off, w, h, _, _, hist in r["frames"]:
                self.assertEqual(end, off)
                end = off + w * h
                actual = Counter(self.pixels[off:end])
                actual.pop(0, None)
                self.assertEqual(dict(zip(hist[::2], hist[1::2])), actual)
                self.assertTrue(all(code & 15 for code in actual))
                if r["kind"] == "large":
                    self.assertTrue(all(code < 16 for code in actual))
            for _, keys, _ in r["animations"]:
                self.assertTrue(all(0 <= i < len(r["frames"]) for i, duration in keys))
        self.assertEqual(end, self.data["pixels"])
        self.assertEqual(len(self.pixels), end)

    def test_no_logged_call_is_attached_to_a_shadowed_record(self):
        first = {}
        for i, r in enumerate(self.data["records"]):
            if r["kind"] == "large":
                first.setdefault(r["hash"], i)
        keys = set()
        for idx, bank, default, events in self.data["links"]:
            self.assertNotIn((idx, bank), keys)
            keys.add((idx, bank))
            self.assertIn(bank, range(len(self.data["banks"])))
            r = self.data["records"][idx]
            if events:
                self.assertEqual(first[r["hash"]], idx)
            if default and r["kind"] == "large":
                self.assertEqual(bank, r["base"])


if __name__ == "__main__":
    unittest.main()
