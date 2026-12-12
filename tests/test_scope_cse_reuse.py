"""CSE reuse must have ROM demand, a lost definition and a traversed branch."""
from types import SimpleNamespace
import unittest

from tools.scope import cse_reuse as reuse


class CseReuse(unittest.TestCase):
    def test_considered_jump_need_not_be_taken(self):
        trace = """follow k=1 pass=1 jump=70 label=192 line=12
follow k=2 pass=1 jump=200 label=245 line=28
path pass=1 from=1 to=245 cuid=0..132 branches=2: 70T 200N
follow k=1 pass=2 jump=70 label=192 line=12
path pass=2 from=1 to=288 cuid=0..91 branches=2: 70T 200T
"""
        self.assertEqual(reuse.traversed(trace), {(70, 192): {1, 2}})

    def test_cse_substitution_needs_missing_machine_operation_and_unique_definitions(self):
        before = {67: "(set (reg:SI 50) (lshiftrt:SI (reg:SI 51) (const_int 16)))",
                  197: "(set (reg:SI 100) (lshiftrt:SI (reg:SI 101) (const_int 16)))",
                  199: "(set (cc0) (compare (reg:SI 100) (const_int 7)))"}
        after = {67: before[67], 199: before[199].replace("100", "50")}
        order = {u: i for i, u in enumerate((67, 70, 192, 197, 199))}
        rows = [dict(tag="=", uid=67, draft="lsrs"), dict(tag="-", rom="lsrs"),
                dict(tag="=", uid=199, draft="cmp")]

        def cases(early=before, late=after, edges={(70, 192): {1, 2}}):
            return list(reuse.candidates(rows, early, late, order, edges, str))

        self.assertEqual(cases(), [dict(jump=70, label=192, kept=67, lost=197, use=199,
                                        old=100, new=50, passes=[1, 2])])
        self.assertEqual(cases(edges={(70, 192): {2}}), [])
        self.assertEqual(cases(edges={(70, 199): {1}}), [])
        self.assertEqual(cases(late={**after, 197: before[197]}), [])
        self.assertEqual(cases(early={**before, 68: before[197]}), [])
        self.assertEqual(cases(late={**after, 199: after[199].replace("int 7", "int 5")}), [])
        rows[1]["rom"] = "lsls"
        self.assertEqual(cases(), [])

    def test_two_pass_control_is_measured_and_reported_separately(self):
        def compile_trial(src, func, env, plain):
            self.assertFalse(plain)
            setting = env["CSE_NOFOLLOW_JUMP"]
            calls.append(setting)
            return trials[setting], 0, []

        scope = SimpleNamespace(fast_compile=compile_trial, inventory=lambda: (None, None, {"f": 4}),
                                rom_name=lambda src, func: func, rom_bytes=lambda: b"abcd", off=int)
        calls = []
        plan = dict(jump=70, passes=[1, 2])
        trials = {"70": b"abcd", "70:1": b"abd", "70:2": b"abcz"}
        self.assertEqual(reuse.verify(scope, "a.c", "f", plan)["single_pass"], {1: 2, 2: 1})
        self.assertEqual(calls, ["70", "70:1", "70:2"])
        calls.clear()
        trials["70"] = b"abc"
        self.assertIsNone(reuse.verify(scope, "a.c", "f", plan))
        self.assertEqual(calls, ["70"])
