"""A game session the MCP server opens and pairs by itself.

Without a person: start Studio if nothing answers on its port, open Play and
edit in Chrome (headless by default) over the DevTools protocol, and pair that
tab through `window.studioGame.connect('agent')`. The page does the pairing
exactly as the Connect button does, so the bridge and its two private keys are
unchanged. A person can watch: `show` moves the session into a visible window
(the take is replayed there from its save, then that tab pairs), or start with
`visible`.

Why Chrome and not node: the port's Wasm runs under node (port/agent/session.mjs,
used by checkpoints.mjs), but the tool handlers live in the page: play.mjs and
its fifteen modules, the worker's rewind buffer, the script compiler round trip
and the mGBA comparison. A headless tab runs all of them unchanged.

Studio and the browser are separate processes. Studio outlives this MCP
server. A headless browser it started closes when it exits, unless
STUDIO_KEEP_BROWSER=1, in which case the next MCP server finds the same tab
(still paired) through the profile's DevToolsActivePort. Visible windows stay
open for the person. `stop` closes the browsers and a Studio this server started.
"""
import http.client
import json
import os
from pathlib import Path
import shutil
import signal
import subprocess
import sys
import time
import urllib.request

ROOT = Path(__file__).resolve().parents[3]
STATE = ROOT / "build/studio/play"
sys.path.insert(0, str(ROOT / "tools/showcase"))
from studio_tour import CHROME, WS  # noqa: E402

DEFAULT_PORT = 8642


class SessionError(ValueError):
    pass


def studio_port():
    return int(os.environ.get("STUDIO_PORT", DEFAULT_PORT))


def chrome_path():
    for candidate in (os.environ.get("STUDIO_CHROME"), CHROME, shutil.which("google-chrome"),
                      shutil.which("chromium"), shutil.which("chromium-browser")):
        if candidate and os.path.isfile(candidate):
            return candidate
    raise SessionError("No Chrome found. Install Google Chrome or set STUDIO_CHROME to a Chromium binary.")


def http_json(port, path, body=None, timeout=10):
    """GET (body None) or POST JSON to Studio as its own page would."""
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=timeout)
    try:
        host = f"127.0.0.1:{port}"
        if body is None:
            conn.request("GET", path)
        else:
            conn.request("POST", path, json.dumps(body),
                         {"Content-Type": "application/json", "Host": host, "Origin": "http://" + host})
        reply = conn.getresponse()
        return reply.status, json.loads(reply.read() or b"{}")
    finally:
        conn.close()


def catalog(port):
    try:
        status, body = http_json(port, "/api/play", timeout=30)
    except (OSError, ValueError, http.client.HTTPException):
        return None
    return body if status == 200 else None


class Session:
    def __init__(self, port=None):
        self.port = port or studio_port()
        self.origin = f"http://127.0.0.1:{self.port}"
        self.owned = {}  # processes this MCP server started: {"studio": Popen, "chrome": Popen}
        self.timings = {}

    # -- Studio -----------------------------------------------------------
    def ensure_studio(self):
        if catalog(self.port) is not None:
            return "running"
        log = STATE / f"serve-{self.port}.log"
        log.parent.mkdir(parents=True, exist_ok=True)
        with log.open("ab") as out:
            self.owned["studio"] = subprocess.Popen(
                [sys.executable, str(ROOT / "tools/studio/serve.py"), "--port", str(self.port),
                 "--link-port", str(self.port + 1)],
                cwd=ROOT, stdin=subprocess.DEVNULL, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)
        for _ in range(300):
            if self.owned["studio"].poll() is not None:
                raise SessionError(f"Studio exited at startup. See {log.relative_to(ROOT)}.")
            if catalog(self.port) is not None:
                return "started"
            time.sleep(0.1)
        raise SessionError("Studio did not answer within 30 s")

    def prepared(self, prepare):
        """None when the port is ready, otherwise a sentence about what is happening."""
        info = catalog(self.port) or {}
        if info.get("ready") and not info.get("build", {}).get("busy"):
            return None
        if not info.get("rom"):
            return "Place your own baserom.gba in the project root first."
        build = info.get("build", {})
        if build.get("busy"):
            return f"Preparing the game ({build.get('label', 'working')}). Ask again in a minute."
        if build.get("error") and not prepare:
            return build["error"] + " Call studio_session with action start and prepare true to retry."
        if not prepare:
            return ("The browser port is not built yet (about 4 minutes). "
                    "Call studio_session with action start and prepare true.")
        http_json(self.port, "/api/play/build", {})
        return "Started preparing the game (about 4 minutes). Ask again in a minute."

    # -- Chrome -----------------------------------------------------------
    def profile(self, visible):
        return STATE / ("agent-window" if visible else "agent-chrome") / str(self.port)

    def devtools(self, visible):
        """The DevTools port of a browser already running on this profile, or None."""
        try:
            port = int((self.profile(visible) / "DevToolsActivePort").read_text().split()[0])
            json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json/version", timeout=2))
            return port
        except (OSError, ValueError, IndexError):
            return None

    def ensure_browser(self, visible):
        port = self.devtools(visible)
        if port:
            return port
        profile = self.profile(visible)
        profile.mkdir(parents=True, exist_ok=True)
        (profile / "DevToolsActivePort").unlink(missing_ok=True)
        args = [chrome_path(), "--remote-debugging-port=0", f"--user-data-dir={profile}",
                "--no-first-run", "--no-default-browser-check", "--autoplay-policy=no-user-gesture-required",
                "--disable-background-timer-throttling", "--disable-renderer-backgrounding",
                "--disable-backgrounding-occluded-windows", "--window-size=1400,900"]
        # STUDIO_WINDOW_HEADLESS=1 keeps the "visible" window off screen (tests of show).
        if not visible or os.environ.get("STUDIO_WINDOW_HEADLESS") == "1":
            args += ["--headless=new", "--mute-audio"]
        proc = subprocess.Popen(args + ["about:blank"], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL, start_new_session=True)
        self.owned["window" if visible else "chrome"] = proc
        for _ in range(150):
            port = self.devtools(visible)
            if port:
                return port
            if proc.poll() is not None:
                raise SessionError("Chrome exited at startup")
            time.sleep(0.1)
        raise SessionError("Chrome did not open its DevTools port within 15 s")

    def page(self, devtools, visible):
        """A WebSocket to this browser's Play tab, making one if needed."""
        tabs = json.load(urllib.request.urlopen(f"http://127.0.0.1:{devtools}/json/list", timeout=5))
        pages = [t for t in tabs if t.get("type") == "page"]
        tab = next((t for t in pages if t.get("url", "").startswith(self.origin + "/play")), None)
        tab = tab or (pages[0] if pages else None)
        if tab is None:
            req = urllib.request.Request(f"http://127.0.0.1:{devtools}/json/new?about:blank", method="PUT")
            tab = json.load(urllib.request.urlopen(req, timeout=5))
        ws = WS(tab["webSocketDebuggerUrl"])
        ws.s.settimeout(120)
        if not visible:
            ws.call("Emulation.setDeviceMetricsOverride", width=1400, height=900, deviceScaleFactor=1, mobile=False)
        return ws, tab.get("url", "")

    @staticmethod
    def evaluate(ws, expression, timeout=60):
        reply = ws.call("Runtime.evaluate", expression=expression, awaitPromise=True, returnByValue=True,
                        timeout=timeout * 1000)
        if "exceptionDetails" in reply:
            detail = reply["exceptionDetails"]
            text = detail.get("exception", {}).get("description") or detail.get("text", "")
            raise SessionError(text.splitlines()[0] if text else "The page raised an error")
        return reply.get("result", {}).get("value")

    def navigate(self, ws, url):
        # Mark the old document so a probe cannot mistake it for the new one.
        try:
            self.evaluate(ws, "window.agentStale = true", 5)
        except SessionError:
            pass
        ws.call("Page.navigate", url=url)

    def wait_ready(self, ws, seconds=90):
        """Wait until Play has opened its checkpoint and published studioGame."""
        probe = ("(() => window.agentStale ? 'loading' : window.studioGame ? 'ready' : "
                 "(document.getElementById('message')?.textContent || 'loading'))()")
        status = None
        for _ in range(int(seconds / 0.2)):
            try:
                status = self.evaluate(ws, probe, 10)
            except SessionError:
                status = None
            if status == "ready":
                return
            time.sleep(0.2)
        raise SessionError("Play did not start: " + str(status))

    # -- The session --------------------------------------------------------
    def start(self, save=None, visible=False, prepare=False, fresh=False):
        t0 = time.monotonic()
        studio = self.ensure_studio()
        self.timings["studio"] = round(time.monotonic() - t0, 2)
        waiting = self.prepared(prepare)
        if waiting:
            return {"ready": False, "studio": studio, "message": waiting}
        t1 = time.monotonic()
        devtools = self.ensure_browser(visible)
        ws, url = self.page(devtools, visible)
        self.timings["browser"] = round(time.monotonic() - t1, 2)
        try:
            t2 = time.monotonic()
            want = "/play" + (f"?save={save}" if save else "")
            reuse = (not fresh and not save and url.startswith(self.origin + "/play")
                     and self.evaluate(ws, "!!window.studioGame", 5))
            if not reuse:
                self.navigate(ws, self.origin + want)
            self.wait_ready(ws)
            self.timings["game"] = round(time.monotonic() - t2, 2)
            t3 = time.monotonic()
            paired = self.evaluate(ws, "window.studioGame.paired")
            if not paired:
                self.evaluate(ws, "window.studioGame.connect('agent')")
            self.timings["pair"] = round(time.monotonic() - t3, 2)
            place = self.evaluate(ws, "document.getElementById('place').textContent")
            save_name = self.evaluate(ws, "new URL(location.href).searchParams.get('save')")
        finally:
            ws.s.close()
        return {"ready": True, "studio": studio, "browser": "visible" if visible else "headless",
                "reused": bool(reuse), "save": save_name, "place": place, "url": self.origin + want,
                "seconds": dict(self.timings)}

    def window(self, save):
        """Open Play at a save in a visible window and pair it in place of the current tab.
        The caller replays the take there (try_project, then demonstrate)."""
        devtools = self.ensure_browser(True)
        ws, _ = self.page(devtools, True)
        try:
            self.navigate(ws, f"{self.origin}/play?save={save}")
            self.wait_ready(ws)
            self.evaluate(ws, "window.studioGame.connect('agent')")
        finally:
            ws.s.close()

    def close_browser(self, visible):
        port = self.devtools(visible)
        if not port:
            return False
        try:
            ws = WS(json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}/json/version",
                                                     timeout=2))["webSocketDebuggerUrl"])
            ws.s.settimeout(5)
            ws.send({"id": 1, "method": "Browser.close", "params": {}})
            ws.s.close()
        except (OSError, ValueError, KeyError):
            pass
        proc = self.owned.pop("window" if visible else "chrome", None)
        if proc:
            try:
                proc.wait(5)
            except subprocess.TimeoutExpired:
                proc.kill()
        return True

    def stop(self):
        closed = [name for name, visible in (("headless", False), ("window", True)) if self.close_browser(visible)]
        studio = self.owned.pop("studio", None)
        if studio and studio.poll() is None:
            os.killpg(studio.pid, signal.SIGINT)
            try:
                studio.wait(10)
            except subprocess.TimeoutExpired:
                studio.kill()
            closed.append("studio")
        return {"closed": closed}

    def exit(self):
        """MCP server exit: close a headless browser it started, keep Studio and visible windows."""
        if "chrome" in self.owned and os.environ.get("STUDIO_KEEP_BROWSER") != "1":
            self.close_browser(False)
