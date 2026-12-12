"""RAM sharing a Unicorn page with the modeled stack still receives its fixture."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import semcheck
import unicorn_runtime


class BlockedRuntime(unittest.TestCase):
    def test_unavailable_host_stops_before_native_engine_construction(self):
        with patch.object(unicorn_runtime, "unavailable_reason", return_value="unsupported host"), \
                patch.object(semcheck.unicorn, "Uc") as constructor:
            with self.assertRaisesRegex(RuntimeError, "unsupported host"):
                semcheck.Run(b"", 0, 2, {}, 1000, [0] * 4)
        constructor.assert_not_called()


_blocked = unicorn_runtime.unavailable_reason()


@unittest.skipIf(_blocked, _blocked)
class StackEdgePages(unittest.TestCase):
    def test_engine_flags_are_seeded_and_stack_stays_zero(self):
        # A Thumb function returning immediately with bx lr.
        rom = bytes.fromhex("7047").ljust(semcheck.PAGE, b"\0")
        start = semcheck.ROM_BASE

        def fixture(seed, page):
            return bytes([page // semcheck.PAGE % 256]) * semcheck.PAGE

        with patch.object(semcheck, "page_bytes", side_effect=fixture):
            run = semcheck.Run(rom, start, start + 2, {}, 1000, [0] * 4)
        self.assertEqual(run.status, "ok")
        for address in [0x030053F4, semcheck.STACK_LO - 1, semcheck.STACK_TOP]:
            self.assertEqual(run.uc.mem_read(address, 1), fixture(1000, address)[:1])
        self.assertEqual(run.uc.mem_read(semcheck.STACK_LO, 1), b"\0")
        self.assertEqual(run.uc.mem_read(semcheck.STACK_TOP - 1, 1), b"\0")
