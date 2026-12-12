"""ROM-side evidence for a constant whose Thumb uses no longer align."""
from types import SimpleNamespace
import unittest

from tools.scope import equiv_origin as eo, inverse


class ConstantOrigin(unittest.TestCase):
    def setUp(self):
        self.scope = SimpleNamespace(
            live_lengths=lambda wd, stage: {"flow": {23: 149}, "lreg": {34: 42}}[stage],
            equiv_constants=lambda wd: [(23, 63, 0x203B400, "table")],
            equiv_sets=lambda wd, p: 1,
            reg_nums=lambda line: {"mov sb, r5": [9, 5], "mov sl, r5": [10, 5]}[line],
        )
        self.draft = SimpleNamespace(
            wd="",
            rows=[{"rom": "adds r6, r5, #0"}, {"uid": 63, "draft": "mov sb, r5"}],
            values={23: inverse.Allocation(23, 9, 11, 298, 1107, rank=86, calls=5),
                    61: inverse.Allocation(61, 6, 11, 290, 1137, rank=85, calls=5),
                    34: inverse.Allocation(34, 6, 3, 34, 882, block=0, start=12)},
            seen={},
        )
        self.conflicts = {23: ({61}, {6})}

    def choices(self):
        return list(eo.predict(self.scope, self.draft, self.conflicts, inverse.priority))

    def test_use_post_equivalence_life_for_local_density(self):
        a, b, uid, _, span, pri, blocked = self.choices()[0]
        self.assertEqual((a.pseudo, b.pseudo, uid, span, pri, blocked), (23, 61, 63, 149, 2214, True))
        self.scope.live_lengths = lambda wd, stage: {23: 149, 34: 34}
        self.assertFalse(self.choices())

    def test_wrong_copy_or_contradictory_dest(self):
        self.draft.rows[0]["rom"] = "adds r6, r4, #0"
        self.assertFalse(self.choices())
        self.draft.rows[0]["rom"] = "adds r6, r5, #0"
        self.draft.seen[23] = {7: [11]}
        self.assertFalse(self.choices())

    def test_reload_needs_matching_literal_and_temporary(self):
        load = {"rom": "ldr r6, =0x203B400", "draft": "ldr r5, =0x203B400"}
        self.draft.rows[0] = load
        self.assertTrue(self.choices())
        for spelling in ("ldr r4, =0x203B400", "ldr r5, =0x203B402", "movs r5, #0"):
            load["draft"] = spelling
            self.assertFalse(self.choices())

    def test_two_low_destinations_need_an_aligned_use(self):
        rows = [{"rom": "ldr r5, =0x203B400", "draft": "ldr r6, =0x203B400"}]
        self.assertEqual(eo.destination(self.scope, rows, 63, 0x203B400, 6, {5: [39]}), 5)
        self.assertIsNone(eo.destination(self.scope, rows, 63, 0x203B400, 6, {}))
        self.assertIsNone(eo.destination(self.scope, rows, 63, 0x203B400, 6, {4: [39]}))

    def test_conflict_and_single_doubling_required(self):
        self.conflicts = {}
        self.assertFalse(self.choices())
        self.conflicts = {23: ({61}, set())}
        self.assertTrue(self.choices())
        self.scope.equiv_sets = lambda wd, p: 2
        self.assertFalse(self.choices())

    def test_replay_checks_actual_placement_and_all_stats(self):
        a = self.draft.values[23]
        record = ("G", 83, 2214, 11, 149, 5, 6)
        self.assertTrue(eo.confirmed(record, a, 6, 149, 2214))
        for index in (0, 2, 3, 4, 5, 6):
            other = record[:index] + (-1,) + record[index + 1:]
            self.assertFalse(eo.confirmed(other, a, 6, 149, 2214))


if __name__ == "__main__":
    unittest.main()
