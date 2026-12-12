"""Prevent stale hits across header edits, shadowing and compiler overrides."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from header_cache import Headers


class HeaderKeys(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory(prefix="include path ")
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        for sub in ('src', 'include', 'include/nested'):
            (self.root / sub).mkdir()
        self.source = self.root / 'src/read.c'
        self.source.write_text('#include "root.h"\nint value = FROM_LEAF;\n')
        (self.root / 'include/root.h').write_text('#include "nested/leaf.h"\n')
        self.leaf = self.root / 'include/nested/leaf.h'
        self.leaf.write_text('#define FROM_LEAF 50\n')
        self.distinct = self.root / 'include/unused.h'
        self.distinct.write_text('/* outside the closure */\n')

    def key(self, forced=(), context=b'cc'):
        headers = Headers(self.root, ('.', 'include'), forced)
        return headers.key(headers.inputs(self.source, self.source.read_bytes()), context)

    def test_transitive_content_without_timestamps(self):
        first = self.key()
        self.assertTrue(first)
        self.distinct.write_text('/* change */\n')
        self.assertEqual(self.key(), first)
        original = self.leaf.stat()
        self.leaf.write_text('#define FROM_LEAF 51\n')
        os.utime(self.leaf, ns=(original.st_atime_ns, original.st_mtime_ns))
        self.assertNotEqual(self.key(), first)
        self.leaf.unlink()
        self.assertIsNone(self.key())

    def test_new_shadow_and_search_order(self):
        first = self.key()
        shadow = self.root / 'root.h'
        shadow.write_text('#define FROM_LEAF 52\n')
        root_key = self.key()
        self.assertNotEqual(root_key, first)
        near = self.source.parent / 'root.h'
        near.write_text('#define FROM_LEAF 53\n')
        near_key = self.key()
        self.assertNotIn(near_key, (None, first, root_key))
        shadow.unlink()
        self.assertEqual(self.key(), near_key)
        near.unlink()
        self.assertEqual(self.key(), first)

    def test_forced_headers_context_and_cycles(self):
        first = self.key((self.distinct,))
        self.distinct.write_text('#include "root.h"\n')
        self.leaf.write_text('#include "root.h"\n')
        self.assertNotEqual(self.key((self.distinct,)), first)
        self.assertTrue(self.key())
        self.assertNotEqual(self.key(), self.key(context=b'cc -DNONMATCHING'))

    def test_unusual_directives_bypass(self):
        for directive in ('#include <stdlib.h>', '#include NAME', '#include_next "root.h"',
                          '#/**/include "root.h"', '#inc\\\nlude MACRO', '%:include "root.h"',
                          '#if __has_include("root.h")', 'char *s = __TIMESTAMP__;'):
            with self.subTest(directive=directive):
                self.source.write_text(directive)
                self.assertIsNone(self.key())

    def test_compiler_is_authoritative(self):
        deps = self.root / 'test.d'
        cache = Headers(self.root, ('.', 'include'))
        inputs = cache.inputs(self.source, self.source.read_bytes())
        self.assertFalse(cache.verified(inputs, deps))
        for force in ([], ['-include', 'include/unused.h']):
            subprocess.run(['cc', '-E', '-nostdinc', '-Iinclude', '-iquote', '.', '-MD',
                            '-MF', str(deps), '-MT', 'unit', *force, str(self.source)],
                           cwd=self.root, stdout=subprocess.DEVNULL, check=True)
            self.assertEqual(cache.verified(inputs, deps), not force)
        for text in ('', 'unit:', 'missing: src/read.c', 'unit: src/read.c extra.h'):
            deps.write_text(text)
            self.assertFalse(cache.verified(inputs, deps))


if __name__ == '__main__':
    unittest.main()
