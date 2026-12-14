"""One game tab and one outstanding command.

The tab long-polls Studio while paired. A separate secret for local tools is
only written to a private file in build/. Neither secret appears in a URL.

A pairing outlives a reload of its tab: the page suspends it on pagehide and
resumes it with the same tab key (kept in that tab's sessionStorage) once the
game is running again. Studio keeps both keys in a second private file, so a
restarted server accepts the same tab and client. A suspended pairing that
nobody resumes expires after LIFETIME seconds, like a silent one.
"""
import hmac
import json
import os
from pathlib import Path
import secrets
import threading
import time

# STUDIO_SESSION moves the client key file, so a test server never takes over a real pairing.
SESSION = Path(os.environ.get("STUDIO_SESSION") or Path(__file__).resolve().parents[3] / "build/studio/play/session.json")
LIFETIME = 35
WAIT = 12
TIMEOUT = 35
RELOAD = 10  # how long a call waits for a suspended tab to come back
OWNERS = ("person", "agent")


class BridgeError(Exception):
    pass


def matches(expected, actual):
    return bool(expected and isinstance(actual, str) and actual.isascii() and hmac.compare_digest(expected, actual))


def private_write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix("." + secrets.token_hex(6))
    try:
        with os.fdopen(os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600), "w") as f:
            json.dump(data, f)
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)


class Bridge:
    def __init__(self, port, path=SESSION):
        self.port = port
        self.path = path
        self.state = path.with_name("bridge.json")
        self.lock = threading.Condition()
        self.tab = self.client = self.pending = None
        self.owner = None
        self.suspended = False
        self.seen = 0
        self._restore()

    def _restore(self):
        """Adopt the pairing a previous server on this port left behind."""
        try:
            saved = json.loads(self.state.read_text())
            client = json.loads(self.path.read_text())
        except (FileNotFoundError, ValueError):
            return
        if (saved.get("port") == self.port == client.get("port") and saved.get("client") == client.get("key")
                and isinstance(saved.get("tab"), str) and saved.get("owner") in OWNERS):
            self.client, self.tab, self.owner = client["key"], saved["tab"], saved["owner"]
            # The tab has to come back (resume) within the usual lifetime.
            self.suspended = True
            self.seen = time.monotonic()

    def _disconnect(self):
        for path, field in ((self.path, "key"), (self.state, "client")):
            if self.client:
                try:
                    if json.loads(path.read_text()).get(field) == self.client:
                        path.unlink()
                except (FileNotFoundError, ValueError):
                    pass
        self.tab = self.client = self.pending = self.owner = None
        self.suspended = False
        self.lock.notify_all()

    def _require(self, expected, key):
        if not matches(expected, key):
            raise BridgeError("No paired game in this tab")
        if time.monotonic() - self.seen > LIFETIME:
            self._disconnect()
            raise BridgeError("Pairing expired. Reconnect the game tab.")

    def _abandon(self, reason):
        """Fail a command a vanished page had already received."""
        if self.pending and self.pending["sent"] and "result" not in self.pending:
            self.pending["result"] = {"error": reason}
            self.lock.notify_all()

    def pair(self, owner="person"):
        if owner not in OWNERS:
            raise BridgeError("Unknown pairing owner")
        with self.lock:
            self._disconnect()
            client = secrets.token_hex(32)
            tab = secrets.token_hex(32)
            private_write(self.path, {"port": self.port, "key": client})
            private_write(self.state, {"port": self.port, "client": client, "tab": tab, "owner": owner})
            self.client, self.tab, self.owner = client, tab, owner
            self.seen = time.monotonic()
            return {"key": self.tab}

    def poll(self, key):
        with self.lock:
            self._require(self.tab, key)
            if self.suspended:
                return {"resume": True}
            self.seen = time.monotonic()
            self.lock.wait_for(lambda: self.tab != key or self.suspended
                               or (self.pending and not self.pending["sent"]), WAIT)
            self._require(self.tab, key)
            self.seen = time.monotonic()
            if self.suspended:
                return {"resume": True}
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

    def suspend(self, key):
        """The page is unloading. Keep the pairing for a reload of the same tab."""
        with self.lock:
            self._require(self.tab, key)
            self.suspended = True
            self.seen = time.monotonic()
            self._abandon("The game tab reloaded during this command. Check the game before retrying a change.")
            self.lock.notify_all()
            return {}

    def resume(self, key):
        with self.lock:
            self._require(self.tab, key)
            self.suspended = False
            self.seen = time.monotonic()
            self._abandon("The game tab reconnected during this command. Check the game before retrying a change.")
            self.lock.notify_all()
            return {"owner": self.owner}

    def status(self, key):
        with self.lock:
            self._require(self.client, key)
            return {"paired": True, "owner": self.owner, "suspended": self.suspended,
                    "idle": round(time.monotonic() - self.seen, 1)}

    def call(self, key, command):
        with self.lock:
            self._require(self.client, key)
            if self.suspended:
                self.lock.wait_for(lambda: not self.suspended or self.client != key, RELOAD)
                self._require(self.client, key)
                if self.suspended:
                    raise BridgeError("No paired game: its tab closed, or is still reloading")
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

    def release(self, key):
        """The local client ends the pairing (studio_session stop)."""
        with self.lock:
            self._require(self.client, key)
            self._disconnect()
            return {}

    def close(self):
        with self.lock:
            self._disconnect()

    def shutdown(self):
        """Studio is stopping. Keep the keys so a restarted server can adopt the pairing.

        A waiting poll is left alone: it ends with the process, and the page
        resumes once a new server answers."""
        with self.lock:
            self._abandon("Studio stopped during this command. Check the game before retrying a change.")


def route(h, local_page):
    op = h.path.rsplit("/", 1)[-1]
    if op in ("call", "status", "release"):
        # The CLI sends a secret, never browser cookies. No cross-origin
        # access, local-page token or arbitrary HTTP method is accepted.
        if (h.headers.get("Host") != f"127.0.0.1:{h.server.server_port}"
                or h.headers.get("Origin") or h.headers.get_content_type() != "application/json"):
            return h.send(403, {"error": "Use Studio's local client"})
    elif not local_page(h):
        return h.send(403, {"error": "Open Studio on this computer first"})
    try:
        n = int(h.headers.get("Content-Length", 0))
        if not 0 < n <= 1024 * 1024:
            return h.send(413, {"error": "Invalid message length"})
        body = json.loads(h.rfile.read(n))
        if not isinstance(body, dict):
            raise ValueError("Expected a JSON object")
        key = body.get("key")
        b = h.server.play_bridge
        if op == "pair":
            response = b.pair(body.get("owner", "person"))
        elif op == "poll":
            response = b.poll(key)
        elif op == "result":
            response = b.result(key, body["id"], body["result"])
        elif op == "suspend":
            response = b.suspend(key)
        elif op == "resume":
            response = b.resume(key)
        elif op == "leave":
            response = b.leave(key)
        elif op == "call":
            response = b.call(key, body["command"])
        elif op == "status":
            response = b.status(key)
        elif op == "release":
            response = b.release(key)
        else:
            return h.send(404, {"error": "Unknown agent request"})
        h.send(200, response)
    except BridgeError as error:
        h.send(409, {"error": str(error)})
    except (ValueError, KeyError, TypeError):
        h.send(400, {"error": "Invalid agent request"})
