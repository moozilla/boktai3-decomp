#!/usr/bin/env python3
"""Tests for the stub build's IR rewrite (port/build_game.py stub_wrapper) and
tools/portcov/stubtest.py (pair selection, comparison, verdicts).

The controls (a known shown function and an empty callback) replay real recipes on
the stub build; they run only when build/port/game-stub/game.wasm exists and
STUBTEST_CONTROLS=1 is set (each takes a minute or so).
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port'))
sys.path.insert(0, str(ROOT / 'port/core'))
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools/portcov'))
import build_game  # noqa: E402
import stubtest  # noqa: E402

CLANG = Path('/opt/homebrew/opt/llvm/bin/clang')
SOURCE = r'''
typedef unsigned char u8;
struct S { int a; };
u8 Foo(struct S *s) { return s->a != 0; }
int Bar(int x, int y) { return x && y ? x + y : Foo(0); }
void Baz(struct S *s) { s->a = Bar(s->a, 2); }
struct S *Qux(struct S *s) { return s; }
static int Local(int x) { return x + 1; }
int Many(int n, ...) { return Local(n); }
'''
ADDRESSES = {'Foo': 0x08000101, 'Bar': 0x08000201, 'Baz': 0x08000301, 'Qux': 0x08000401, 'Many': 0x08000501}


def rewrite(stub):
    with tempfile.TemporaryDirectory() as scratch:
        c, ll = Path(scratch) / 't.c', Path(scratch) / 't.ll'
        c.write_text(SOURCE)
        subprocess.run([str(CLANG), '--target=wasm32', '-O2', '-Xclang', '-disable-llvm-passes', '-fno-builtin',
                        '-S', '-emit-llvm', str(c), '-o', str(ll)], check=True)
        owner = {name: 'u' for name in ADDRESSES}
        units = {address & ~1: 'u' for address in ADDRESSES.values()}
        text = build_game.add_hooks(ll.read_text(), ADDRESSES, owner, 'u', units, {}, False, stub=stub)
        out = Path(scratch) / 'out.ll'
        out.write_text(text)
        compiled = subprocess.run([str(CLANG), '--target=wasm32', '-O2', '-Wno-override-module', '-c', str(out),
                                   '-o', str(Path(scratch) / 'out.o')], capture_output=True, text=True)
        return text, compiled


@unittest.skipUnless(CLANG.exists(), 'needs Homebrew LLVM clang')
class StubWrapperTest(unittest.TestCase):
    def test_default_build_is_unchanged(self):
        text, compiled = rewrite(False)
        self.assertEqual(compiled.returncode, 0, compiled.stderr)
        self.assertNotIn('port_stub_enter', text)
        self.assertNotIn('__stub_orig', text)

    def test_wrappers_compile_and_keep_signatures(self):
        text, compiled = rewrite(True)
        self.assertEqual(compiled.returncode, 0, compiled.stderr)
        for name in ('Foo', 'Bar', 'Baz', 'Qux'):
            self.assertIn(f'@{name}.__stub_orig(', text)
            self.assertRegex(text, rf'define internal [^@]*@{name}\.__stub_orig\(')
        self.assertIn('define hidden zeroext i8 @Foo(ptr noundef %0) {', text)
        self.assertIn('call zeroext i8 @Foo.__stub_orig(ptr noundef %0)', text)
        self.assertIn('call i32 @port_stub_enter(i32 134218240)', text)  # Bar, Thumb bit clear
        # Mode 2: first argument of the return type, else 1 (integers) or zero.
        self.assertIn('select i1 %__stub_two, i32 %0, i32 0', text)    # Bar(int x, ...)
        self.assertIn('select i1 %__stub_two, i8 1, i8 0', text)       # Foo(struct S *)
        self.assertIn('select i1 %__stub_two, ptr %0, ptr null', text)  # Qux(struct S *)
        # A variadic function cannot forward its arguments: it keeps no switch.
        self.assertNotIn('@Many.__stub_orig', text)

    def test_unhooked_static_functions_are_left_alone(self):
        text, _ = rewrite(True)
        self.assertNotIn('Local.__stub_orig', text)


class CompareTest(unittest.TestCase):
    BASE = {'complete': True, 'frames': 100, 'polls': 90, 'hits': 0,
            'projection': ['a'] * 90, 'outcome': {'status': 'pass'}, 'review': {'gauge': 'x'}, 'fault': None}

    def run_(self, **changes):
        return {**self.BASE, **changes}

    def test_identical_run_is_not_shown(self):
        verdict = stubtest.compare(self.BASE, self.run_(hits=3))
        self.assertEqual(verdict['verdict'], 'not-shown')
        self.assertEqual(verdict['changed'], [])

    def test_projection_change_is_shown_with_first_poll(self):
        projection = ['a'] * 40 + ['b'] * 50
        verdict = stubtest.compare(self.BASE, self.run_(hits=1, projection=projection))
        self.assertEqual(verdict['verdict'], 'shown')
        self.assertIn('projection@40', verdict['changed'])

    def test_outcome_change_is_shown(self):
        verdict = stubtest.compare(self.BASE, self.run_(hits=1, outcome={'status': 'outcome-failed', 'tick': 89,
                                                                        'field': 'life'}))
        self.assertEqual(verdict['verdict'], 'shown')
        self.assertIn('outcome:life@89', verdict['changed'])

    def test_incomplete_run_without_an_earlier_change_is_a_stall(self):
        verdict = stubtest.compare(self.BASE, self.run_(hits=1, complete=False, polls=30, frames=31,
                                                        projection=['a'] * 30, fault='[fatal] x'))
        self.assertEqual(verdict['verdict'], 'stall')
        self.assertTrue(verdict['stopChanged'])

    def test_change_before_a_stall_is_shown(self):
        verdict = stubtest.compare(self.BASE, self.run_(hits=1, complete=False, polls=30,
                                                        projection=['a'] * 20 + ['c'] * 10))
        self.assertEqual(verdict['verdict'], 'shown')
        self.assertTrue(verdict['stopChanged'])

    def test_early_stop_at_divergence_is_shown_with_its_kind(self):
        # A stubbed run stops at its first differing poll (STUBTEST_BASELINE).
        verdict = stubtest.compare(self.BASE, self.run_(hits=2, complete=False, polls=41,
                                                        projection=['a'] * 40 + ['z'],
                                                        diverged={'poll': 40, 'kind': 'scene', 'frameShift': None}))
        self.assertEqual(verdict['verdict'], 'shown')
        self.assertEqual(verdict['kind'], 'scene')
        self.assertEqual(verdict['changed'][0], 'projection@40')

    def test_unentered_stub_is_reported(self):
        verdict = stubtest.compare(self.BASE, self.run_(hits=0))
        self.assertEqual(verdict['verdict'], 'not-entered')

    def test_combine_prefers_shown_then_stall(self):
        self.assertEqual(stubtest.combine(['not-shown', 'stall']), 'stall')
        self.assertEqual(stubtest.combine(['stall', 'shown']), 'shown')
        self.assertEqual(stubtest.combine(['not-shown', 'not-shown']), 'not-shown')
        self.assertEqual(stubtest.combine(['not-entered', 'not-entered']), 'not-entered')


class ProposalTest(unittest.TestCase):
    def test_proposal_withholds_measured_not_shown_only(self):
        def row(recipe, function, verdict, kind=''):
            return {'recipe': recipe, 'function': function, 'verdict': verdict, 'kind': kind, 'changed': '',
                    'reviewer': 'withheld'}
        rows = {(r['recipe'], r['function']): r for r in [
            row('auto/a', 'F', 'not-shown'), row('auto/a', 'G', 'shown', 'state'),
            row('auto/a', 'H', 'shown', 'timing'), row('staged/162E', 'K', 'stall'),
            row('staged/162E', 'L', 'not-shown'), row('auto/b', 'M', 'not-entered')]}
        proposal = stubtest.proposal(rows)
        self.assertEqual(proposal['a'], ['F'])
        self.assertEqual(proposal['staged/162E'], ['L'])
        self.assertEqual(proposal['_stallOrDesync'], {'a': ['H'], 'staged/162E': ['K']})
        self.assertEqual(proposal['_notEntered'], {'b': ['M']})
        self.assertIn('Shown only by stall or desync (policy choice) (2)', stubtest.summary(rows))


class ConformanceTest(unittest.TestCase):
    """A projection-only `not-shown` in a `*V1` recipe is settled by the stubbed observer."""
    BASE = {'complete': True, 'frames': 10, 'polls': 9, 'hits': 0, 'projection': ['a'] * 9, 'wall': 1}

    def pair(self, observed, returns=False):
        from unittest.mock import patch
        runs = []

        def observe(recipe, stub=None, timeout=None):
            runs.append(stub)
            return 'pass' if stub is None else observed.get(stub[1], 'pass')
        with patch.object(stubtest, 'replay', side_effect=lambda r, stub=None, timeout=None:
                          {**self.BASE, 'hits': 0 if stub is None else 2}), \
                patch.object(stubtest, 'address_of', return_value=0x08000100), \
                patch.object(stubtest, 'returns_value', return_value=returns), \
                patch.object(stubtest, 'observer_of', return_value='tether-ring'), \
                patch.object(stubtest, 'observe', side_effect=observe):
            return stubtest.test_pair('auto/x', 'F'), runs

    def test_observer_failure_is_shown(self):
        result, runs = self.pair({1: 'failed: AssertionError: ring latch'})
        self.assertEqual(result['verdict'], 'shown')
        self.assertTrue(result['changed'][0].startswith('conformance:tether-ring'))
        self.assertEqual(runs, [None, (0x08000100, 1)])

    def test_observer_pass_stays_not_shown_and_tries_both_variants(self):
        result, runs = self.pair({}, returns=True)
        self.assertEqual(result['verdict'], 'not-shown')
        self.assertEqual(runs, [None, (0x08000100, 1), (0x08000100, 2)])

    def test_observer_timeout_or_fault_is_a_stall(self):
        self.assertEqual(self.pair({1: 'timeout'})[0]['verdict'], 'stall')
        self.assertEqual(self.pair({1: 'failed: Port movie ended early'})[0]['verdict'], 'stall')


class BaselineKeyTest(unittest.TestCase):
    """A cached unstubbed baseline is reused only for the same recipe and the same replay code."""

    def key(self, recipe, code):
        from unittest.mock import patch
        with patch.object(stubtest, 'recipe_table', return_value={'r': recipe}), \
                patch.object(stubtest, 'code_digest', return_value=code):
            return stubtest.recipe_digest('r')

    def test_key_changes_with_the_recipe_and_the_replay_code(self):
        base = self.key({'keyRuns': [[0, 10]], 'outcome': {'samples': [{'tick': 5}]}}, 'code-a')
        self.assertEqual(base, self.key({'outcome': {'samples': [{'tick': 5}]}, 'keyRuns': [[0, 10]]}, 'code-a'))
        self.assertNotEqual(base, self.key({'keyRuns': [[0, 10]], 'outcome': {'samples': [{'tick': 6}]}}, 'code-a'))
        self.assertNotEqual(base, self.key({'keyRuns': [[0, 10]], 'outcome': {'samples': [{'tick': 5}]}}, 'code-b'))

    def test_code_digest_covers_the_observers(self):
        names = {p.name for p in stubtest.ROOT.glob(stubtest.REPLAY_CODE)}
        self.assertTrue({'scene_observers.mjs', 'stubtest.mjs', 'projection.mjs'} <= names)


class PairsTest(unittest.TestCase):
    def test_sole_pairs_from_ledger_and_summary(self):
        ledger = ('address\tfunction\tport_recipes\trom_agreement_kind\n'
                  '08000100\tA\tauto/x,auto/y\tplay\n'
                  '08000200\tB\tauto/x\tplay\n'
                  '08000300\tC\tauto/x\tnone\n'
                  '08000400\tD\tauto/y,auto/z\tplay\n')
        credited = {'auto/x', 'auto/z'}
        pairs = stubtest.sole_pairs(ledger, credited)
        self.assertEqual(pairs, [('auto/x', 'A'), ('auto/x', 'B'), ('auto/z', 'D')])

    def test_recipe_keys_resolve(self):
        known = {'auto/b40', 'staged/162E', 'auto/bank0000-continue'}
        self.assertEqual(stubtest.resolve('b40', known), 'auto/b40')
        self.assertEqual(stubtest.resolve('auto/b40', known), 'auto/b40')
        self.assertEqual(stubtest.resolve('162E', known), 'staged/162E')
        self.assertIsNone(stubtest.resolve('missing', known))


@unittest.skipUnless(os.environ.get('STUBTEST_CONTROLS') == '1' and stubtest.STUB_WASM.exists(),
                     'set STUBTEST_CONTROLS=1 after port/build_game.py --stub')
class ControlTest(unittest.TestCase):
    def test_item_value_is_shown(self):
        result = stubtest.test_pair('auto/reachability-item-shop-transactions', 'SceneItemValue_CalculateItem')
        self.assertEqual(result['verdict'], 'shown', json.dumps(result))

    def test_empty_callback_is_not_shown(self):
        result = stubtest.test_pair('auto/reachability-hresvelgr-collider-contact', 'Collider_IgnoreCallback')
        self.assertEqual(result['verdict'], 'not-shown', json.dumps(result))


if __name__ == '__main__':
    unittest.main()
