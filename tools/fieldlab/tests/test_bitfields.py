"""Port word coordinates, named member checks and byte-only ranking."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from fieldlab.catalog import VERSION, discover, port_coordinate, shared_anchors, summarize_port
from fieldlab.query import Query


def make_field(name, offset, width, bits=0, bit=0, kind="named"):
    return dict(name=name, off=offset, size=width, bits=bits, bit=bit,
                uses={"R": 1, "W": 1}, **{"class": kind})


def compare(member, *, off=7, bit=0, width=8, size=8):
    record = {"kind": "struct", "name": "Rotation", "file_name": "include/rotation.h",
              "anonymous": False, "fields": [0], "size": 8}
    field = make_field("turnSpeed", off, 1, width, bit)
    metadata = {"types": {"struct Rotation": {"k": "struct", "size": size,
                                               "fields": [dict(name="turnSpeed", **member)]}}}
    return summarize_port(record, [field], metadata), field


class PortBitfields(unittest.TestCase):
    def test_word_displacement_becomes_a_local_bit(self):
        result, field = compare({"off": 4, "bit": 24, "bits": 8})
        self.assertEqual(result, {"state": "agree", "size": 8, "matched": 1, "total": 1})
        self.assertEqual((field["port"], field["portBit"], field["portBits"]), (7, 0, 8))

    def test_non_byte_aligned_and_crossing_fields(self):
        self.assertEqual(port_coordinate({"off": 4, "bit": 13, "bits": 9}), (5, 5, 9))
        result, _ = compare({"off": 4, "bit": 13, "bits": 9}, off=5, bit=5, width=9)
        self.assertEqual(result["state"], "agree")

    def test_wrong_bit_width_and_member_form_stay_visible(self):
        for member in ({"off": 4, "bit": 25, "bits": 8}, {"off": 4, "bit": 24, "bits": 7},
                       {"off": 7}, {"off": 4, "bit": 23, "bits": 8}):
            with self.subTest(member=member):
                result, _ = compare(member)
                self.assertEqual(result["state"], "different")
                self.assertEqual(result["matched"], 0)
        result, _ = compare({"off": 4, "bit": 24, "bits": 8}, size=12)
        self.assertEqual(result["state"], "different")
        self.assertEqual(result["matched"], 1)

    def test_missing_coordinates_are_partial(self):
        for member in ({"off": 4, "bits": 8}, {"off": 4, "bit": 24}, {"off": 4, "bit": -1, "bits": 1},
                       {"off": 4, "bit": 32, "bits": 8}, {"off": 4, "bit": 24, "bits": 0}, {}):
            with self.subTest(member=member):
                result, field = compare(member)
                self.assertEqual(result["state"], "partial")
                self.assertNotIn("port", field)

    def test_bitfields_never_contribute_to_anchors_or_lead_scores(self):
        fields = [make_field("turnSpeed", 7, 1, 8), make_field("heading", 0, 4),
                  make_field("unknown08", 8, 4, kind="unknown"), make_field("turnSpeed", 7, 1),
                  make_field("heading", 0, 4), make_field("destination", 8, 4)]
        data = {"fields": fields, "records": [{"fields": [0, 1, 2]}, {"fields": [3, 4, 5]}]}
        relation = {"a": 0, "b": 1, "proof": [["argument", "Pass", 0, 1]]}
        data["relations"] = [relation]
        for first, second in ((8, 0), (0, 8), (8, 8)):
            fields[0]["bits"], fields[3]["bits"] = first, second
            relation["anchors"] = shared_anchors(data, 0, 1)
            self.assertEqual(relation["anchors"], [("heading", 0, 4)])
            self.assertEqual(discover(data), [[2, 5, 0, 18, "gap"]])
        fields[5]["bits"] = 1
        self.assertFalse(discover(data))
        fields[0]["bits"] = fields[3]["bits"] = fields[5]["bits"] = 0
        relation["anchors"] = shared_anchors(data, 0, 1)
        self.assertEqual(discover(data), [[2, 5, 0, 19, "gap"]])

    def test_legacy_catalog_cannot_reuse_previous_scores(self):
        with self.assertRaisesRegex(ValueError, "Incompatible"):
            Query({"version": VERSION - 1})


if __name__ == "__main__":
    unittest.main()
