"""A missing native cache-line query must stop before Unicorn maps a page."""
import ctypes
import os
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import unicorn_runtime as runtime


class Startup(unittest.TestCase):
    def setUp(self):
        env = patch.dict(os.environ, {"CODEX_SANDBOX": ""})
        env.start()
        self.addCleanup(env.stop)

    def darwin(self, machine="arm64"):
        for item in (patch.object(sys, "platform", "darwin"),
                     patch.object(os, "uname", return_value=SimpleNamespace(machine=machine), create=True)):
            item.start()
            self.addCleanup(item.stop)

    def test_seatbelt_blocks_without_probing(self):
        self.darwin()
        os.environ["CODEX_SANDBOX"] = "seatbelt"
        with patch.object(runtime, "_cache_line_size") as query:
            with self.assertRaisesRegex(RuntimeError, "seatbelt"):
                runtime.probe()
            query.assert_not_called()

    def test_other_architectures_need_no_query(self):
        self.darwin("x86_64")
        with patch.object(runtime, "_cache_line_size") as query:
            runtime.require_runtime()
            query.assert_not_called()

    def test_denial_zero_and_truncated_results_are_unavailable(self):
        self.darwin()
        # Match the native library's low-word check, even for an eight-byte result.
        for rc, size, line, ok in ((-1, 8, 128, False), (0, 8, 0, False), (0, 8, 1 << 32, False),
                                   (0, 2, 128, False), (0, 4, 128, True), (0, 8, 128, True)):
            with self.subTest(rc=rc, size=size, line=line):
                def query(name, buf, length, new, n):
                    self.assertEqual((name, new, n), (b"hw.cachelinesize", None, 0))
                    length = ctypes.cast(length, ctypes.POINTER(ctypes.c_size_t))
                    self.assertEqual(length[0], 8)
                    length[0] = size
                    ctypes.cast(buf, ctypes.POINTER(ctypes.c_uint64))[0] = line
                    return rc

                with patch.object(ctypes, "CDLL", return_value=SimpleNamespace(sysctlbyname=query)):
                    if ok:
                        runtime.require_runtime()
                    else:
                        with self.assertRaisesRegex(RuntimeError, "hw.cachelinesize"):
                            runtime.probe()

    def test_missing_sysctl_does_not_start_the_emulator(self):
        self.darwin()
        with patch.object(runtime, "_cache_line_size", side_effect=OSError("not available")):
            with self.assertRaisesRegex(RuntimeError, "hw.cachelinesize"):
                runtime.probe()
