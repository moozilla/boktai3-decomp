"""C hot reload (port/hot_build.py, port/web/hot-swap.mjs, tools/studio/play/hotc.py).

The layout tests run everywhere. The end-to-end test drives a real MCP stdio
session with no person: it opens a game, changes a constant in the player's
movement code, sees the player walk faster in the same session, undoes it and
sees the old speed again. It needs the prepared browser port and Chrome, and is
opt-in like the other emulator tests (`python3 tools/test_all.py --emu` or
BOKTAI3_EMU_TESTS=1). Timings go to build/studio/play/hotreload-timings.json
(one entry per run).
"""
import json
import os
from pathlib import Path
import random
import socket
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "port/core"))
sys.path.insert(0, str(ROOT / "tests/tools"))

import wasm_layout  # noqa: E402

MAP = """    Addr      Off     Size Out     In      Symbol
       -     d1ab   4f80b4 CODE
       -     d1c0       83         a.o:(Foo)
  41bfb0   52120e     da80 .data
  41bfb0   52120e        8         a.o:(.data.x)
  41bfb0   52120e        8                 x
  429a30   50525f   fe254c .bss
  429a30        0       20         b.o:(.bss.y)
  429a30        0       20                 y
"""


class LayoutTests(unittest.TestCase):
    def test_data_symbols_keep_addresses_sizes_and_names_but_not_code(self):
        self.assertEqual(wasm_layout.data_symbols(MAP),
                         [[0x41bfb0, 0xda80, ".data"], [0x41bfb0, 8, "x"],
                          [0x429a30, 0xfe254c, ".bss"], [0x429a30, 0x20, "y"]])

    def test_a_new_static_that_shifts_bss_is_reported(self):
        old = wasm_layout.data_symbols(MAP)
        new = wasm_layout.data_symbols(MAP.replace("                 y", "                 counter"))
        self.assertEqual(wasm_layout.layout_differences(old, old), [])
        self.assertIn("counter", wasm_layout.layout_differences(old, new)[0])

    def test_function_span_finds_one_definition(self):
        sys.path.insert(0, str(ROOT / "tools/studio"))
        from play.hotc import function_span
        text = "int a(void)\n{\n    return 1;\n}\nint b(int x)\n{\n    if (x) { return 2; }\n    return 3;\n}\n"
        start, end = function_span(text, "b")
        self.assertEqual(text[start:end], "int b(int x)\n{\n    if (x) { return 2; }\n    return 3;\n}")


@unittest.skipUnless(os.environ.get("BOKTAI3_EMU_TESTS") == "1", "set BOKTAI3_EMU_TESTS=1 (tools/test_all.py --emu)")
class HotReloadSessionTest(unittest.TestCase):
    PORT = 18770

    def test_change_the_walking_speed_in_a_running_game_and_undo_it(self):
        from test_studio_pair import MCP, prepared
        missing = prepared()
        if missing:
            self.skipTest("needs " + ", ".join(missing) + " (Play and edit → Prepare the game)")
        with socket.socket() as s:
            if s.connect_ex(("127.0.0.1", self.PORT)) == 0:
                self.skipTest(f"port {self.PORT} is in use")
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        env = dict(os.environ, STUDIO_PORT=str(self.PORT), STUDIO_SESSION=str(Path(temp.name) / "session.json"),
                   STUDIO_WINDOW_HEADLESS="1")
        env.pop("STUDIO_KEEP_BROWSER", None)
        # Any factor from 16 up gives the capped top speed, 16 against 12. A new one each
        # run makes the build real instead of a cache hit (HOTRELOAD_FACTOR fixes it).
        factor = int(os.environ.get("HOTRELOAD_FACTOR") or random.randrange(16, 99))
        timings = {"factor": factor}

        def step(label, name, /, **arguments):
            t = time.monotonic()
            result, _ = mcp.tool(name, **arguments)
            timings[label] = round(time.monotonic() - t, 3)
            return result

        def walk(label):
            before, _ = mcp.tool("studio_view", image=False)
            after = step(label, "studio_play", action="step", fast=True, steps=[{"keys": "Right", "frames": 30}])
            return after["x"] - before["x"], after

        mcp = MCP(env)
        try:
            started = step("start (Studio, headless Chrome, 0070.sav, pairing)", "studio_session",
                           action="start", save="0070.sav")
            self.assertTrue(started["ready"], started)
            view, _ = mcp.tool("studio_view", image=False)
            self.assertEqual((view["scene"], view["code"]), (6165, "base"))
            start = mcp.tool("studio_history", action="mark", name="start")[0]["bookmark"]["id"]

            # The original speed.
            original, _ = walk("walk right 30 frames (original C)")
            self.assertGreater(original, 0)
            mcp.tool("studio_history", action="restore", id=start)

            # Read the function and change one constant.
            read = step("read the C", "studio_c", name="Player_GetMovementSpeed")
            self.assertEqual(read["file"], "src/player/movement/Player_GetMovementSpeed.c")
            find = "movementLoadPercent) * 12, 100)"
            self.assertEqual(read["source"].count(find), 1)
            applied = step("apply the C edit (edit to running)", "studio_apply_c", name="Player_GetMovementSpeed",
                           find=find, replace=f"movementLoadPercent) * {factor}, 100)")
            timings["apply"] = applied["timings"]
            self.assertEqual(applied["frame"], view["frame"])  # the same instant
            self.assertFalse(applied["matchesRom"])  # a mod, and the tool says so
            self.assertNotEqual(applied["code"], "base")
            edited = applied["code"]
            here, _ = mcp.tool("studio_view", image=False)
            self.assertEqual((here["x"], here["z"], here["frame"]), (view["x"], view["z"], view["frame"]))

            # Faster in the same session, with the kept frames still there (no reload).
            faster, _ = walk("walk right 30 frames (edited C)")
            self.assertGreater(faster, original)
            marks = mcp.tool("studio_history", action="history")[0]["history"]["marks"]
            self.assertIn(start, [m["id"] for m in marks])

            # Undo at the current frame: the old code, from where the player stands.
            undone = step("undo the C edit (studio_revert_c)", "studio_revert_c")
            timings["undo"] = undone["timings"]
            self.assertEqual(undone["code"], "base")
            mcp.tool("studio_history", action="restore", id=start)
            again, _ = walk("walk right 30 frames (after undo)")
            self.assertEqual(again, original)

            # Rewind across a swap: restoring a frame kept under the edit brings its code back.
            redo = step("apply again (cached build)", "studio_apply_c", name="Player_GetMovementSpeed",
                        find=find, replace=f"movementLoadPercent) * {factor}, 100)")
            self.assertEqual(redo["code"], edited)
            timings["apply again"] = redo["timings"]
            exported = step("export the edit as a patch", "studio_export_c")
            self.assertEqual(exported["files"], [read["file"]])
            self.assertIn(f"* {factor}, 100)", exported["diff"])
            before_edit = redo["undo"]["id"]
            back = step("restore the frame before the edit", "studio_history", action="restore", id=before_edit)
            self.assertEqual(back["code"], "base")
            plain, _ = walk("walk right 30 frames (restored frame)")
            self.assertEqual(plain, original)
            timings["result"] = {"original": original, "edited": faster, "after undo": again}

            # Studio indexes the code base for its first 10-20 s (serve.py preload), and the
            # first edit above shares the CPU with it. HOTRELOAD_SETTLE=SECONDS measures a
            # second, uncached edit once that is over.
            settle = float(os.environ.get("HOTRELOAD_SETTLE") or 0)
            if settle:
                time.sleep(settle)
                mcp.tool("studio_history", action="restore", id=start)
                second = step("apply a second edit (settled Studio)", "studio_apply_c", name="Player_GetMovementSpeed",
                              find=find, replace=f"movementLoadPercent) * {factor + 100}, 100)")
                timings["second apply"] = second["timings"]
                faster_again, _ = walk("walk right 30 frames (second edit)")
                self.assertEqual(faster_again, faster)
                step("undo the second edit", "studio_revert_c")
        finally:
            try:
                mcp.tool("studio_session", action="stop")
            finally:
                mcp.close()
            out = ROOT / "build/studio/play/hotreload-timings.json"
            out.parent.mkdir(parents=True, exist_ok=True)
            runs = json.loads(out.read_text()) if out.is_file() else []
            runs.append({"when": time.strftime("%Y-%m-%d %H:%M:%S"), **timings})
            out.write_text(json.dumps(runs, indent=1) + "\n")
            print(json.dumps(timings, indent=1), file=sys.stderr)


if __name__ == "__main__":
    unittest.main()
