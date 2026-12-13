"""Exercise actual pipe leasing and process boundaries without a ROM or toolchain."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.scope import fast, prefix_pool


# Behave like the compiler's pipe protocol. Include the real PID so a hit
# cannot be confused with parsing the prefix a second time.
COMPILER = r'''#!/usr/bin/env python3
import os, sys
from pathlib import Path
prefix = Path(sys.argv[-1]).read_text().rstrip("\x01")
Path(sys.argv[-2]).write_text(str(os.getpid()) + ":" + prefix)
request, response = map(int, os.environ["AGBCC_SERVER"].split(":"))
for line in os.fdopen(request):
    src, out, *flags = line.split()
    text = Path(src).read_text()
    if text == "error":
        print("rejected", file=sys.stderr)
        os.write(response, b"1\n")
    elif text == "crash":
        sys.exit(1)
    else:
        Path(out).write_text(text + ",".join(flags))
        os.write(response, b"0\n")
'''


@unittest.skipUnless(prefix_pool.AVAILABLE, "requires Unix descriptor passing")
class CompilerPool(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.compiler = self.root / "compiler"
        self.compiler.write_text(COMPILER)
        self.compiler.chmod(0o700)
        with patch.dict(os.environ, PATH=str(Path(sys.executable).parent) + os.pathsep + os.environ["PATH"]):
            self.pool, self.pid = prefix_pool.start(str(self.compiler), self.root, limit=2)
        self.addCleanup(self.cleanup)
        self.events = []

    def cleanup(self):
        self.pool.close()
        pid, status = os.waitpid(self.pid, 0)
        self.assertEqual((pid, status), (self.pid, 0))
        self.assertFalse(list(self.root.glob("srv-*")))

    def take(self, prefix="a", flags=("-O2",)):
        return prefix_pool.acquire(self.pool, self.root, flags, prefix, self.events.append)

    def request(self, text, prefix="a", flags=("-O2",), knobs=None):
        client = self.take(prefix, flags)
        if not client:
            return None
        try:
            return client.compile(text, knobs)
        finally:
            client.close()

    def test_exclusive_then_share_and_change_flags(self):
        first = self.take()
        self.assertIsNone(self.take())
        result = first.compile("1", {"AGBCC_NOPRE": "1"})
        self.assertTrue(result.endswith(":a1AGBCC_NOPRE=1"))
        pid = result.split(":")[0]
        first.close()
        self.assertEqual(self.request("2"), pid + ":a2")
        self.assertEqual(self.events, ["prefix", "prefix_hit"])
        self.assertNotEqual(self.request("2", flags=("-g",)), pid + ":a2")
        self.assertTrue(self.request("3", prefix="b").endswith(":b3"))
        self.assertNotEqual(self.request("2"), pid + ":a2")  # least recent was evicted

    def test_rebuilt_compiler_with_same_mtime_invalidates_parser(self):
        before = self.request("first")
        stamp = self.compiler.stat().st_mtime_ns
        replacement = self.root / "replacement"
        replacement.write_text(COMPILER.replace(' + ":" + ', ' + "|" + '))
        replacement.chmod(0o700)
        os.utime(replacement, ns=(stamp, stamp))
        replacement.replace(self.compiler)
        after = self.request("second")
        self.assertTrue(before.endswith(":afirst"))
        self.assertTrue(after.endswith("|asecond"))
        self.assertEqual(self.events, ["prefix", "prefix"])

    def test_rejection_crash_and_lost_connection_never_leave_a_stale_reply(self):
        self.assertIsNone(self.request("error"))
        with self.assertRaises(RuntimeError):
            self.request("crash")
        lost = self.take()
        self.assertTrue(lost.compile("lost").endswith(":alost"))
        # Simulate a command that exited without confirming a clean return.
        fast.CompilerPipe.close(lost)
        lost.channel.close()
        self.assertTrue(self.request("current").endswith(":acurrent"))
        self.assertEqual(self.events, ["prefix"] * 4)

    def test_one_request_at_a_time_and_cancel_with_reply_pending(self):
        first = self.take()
        try:
            first.submit("one")
            with self.assertRaises(RuntimeError):
                first.submit("two")
            self.assertTrue(first.receive().endswith(":aone"))
            with self.assertRaises(RuntimeError):
                first.receive()
            first.submit("abandoned")
        finally:
            first.close()
        self.assertTrue(self.request("after").endswith(":aafter"))
        self.assertEqual(self.events, ["prefix", "prefix"])

    def test_concurrent_borrowers_never_mix_results(self):
        def task(i):
            prefix = chr(97 + i % 4)
            result = self.request(str(i), prefix)
            if result:  # other callers fall back to private servers
                self.assertTrue(result.endswith(":" + prefix + str(i)))
            return result
        with ThreadPoolExecutor(4) as workers:
            self.assertTrue(any(list(workers.map(task, range(16)))))
