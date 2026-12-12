"""The pairing handoff and the actual MCP stdio boundary, with no browser or private saves needed."""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/studio"))
sys.path.insert(0, str(ROOT / "tools"))
from play import bridge, local_page, mcp_server, projects


class LibraryTests(unittest.TestCase):
    def setUp(self):
        self.example = dict(version=1, title="The relay", scripts=[{"id": 2, "source": "proc 2 {}"}],
                            steps=[dict(frames=20)], stepsFrom="power-on", ready=1,
                            chapters=[dict(at=7, name="The fork"), dict(at=20, name="The finish")])

    def test_only_named_local_project_files(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            shelf = root / "shelf"
            shelf.mkdir()
            body = json.dumps(self.example)
            (shelf / "ready-1.json").write_text(body)
            (root / "other.json").write_text(body)
            (shelf / "alias.json").symlink_to(root / "other.json")
            (shelf / "oversize.json").write_text(body + " " * (1024*1024))
            (shelf / "bad.json").write_bytes(b"\xff")
            (shelf / "unrelated.json").write_text('{"title":"hidden","version":1}')
            with mock.patch.object(projects, "LIBRARY", shelf):
                self.assertEqual(list(projects.library()), [dict(key="ready-1", title="The relay",
                                                                  chapters=self.example["chapters"])])
                for invalid in ("../other", "alias", "ready-1.json", None, "", "bad", "oversize"):
                    self.assertIsNone(projects.local_project(invalid))
                self.assertEqual(projects.local_project("ready-1"), self.example)

    def test_timer_recordings_always_have_a_complete_prefix(self):
        value = dict(self.example, steps=[dict(frames=20, solar=232)], timing="cartridge")
        self.assertEqual(projects.playback(value)["timing"], "cartridge")
        for bad in (dict(value, timing=True), dict(value, steps=[]), dict(value, stepsFrom="ready"),
                    dict(value, steps=[dict(frames=20)])):
            with self.assertRaises(ValueError):
                projects.playback(bad)

    def test_solar_steps_use_raw_sensor_values(self):
        for level in (0, 232, 255):
            steps = [dict(frames=20, solar=level)]
            self.assertEqual(projects.playback(dict(self.example, steps=steps))["steps"], steps)
        for level in (False, 1.5, -1, 256, "232", None):
            with self.assertRaisesRegex(ValueError, "solar"):
                projects.playback(dict(self.example, steps=[dict(frames=20, solar=level)]))

    def test_chapters_are_input_reads_after_arrival(self):
        valid = self.example["chapters"]
        self.assertEqual(projects.playback(self.example)["chapters"], valid)
        for chapters in ([], valid[::-1], valid*2, [dict(at=1, name="x")], [dict(at=21, name="x")],
                         [dict(at=3, name="")], [dict(at=4, name="x", command="pause")]):
            with self.assertRaises(ValueError):
                projects.playback(dict(self.example, chapters=chapters))
        with self.assertRaises(ValueError):
            projects.playback(dict(self.example, steps=[]))


class PairingTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / "play" / "session.json"
        self.host = bridge.Bridge(10989, self.path)
        self.addCleanup(self.host.close)
        self.tab = self.host.pair()["key"]
        self.file = json.loads(self.path.read_text())
        self.client = self.file["key"]

    def test_capabilities_are_distinct_private_and_revocable(self):
        self.assertEqual(self.file["port"], 10989)
        self.assertNotEqual(self.tab, self.client)
        self.assertEqual(stat.S_IMODE(self.path.stat().st_mode), 0o600)
        with self.assertRaises(bridge.BridgeError):
            self.host.call(self.tab, {})
        with self.assertRaises(bridge.BridgeError):
            self.host.poll(self.client)
        self.host.leave(self.tab)
        self.assertFalse(self.path.exists())
        with self.assertRaises(bridge.BridgeError):
            self.host.call(self.client, {})

    def test_waiter_receives_one_reply_and_refuses_a_stale_acknowledgement(self):
        with ThreadPoolExecutor(2) as pool:
            poll = pool.submit(self.host.poll, self.tab)
            call = pool.submit(self.host.call, self.client, {"action": "view"})
            try:
                message = poll.result(timeout=3)
                self.assertEqual(message["command"], {"action": "view"})
                with self.assertRaises(bridge.BridgeError):
                    self.host.call(self.client, {"action": "move"})
                with self.assertRaises(bridge.BridgeError):
                    self.host.result(self.tab, "different", {"value": 1})
                self.host.result(self.tab, message["id"], {"value": 42})
                self.assertEqual(call.result(timeout=3), {"value": 42})
                with self.assertRaises(bridge.BridgeError):
                    self.host.result(self.tab, message["id"], {"value": 0})
            finally:
                self.host.close()

    def test_replacement_tab_cannot_receive_previous_tabs_action(self):
        with ThreadPoolExecutor(1) as pool:
            call = pool.submit(self.host.call, self.client, {"action": "mark"})
            self.assertEqual(self.host.poll(self.tab)["command"]["action"], "mark")
            self.host.pair()
            with self.assertRaises(bridge.BridgeError):
                call.result(timeout=3)
        with self.assertRaises(bridge.BridgeError):
            self.host.poll(self.tab)

    def test_timeouts_release_the_slot(self):
        with mock.patch.object(bridge, "TIMEOUT", .01):
            with self.assertRaisesRegex(bridge.BridgeError, "Timed out"):
                self.host.call(self.client, {"action": "history"})
        self.assertIsNone(self.host.pending)
        self.host.seen = time.monotonic() - bridge.LIFETIME - 1
        with self.assertRaisesRegex(bridge.BridgeError, "expired"):
            self.host.poll(self.tab)
        self.assertFalse(self.path.exists())

    def test_pairing_only_from_a_local_studio_page(self):
        from email.message import Message
        h = mock.Mock()
        h.headers = Message()
        h.headers["Host"] = "localhost:19323"
        h.headers["Origin"] = "http://localhost:19323"
        h.headers["Content-Type"] = "application/json"
        h.server.server_port = 19323
        self.assertTrue(local_page(h))
        h.headers.replace_header("Origin", "http://example.invalid")
        self.assertFalse(local_page(h))
        h.headers.replace_header("Host", "example.invalid")
        self.assertFalse(local_page(h))


class ToolTests(unittest.TestCase):
    def test_stdio_negotiates_skips_notifications_and_lists_the_client_contract(self):
        def rpc(method, **extra):
            return json.dumps(dict(jsonrpc="2.0", method=method, **extra))

        lines = [rpc("initialize", id=0, params={"protocolVersion": "2024-11-05"}),
                 rpc("notifications/initialized"), "bad JSON", rpc("tools/list", id=9),
                 rpc("tools/call", id=10, params={"name": "studio_view", "arguments": {"action": "js"}})]
        response = subprocess.check_output([sys.executable, mcp_server.__file__],
                                          input="\n".join(lines) + "\n", text=True, timeout=10)
        hello, bad, tools, invalid = map(json.loads, response.splitlines())
        self.assertEqual(hello["result"]["protocolVersion"], "2024-11-05")
        self.assertEqual(bad["error"]["code"], -32700)
        self.assertEqual(tools["id"], 9)
        self.assertIn("studio_view", {t["name"] for t in tools["result"]["tools"]})
        self.assertTrue(invalid["result"]["isError"])

    def test_image_and_text_are_separate_blocks(self):
        with mock.patch.object(mcp_server, "command", return_value={"frame": 128, "image": "aQ=="}) as command:
            content = mcp_server.call_tool("studio_view", {"all": True})["content"]
            command.assert_called_once_with({"action": "view", "all": True})
            self.assertEqual(json.loads(content[0]["text"]), {"frame": 128})
            self.assertEqual(content[1], {"type": "image", "data": "aQ==", "mimeType": "image/png"})

    def test_read_only_directions(self):
        sample = {"scene": 6165, "directions": [{"number": 1, "from": {"x": 14, "y": 23}}]}
        with mock.patch.object(mcp_server, "command", return_value=sample) as command:
            content = mcp_server.call_tool("studio_direction", {"image": False})["content"]
            command.assert_called_once_with({"action": "direction", "image": False})
            self.assertEqual([json.loads(block["text"]) for block in content], [sample])

    def test_retry_requires_an_observed_take(self):
        with mock.patch.object(mcp_server, "command", return_value={"polls": 42}) as command:
            with self.assertRaises(ValueError):
                mcp_server.call_tool("studio_try_take", {"until": 12})
            command.assert_not_called()
            mcp_server.call_tool("studio_take", {"project": True})
            command.assert_called_once_with({"action": "take", "project": True})
            mcp_server.call_tool("studio_try_take", {"id": "current", "at": 12, "offset": 1})
            command.assert_called_with({"action": "try_take", "id": "current", "at": 12, "offset": 1})

    def test_cannot_override_action_or_inject_extra_parameters(self):
        with mock.patch.object(mcp_server, "command") as command:
            for name, args in (("studio_edit", {}), ("studio_view", {"action": "edit"}),
                               ("studio_direction", {"changes": []}),
                               ("studio_play", {"action": "js"}), ("execute", {})):
                with self.assertRaises(ValueError):
                    mcp_server.call_tool(name, args)
            command.assert_not_called()


if __name__ == "__main__":
    unittest.main()
