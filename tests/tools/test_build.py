"""Compiler changes must invalidate cached objects, including environment overrides."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import build


class CompilerCacheTests(unittest.TestCase):
    def test_changed_compiler_rebuilds_unchanged_source(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for path in ('include/gba', 'tools', 'build', 'asm'):
                (root / path).mkdir(parents=True)
            (root / 'tools/build.py').write_text('fixture')
            (root / 'asm/macros.inc').write_text('@ fixture\n')
            src = root / 'candidate.c'
            src.write_text('int f(void) { return 1; }\n')
            normal, old = root / 'agbcc', root / 'old_agbcc'
            normal.write_bytes(b'compiler one')
            old.write_bytes(b'compiler two')
            obj = root / 'build/candidate.o'
            compilers = []

            def preprocess(name, depfile):
                Path(depfile).write_text('unit: ' + name + '\n')
                return src.read_text()

            def compile_command(command, **kwargs):
                compilers.append(command[0])
                return subprocess.CompletedProcess(command, 0, 'f:\n bx lr\n', '')

            def assemble(command):
                obj.write_bytes(b'object')
                return ''

            with patch.object(build, 'ROOT', directory), \
                 patch.object(build, 'AGBCC', str(normal)), \
                 patch.object(build, 'preprocess', side_effect=preprocess), \
                 patch.object(build.subprocess, 'run', side_effect=compile_command), \
                 patch.object(build, 'sh', side_effect=assemble):
                build.build_c('candidate.c', 'build/candidate.o')
                build.build_c('candidate.c', 'build/candidate.o')
                self.assertEqual(compilers, [str(normal)])
                # Same source and flags; only the environment-selected compiler changes.
                with patch.object(build, 'AGBCC', str(old)):
                    build.build_c('candidate.c', 'build/candidate.o')
                self.assertEqual(compilers, [str(normal), str(old)])
                src.write_text('// COMPILER: old_agbcc\nint f(void) { return 1; }\n')
                build.build_c('candidate.c', 'build/candidate.o')
                self.assertEqual(compilers[-1], str(old))
                src.write_text('// COMPILER: typo\nint f(void) { return 1; }\n')
                with self.assertRaisesRegex(SystemExit, 'unknown compiler'):
                    build.build_c('candidate.c', 'build/candidate.o')
            build.compiler_identity.cache_clear()


    @unittest.skipUnless(Path(build.AGBCC).is_file() and shutil.which(build.AS[0]), 'needs make setup')
    def test_real_header_edit_removal_and_failed_rebuild(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for path in ('include', 'build', 'asm', 'src'):
                (root / path).mkdir()
            (root / 'asm/macros.inc').write_text('@ fixture\n')
            (root / 'src/read.c').write_text('#include "outer.h"\nint readField(void) { return VALUE; }\n')
            (root / 'include/outer.h').write_text('#include "field.h"\n')
            leaf = root / 'include/field.h'
            leaf.write_text('#define VALUE 7\n')
            target = root / 'build/read.o'

            def compile_one():
                build.build_c('src/read.c', 'build/read.o')
                return target.read_bytes()

            with patch.object(build, 'ROOT', directory), \
                 patch.object(build, 'preprocess', wraps=build.preprocess) as cpp:
                old = compile_one()
                (root / 'include/not-used.h').write_text('#define VALUE 2\n')
                self.assertEqual(compile_one(), old)
                self.assertEqual(cpp.call_count, 1)
                leaf.write_text('#define VALUE 23\n')
                self.assertNotEqual(compile_one(), old)
                self.assertEqual(cpp.call_count, 2)
                leaf.unlink()
                with patch.object(sys, 'stderr'), self.assertRaises(SystemExit):
                    compile_one()
                self.assertFalse(target.with_suffix('.o.hash').exists())
                leaf.write_text('#define VALUE 7\n')
                self.assertEqual(compile_one(), old)
                self.assertEqual(cpp.call_count, 4)


class CompilerInputTests(unittest.TestCase):
    def test_large_input_and_early_output_use_file_backed_stdin(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for path in ('include/gba', 'tools', 'build', 'asm'):
                (root / path).mkdir(parents=True)
            (root / 'tools/build.py').write_text('fixture')
            (root / 'asm/macros.inc').write_text('@ fixture\n')
            (root / 'candidate.c').write_text('int f(void) { return 1; }')
            compiler = root / 'agbcc'
            compiler.write_text(
                '#!' + sys.executable + '\n'
                'import os, stat, sys\n'
                'assert stat.S_ISREG(os.fstat(0).st_mode)\n'
                'sys.stdout.write(" " * 131072)\n'
                'sys.stdout.flush()\n'
                'assert sys.stdin.read() == "large input" * 65536\n'
                'sys.stdout.write("f:\\n bx lr\\n")\n')
            compiler.chmod(0o755)
            run = subprocess.run

            def bounded_run(command, **kwargs):
                return run(command, timeout=5, **kwargs)

            def assemble(command):
                (root / 'build/candidate.o').write_bytes(b'object')

            with patch.object(build, 'ROOT', directory), \
                 patch.object(build, 'AGBCC', str(compiler)), \
                 patch.object(build, 'preprocess', return_value='large input' * 65536), \
                 patch.object(build.subprocess, 'run', side_effect=bounded_run), \
                 patch.object(build, 'sh', side_effect=assemble):
                build.build_c('candidate.c', 'build/candidate.o')
            self.assertTrue((root / 'build/candidate.o.hash').exists())
            build.compiler_identity.cache_clear()


if __name__ == '__main__':
    unittest.main()
