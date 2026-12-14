"""An agent-owned Studio session: pairing that survives reloads and restarts,
and an end-to-end run with no person and no visible tab.

The end-to-end test needs the prepared browser port (Play's Prepare the game),
Google Chrome and the mGBA harness. It is opt-in like the other emulator tests:
`python3 tools/test_all.py --emu` or BOKTAI3_EMU_TESTS=1. It writes its step
timings to build/studio/play/pair-timings.json.
"""
import json
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/studio"))

from play import bridge  # noqa: E402

PORT = 18760


class ResumeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "session.json"
        self.host = bridge.Bridge(PORT, self.path)
        self.addCleanup(self.host.close)
        self.tab = self.host.pair("agent")["key"]
        self.client = json.loads(self.path.read_text())["key"]

    def test_a_reloaded_tab_resumes_and_gets_the_waiting_command(self):
        from concurrent.futures import ThreadPoolExecutor
        self.host.suspend(self.tab)
        self.assertEqual(self.host.poll(self.tab), {"resume": True})
        self.assertEqual(self.host.status(self.client)["suspended"], True)
        with ThreadPoolExecutor(1) as pool:
            call = pool.submit(self.host.call, self.client, {"action": "view"})
            time.sleep(0.05)
            self.assertEqual(self.host.resume(self.tab), {"owner": "agent"})
            message = self.host.poll(self.tab)
            self.host.result(self.tab, message["id"], {"frame": 7})
            self.assertEqual(call.result(timeout=3), {"frame": 7})

    def test_a_command_in_flight_during_a_reload_fails_instead_of_hanging(self):
        from concurrent.futures import ThreadPoolExecutor
        with ThreadPoolExecutor(1) as pool:
            call = pool.submit(self.host.call, self.client, {"action": "edit"})
            self.host.poll(self.tab)
            self.host.suspend(self.tab)
            self.assertIn("reloaded", call.result(timeout=3)["error"])

    def test_a_call_to_a_closed_tab_reports_no_game_so_the_agent_can_open_one(self):
        from unittest import mock
        self.host.suspend(self.tab)
        with mock.patch.object(bridge, "RELOAD", .01):
            with self.assertRaisesRegex(bridge.BridgeError, "^No paired game"):
                self.host.call(self.client, {"action": "view"})
        self.host.release(self.client)
        self.assertFalse(self.path.exists())

    def test_an_unresumed_pairing_expires(self):
        self.host.suspend(self.tab)
        self.host.seen = time.monotonic() - bridge.LIFETIME - 1
        with self.assertRaisesRegex(bridge.BridgeError, "expired"):
            self.host.resume(self.tab)
        self.assertFalse(self.path.exists())

    def test_a_restarted_server_adopts_the_pairing(self):
        self.host.shutdown()
        again = bridge.Bridge(PORT, self.path)
        self.addCleanup(again.close)
        self.assertTrue(again.status(self.client)["suspended"])
        again.resume(self.tab)
        self.assertEqual(again.status(self.client)["owner"], "agent")
        self.assertEqual(bridge.Bridge(PORT + 1, self.path).client, None)  # another port starts unpaired

    def test_a_person_pairing_replaces_the_agent(self):
        self.host.pair("person")
        with self.assertRaises(bridge.BridgeError):
            self.host.resume(self.tab)
        with self.assertRaises(bridge.BridgeError):
            self.host.pair("root")


class SpriteLinkTests(unittest.TestCase):
    """An object's sprites come from literal hashes in its code; a struct offset
    with the same value as a sprite hash is not one (Vanargand_Init's +0x5A2)."""

    def test_offsets_added_to_a_dereferenced_pointer_are_not_sprites(self):
        from unittest import mock
        sys.path.insert(0, str(ROOT / "tools/assets"))
        import actors
        lines = {0x100: ["Boss_Init: @ 0x00000100",
                         "\tldr r2, _0000012C @ =0x000005A2", "\tadds r0, r6, r2", "_00000108:", "\tstrh r1, [r0]",
                         "\tldr r0, _00000130 @ =0x000005A3", "\tbl Script_GetKeywordValue"]}
        funcs = {a: {"name": "Boss_Init", "mode": "thumb", "lines": ls} for a, ls in lines.items()}
        with mock.patch.object(actors, "code", return_value=(funcs, {})), \
                mock.patch.object(actors, "sprite_hashes", return_value={0x5A2: "big", 0x5A3: "big"}):
            self.assertEqual(actors.offset_literals(0x100), {0x5A2})
            self.assertEqual([s["hash"] for s in actors.sprites_of([0x100])], ["05A3"])


def prepared():
    needed = [ROOT / "baserom.gba", ROOT / "build/port/game/game.wasm", ROOT / "build/port/agent/types.json",
              ROOT / "build/venv/bin/python"]
    missing = [str(p.relative_to(ROOT)) for p in needed if not p.exists()]
    sys.path.insert(0, str(ROOT / "tools/studio/play"))
    from agent_session import SessionError, chrome_path
    try:
        chrome_path()
    except SessionError:
        missing.append("Google Chrome")
    return missing


class MCP:
    """A real MCP stdio client of tools/studio/play/mcp_server.py."""

    def __init__(self, env):
        self.proc = subprocess.Popen([str(ROOT / "build/venv/bin/python"), str(ROOT / "tools/studio/play/mcp_server.py")],
                                     cwd=ROOT, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.n = 0
        self.rpc("initialize", {"protocolVersion": "2025-06-18", "capabilities": {},
                                "clientInfo": {"name": "pair-test", "version": "1"}})

    def rpc(self, method, params):
        self.n += 1
        self.proc.stdin.write(json.dumps({"jsonrpc": "2.0", "id": self.n, "method": method, "params": params}) + "\n")
        self.proc.stdin.flush()
        reply = json.loads(self.proc.stdout.readline())
        assert reply["id"] == self.n, reply
        return reply["result"]

    def tool(self, name, /, **arguments):
        result = self.rpc("tools/call", {"name": name, "arguments": arguments})
        text = result["content"][0]["text"]
        if result.get("isError"):
            raise AssertionError(f"{name}: {text}")
        images = [b for b in result["content"][1:] if b["type"] == "image"]
        return json.loads(text), images

    def close(self):
        self.proc.stdin.close()
        self.proc.stdout.close()
        self.proc.wait(30)


@unittest.skipUnless(os.environ.get("BOKTAI3_EMU_TESTS") == "1", "set BOKTAI3_EMU_TESTS=1 (tools/test_all.py --emu)")
class AgentSessionTest(unittest.TestCase):
    def test_edit_a_room_with_no_person(self):
        missing = prepared()
        if missing:
            self.skipTest("needs " + ", ".join(missing) + " (Play and edit → Prepare the game)")
        with socket.socket() as s:
            if s.connect_ex(("127.0.0.1", PORT)) == 0:
                self.skipTest(f"port {PORT} is in use")
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        env = dict(os.environ, STUDIO_PORT=str(PORT), STUDIO_SESSION=str(Path(temp.name) / "session.json"),
                   STUDIO_WINDOW_HEADLESS="1")
        env.pop("STUDIO_KEEP_BROWSER", None)
        timings = {}

        def step(label, name, /, **arguments):
            t = time.monotonic()
            result = mcp.tool(name, **arguments)
            timings[label] = round(time.monotonic() - t, 2)
            return result

        mcp = MCP(env)
        try:
            # 1. A first tool call with nothing running starts Studio and a paired headless tab.
            started, _ = step("start (Studio, headless Chrome, game, pairing)", "studio_session",
                              action="start", save="0070.sav")
            self.assertTrue(started["ready"], started)
            self.assertEqual(started["browser"], "headless")
            status, _ = mcp.tool("studio_session", action="status")
            self.assertEqual((status["paired"], status["owner"]), (True, "agent"))
            before, shots = step("view", "studio_view")
            self.assertEqual(before["scene"], 6165)
            self.assertEqual((before["x"], before["z"], before["life"]), (1280, 1280, 460))
            self.assertEqual(len(shots), 1)

            # A reload of the tab keeps the pairing (the next call waits for the page to resume).
            from agent_session import Session
            browser = Session(PORT)
            ws, url = browser.page(browser.devtools(False), False)
            t = time.monotonic()
            try:
                browser.navigate(ws, url)
                browser.wait_ready(ws)
            finally:
                ws.s.close()
            timings["reload the tab"] = round(time.monotonic() - t, 2)
            again, _ = step("view after the reload", "studio_view", image=False)
            self.assertEqual(again["scene"], 6165)

            # 2. Load the room: its construction scripts, then the one that places the player at entrance 47.
            room, _ = step("read the room", "studio_room", search="entrance")
            self.assertEqual(room["scene"], 6165)
            script, _ = step("read script 6161", "studio_script", id=6161)
            find = "x: 1280, z: 1280, facing: 0, entrance: 47"
            self.assertEqual(script["source"].count(find), 1)
            edit = dict(id=6161, find=find, replace="x: 880, z: 1440, facing: 0, entrance: 47", when="entrance")
            preview, _ = step("preview the edit", "studio_apply_script", preview=True, **edit)
            self.assertTrue(preview["preview"])

            # 3. Apply it and see it live: the room replays and the boss reaches the new spot.
            applied, _ = step("apply and replay the entrance", "studio_apply_script", **edit)
            self.assertEqual(applied["changedIds"], [6161])
            undo = applied["undo"]["id"]
            after, shot_after = step("view the result", "studio_view")
            self.assertEqual(after["z"], 1440)
            self.assertLess(after["life"], 460)  # in reach of Vanargand now
            self.assertNotEqual(shots[0]["data"], shot_after[0]["data"])

            # 4. Save: keep the frame and export the patch.
            kept, _ = step("keep the frame", "studio_history", action="mark", name="edited entrance")
            self.assertEqual(kept["bookmark"]["name"], "edited entrance")
            patch, _ = step("export IPS", "studio_export_ips")
            self.assertTrue((ROOT / patch["directory"]).is_dir())

            # 5. The same take with the same patch on the cartridge in mGBA.
            compared, _ = step("compare with mGBA", "studio_compare")
            self.assertEqual((compared["different"], compared["pixelsDifferent"]), (0, 0), compared.get("first"))
            self.assertEqual(compared["patch"], patch["sha256"])

            # 6. Play on, rewind, then undo the edit.
            played, _ = step("play 120 frames", "studio_play", action="step", fast=True, steps=[{"frames": 120}])
            rewound, _ = step("rewind 60 frames", "studio_history", action="rewind", frames=60)
            self.assertLess(rewound["frame"], played["frame"])
            restored, _ = step("undo (restore the automatic frame)", "studio_history", action="restore", id=undo)
            self.assertEqual((restored["x"], restored["z"], restored["life"]), (1280, 1280, 460))
            edits, _ = step("check the edits", "studio_scripts")
            self.assertEqual(edits["edits"], [])

            # 7. Hand the game to a person: the take replays in a window (kept off screen here).
            step("walk right 30 frames", "studio_play", action="step", fast=True,
                 steps=[{"keys": "Right", "frames": 30}])
            here, _ = mcp.tool("studio_view", image=False)
            shown, _ = step("show in a window (replay the take there)", "studio_session", action="show")
            self.assertTrue(shown["paired"])
            there, _ = mcp.tool("studio_view", image=False)
            self.assertEqual((there["scene"], there["x"], there["z"]), (here["scene"], here["x"], here["z"]))
        finally:
            try:
                stopped, _ = mcp.tool("studio_session", action="stop")
                timings["stopped"] = stopped["closed"]
            finally:
                mcp.close()
            out = ROOT / "build/studio/play/pair-timings.json"
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_text(json.dumps(timings, indent=1) + "\n")
            print("\n".join(f"  {k}: {v}" for k, v in timings.items()), file=sys.stderr)


if __name__ == "__main__":
    unittest.main()
