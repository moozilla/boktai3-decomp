"""One human-selected game tab and one outstanding command.

The tab long-polls Studio while paired. A separate secret for local tools is
only written to a private file in build/. Neither secret appears in a URL.
"""
import hmac
import json
import os
from pathlib import Path
import secrets
import threading
import time

SESSION = Path(__file__).resolve().parents[3] / "build/studio/play/session.json"
LIFETIME = 35
WAIT = 12
TIMEOUT = 35


class BridgeError(Exception):
    pass


def matches(expected, actual):
    return bool(expected and isinstance(actual, str) and actual.isascii() and hmac.compare_digest(expected, actual))


class Bridge:
    def __init__(self, port, path=SESSION):
        self.port = port
        self.path = path
        self.lock = threading.Condition()
        self.tab = self.client = self.pending = None
        self.seen = 0

    def _disconnect(self):
        if self.client:
            try:
                if json.loads(self.path.read_text()).get("key") == self.client:
                    self.path.unlink()
            except (FileNotFoundError, ValueError):
                pass
        self.tab = self.client = self.pending = None
        self.lock.notify_all()

    def _require(self, expected, key):
        if not matches(expected, key):
            raise BridgeError("No paired game in this tab")
        if time.monotonic() - self.seen > LIFETIME:
            self._disconnect()
            raise BridgeError("Pairing expired. Reconnect the game tab.")

    def pair(self):
        with self.lock:
            self._disconnect()
            self.path.parent.mkdir(parents=True, exist_ok=True)
            client = secrets.token_hex(32)
            tmp = self.path.with_suffix("." + secrets.token_hex(6))
            try:
                with os.fdopen(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
                    json.dump({"port": self.port, "key": client}, f)
                tmp.replace(self.path)
            finally:
                tmp.unlink(missing_ok=True)
            self.client = client
            self.tab = secrets.token_hex(32)
            self.seen = time.monotonic()
            return {"key": self.tab}

    def poll(self, key):
        with self.lock:
            self._require(self.tab, key)
            self.seen = time.monotonic()
            self.lock.wait_for(lambda: self.tab != key or (self.pending and not self.pending["sent"]), WAIT)
            self._require(self.tab, key)
            self.seen = time.monotonic()
            if not self.pending or self.pending["sent"]:
                return {}
            self.pending["sent"] = True
            return {"id": self.pending["id"], "command": self.pending["command"]}

    def result(self, key, request_id, response):
        with self.lock:
            self._require(self.tab, key)
            self.seen = time.monotonic()
            if not self.pending or request_id != self.pending["id"] or not self.pending["sent"]:
                raise BridgeError("Command expired")
            self.pending["result"] = response
            self.lock.notify_all()
            return {}

    def call(self, key, command):
        with self.lock:
            self._require(self.client, key)
            if self.pending:
                raise BridgeError("The previous command is still running")
            pending = self.pending = {"id": secrets.token_hex(12), "command": command, "sent": False}
            self.lock.notify_all()
            try:
                self.lock.wait_for(lambda: "result" in pending or self.pending is not pending, TIMEOUT)
                if self.pending is not pending:
                    raise BridgeError("The player disconnected")
                if "result" not in pending:
                    raise BridgeError("Timed out. Check the game before retrying a change.")
                return pending["result"]
            finally:
                if self.pending is pending:
                    self.pending = None

    def leave(self, key):
        with self.lock:
            self._require(self.tab, key)
            self._disconnect()
            return {}

    def close(self):
        with self.lock:
            self._disconnect()


def route(h, local_page):
    op = h.path.rsplit("/", 1)[-1]
    if op == "call":
        # The CLI sends a secret, never browser cookies. No cross-origin
        # access, local-page token or arbitrary HTTP method is accepted.
        if (h.headers.get("Host") != f"127.0.0.1:{h.server.server_port}"
                or h.headers.get("Origin") or h.headers.get_content_type() != "application/json"):
            return h.send(403, {"error": "Use Studio's local client"})
    elif not local_page(h):
        return h.send(403, {"error": "Open Studio on this computer first"})
    try:
        n = int(h.headers.get("Content-Length", 0))
        if not 0 < n <= (1024 * 1024 if op == "result" else 260000):
            return h.send(413, {"error": "Invalid message length"})
        body = json.loads(h.rfile.read(n))
        if not isinstance(body, dict):
            raise ValueError("Expected a JSON object")
        key = body.get("key")
        b = h.server.play_bridge
        if op == "pair":
            response = b.pair()
        elif op == "poll":
            response = b.poll(key)
        elif op == "result":
            response = b.result(key, body["id"], body["result"])
        elif op == "leave":
            response = b.leave(key)
        elif op == "call":
            response = b.call(key, body["command"])
        else:
            return h.send(404, {"error": "Unknown agent request"})
        h.send(200, response)
    except BridgeError as error:
        h.send(409, {"error": str(error)})
    except (ValueError, KeyError, TypeError):
        h.send(400, {"error": "Invalid agent request"})
