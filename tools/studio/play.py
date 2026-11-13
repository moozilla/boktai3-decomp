"""Studio Play: isolated persistent mGBA sessions and frame-coherent inspection.

The emulator is a local child process, not desktop mGBA. Only private copies of
battery saves are writable. All generated files and native binaries stay in build/.
"""
import atexit
import base64
import bisect
import csv
import io
import json
import os
import secrets
import select
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
from collections import defaultdict
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
for path in (ROOT / 'tools', ROOT / 'tools' / 'assets'):
    if str(path) not in sys.path:
        sys.path.insert(0, str(path))


class PlayError(Exception):
    pass


def integer(value, low, high, label):
    if isinstance(value, bool) or not isinstance(value, int) or not low <= value <= high:
        raise PlayError(f'{label} must be an integer from {low} to {high}')
    return value


def encoded(data):
    return base64.b64encode(data).decode('ascii')


class Memory:
    def __init__(self, ewram, iwram, rom=b''):
        self.regions = ((0x02000000, ewram), (0x03000000, iwram), (0x08000000, rom))

    def read(self, address, size):
        for base, data in self.regions:
            if base <= address and address + size <= base + len(data):
                return data[address - base:address - base + size]
        return b''

    def number(self, address, size=4, signed=False):
        data = self.read(address, size)
        return int.from_bytes(data, 'little', signed=signed) if len(data) == size else 0

    def ram(self, address, size=4):
        return any(base <= address and address + size <= base + len(data) for base, data in self.regions[:2])


def decode_fields(memory, schemas, tag, address, prefix='', depth=0):
    out = []
    if depth > 3 or tag not in schemas:
        return out
    for field in schemas[tag]['fields']:
        name = prefix + field['name']
        location = address + field['offset']
        if not memory.ram(location, field['size']):
            continue
        if field['kind'] == 'struct' and field['type'] in schemas:
            out.extend(decode_fields(memory, schemas, field['type'], location, name + '.', depth + 1))
            continue
        data = memory.read(location, field['size'])
        value = (int.from_bytes(data, 'little', signed=field.get('signed', False))
                 if field['kind'] in ('integer', 'pointer') else data[:32].hex(' '))
        out.append(dict(field, name=name, address=location, value=value,
                        editable=field['kind'] == 'integer' and field['size'] in (1, 2, 4)))
    return out


class Index:
    def __init__(self):
        self.functions = {}
        with (ROOT / 'symbols' / 'functions.csv').open() as f:
            for row in csv.DictReader(f):
                address = int(row['addr'], 16)
                self.functions[address] = dict(addr=f'{address:08X}', name=row['name'], unit='Other', category='Other')
        # The report already owns subsystem membership and source file placement.
        tree = json.loads((ROOT / 'PROGRESS.json').read_text())
        for category in tree['categories']:
            for unit in category['units']:
                for fn in unit['functions']:
                    address = int(fn[1], 16)
                    if address in self.functions:
                        self.functions[address].update(unit=unit['name'], category=category['name'], size=fn[2],
                            file=tree['files'][fn[5]] if fn[5] >= 0 else f'src/fn/sub_{address:08X}.c')
        self.starts = sorted(self.functions)
        self.ram = {}
        with (ROOT / 'symbols' / 'ram.csv').open() as f:
            self.ram = {row['name']: int(row['addr'], 16) for row in csv.DictReader(f)}
        self.scenes = {}
        with (ROOT / 'data' / 'labels' / 'scenes.csv').open() as f:
            self.scenes = {int(row['scene']): row for row in csv.DictReader(f)}
        import play_types
        self.schemas = play_types.load()
        self.schema_error = None
        self._callback_types = {}

    def ref(self, address):
        return self.functions.get(address & ~1)

    def at(self, address):
        i = bisect.bisect_right(self.starts, address & ~1) - 1
        if i < 0:
            return None
        fn = self.functions[self.starts[i]]
        return fn if address < self.starts[i] + fn.get('size', 1) else None

    def callback_type(self, address):
        import re
        address &= ~1
        if address not in self._callback_types:
            fn = self.ref(address)
            tag = None
            if fn:
                try:
                    source = (ROOT / fn.get('file', '')).read_text()
                    match = re.search(r'\b' + re.escape(fn['name']) + r'\s*\(\s*struct\s+(\w+)\s*\*', source)
                    if match and match[1] in self.schemas:
                        tag = match[1]
                except (OSError, KeyError):
                    pass
            self._callback_types[address] = tag or 'Task'
        return self._callback_types[address]

    def global_pointer(self, memory, name):
        return memory.number(self.ram.get(name, 0))

    def actors(self, memory):
        out, seen = [], set()
        def add(address, tag, label, callback=0, kind='task', priority=None):
            if address in seen or not memory.ram(address, 24):
                return
            seen.add(address)
            out.append(dict(address=address, type=tag, label=label, kind=kind, priority=priority,
                            callback=self.ref(callback), callback_address=callback,
                            fields=decode_fields(memory, self.schemas, tag, address)))
        for slot in range(4):
            address = memory.number(self.ram.get('gPlayers', 0) + slot * 4)
            if memory.ram(address, 24):
                add(address, 'Player', f'Player {slot + 1}', memory.number(address + 8), 'player')
        # Scene enemy/NPC registry: allocated terminal node has a NULL actor.
        node = self.global_pointer(memory, 'gSceneActorRegistryNode')
        nodes = set()
        while memory.ram(node, 8) and node not in nodes and len(nodes) < 256:
            nodes.add(node)
            address = memory.number(node + 4)
            if not memory.ram(address, 0x3D4):
                break
            callback = memory.number(address + 0x258)
            fn = self.ref(callback)
            add(address, 'SceneActorRegistryActor', (fn or {}).get('name', 'Scene actor'), callback, 'scene')
            node = memory.number(node)
        for slot in range(8):
            address = memory.number(self.ram.get('gSceneActorRegistry', 0) + slot * 4)
            add(address, 'StateActor', f'State actor {slot + 1}', memory.number(address + 0x2CC), 'state')
        lists = self.ram.get('gTaskLists', 0)
        for priority in range(14):
            node, nodes = memory.number(lists + priority * 8), set()
            while memory.ram(node, 24) and node not in nodes and len(nodes) < 256:
                nodes.add(node)
                callback = memory.number(node + 8)
                fn = self.ref(callback)
                add(node, self.callback_type(callback), (fn or {}).get('name', 'Task'), callback, priority=priority)
                node = memory.number(node + 4)
        for actor in out:
            for field in actor['fields']:
                if field['kind'] == 'pointer':
                    field['target'] = self.ref(field['value'])
            fields = {f['name']: f['value'] for f in actor['fields']}
            position = next(([fields[p + axis] for axis in ('x', 'y', 'z')]
                             for p in ('position.', 'worldPosition.') if p + 'x' in fields), None)
            if position:
                x, y, z = position
                # Same signed, truncating projection as SpriteOam_QueueProjectedSprites.
                project = lambda v: int(v * 3 / 32)
                origin = self.ram.get('gCameraOrigin', 0)
                actor['screen'] = [project(x - z) - memory.number(origin, 2, True) + 120,
                                   project(x + z) - project(y) - memory.number(origin + 2, 2, True) + 80]
        return out

    def inspect(self, packet, ewram, iwram):
        memory = Memory(ewram, iwram)
        gs = self.global_pointer(memory, 'gGameState')
        scene = memory.number(gs + 0x5A4) if memory.ram(gs, 0x5A8) else None
        label = self.scenes.get(scene, {})
        groups = defaultdict(list)
        for address, calls in packet['hits']:
            fn = self.ref(address)
            if fn:
                groups[fn['unit']].append(dict(fn, calls=calls))
        return dict(scene=scene, place=label.get('place'), scene_label=label.get('label'),
                    game_state=dict(address=gs, fields=decode_fields(memory, self.schemas, 'GameState', gs)),
                    script_pc=memory.number(self.ram.get('gScriptVm', 0)),
                    actors=self.actors(memory),
                    ran=[dict(unit=unit, functions=sorted(fns, key=lambda f: -f['calls'])) for unit, fns in sorted(groups.items())],
                    pc=self.at(packet['pc']))


class Session:
    def __init__(self, index, rom, directory, battery):
        self.index, self.directory = index, directory
        self.id = secrets.token_hex(16)
        self.lock = threading.RLock()
        self.used = time.monotonic()
        self.closed = False
        self.latest = None
        self.last_trace = False
        self.buffer = bytearray()
        mapping = Path(directory) / 'functions.txt'
        mapping.write_text(''.join(f'{addr:08X} {int(fn["name"] == "Text_LookupString")}\n'
                                   for addr, fn in index.functions.items()))
        self.log = open(Path(directory) / 'host.log', 'wb')
        self.process = subprocess.Popen([str(ROOT / 'build' / 'studio' / 'play-host'), str(rom),
                                         str(battery) if battery else '-', str(mapping)],
                                        cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.log)

    def close(self):
        with self.lock:
            if self.closed:
                return
            self.closed = True
            self.process.terminate()
            try:
                self.process.wait(timeout=2)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait()
            self.process.stdin.close()
            self.process.stdout.close()
            self.log.close()
            shutil.rmtree(self.directory)

    def _read(self, count=None):
        deadline = time.monotonic() + 20
        while (len(self.buffer) < count if count is not None else b'\n' not in self.buffer):
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([self.process.stdout], [], [], max(0, remaining))[0]:
                raise PlayError('Emulator timed out; restart this Play session.')
            chunk = os.read(self.process.stdout.fileno(), 65536)
            if not chunk:
                raise PlayError('Emulator exited; see build/studio/play-sessions for its log.')
            self.buffer.extend(chunk)
            if len(self.buffer) > 2 * 1024 * 1024:
                raise PlayError('Invalid emulator reply')
        n = count if count is not None else self.buffer.index(b'\n') + 1
        data = bytes(self.buffer[:n])
        del self.buffer[:n]
        return data

    def command(self, command, inspect=True):
        with self.lock:
            if self.closed:
                raise PlayError('This Play session is closed. Start another checkpoint.')
            self.used = time.monotonic()
            try:
                self.process.stdin.write((command + '\n').encode('ascii'))
                self.process.stdin.flush()
                packet = json.loads(self._read())
                if packet['width'] != 240 or packet['height'] != 160 or packet['rgb'] != 115200:
                    raise PlayError('Unexpected video dimensions')
                if [packet[k] for k in ('ram', 'iwram', 'oam', 'io')] != [262144, 32768, 1024, 1024] or not 0 <= packet['audio'] <= 131072:
                    raise PlayError('Invalid emulator payload sizes')
                blobs = {key: self._read(packet[key]) for key in ('rgb', 'ram', 'iwram', 'oam', 'io', 'audio')}
            except (BrokenPipeError, OSError, ValueError, KeyError) as e:
                raise PlayError('Lost the emulator connection. Start another checkpoint.') from e
            if not packet['ok']:
                raise PlayError('The emulator rejected that command')
            self.latest = (packet, blobs)
            if not inspect:
                return None
            return self.snapshot()

    def snapshot(self):
        packet, blobs = self.latest
        image = Image.frombytes('RGB', (240, 160), blobs['rgb'])
        png = io.BytesIO()
        image.save(png, format='PNG', compress_level=1)
        result = self.index.inspect(packet, blobs['ram'], blobs['iwram'])
        return dict(result, session=self.id, frame=packet['frame'], rewind=packet['rewind'], trace=packet['trace'],
                    image='data:image/png;base64,' + encoded(png.getvalue()),
                    audio=encoded(blobs['audio']), audio_rate=packet['rate'],
                    text_id=packet['text'] if packet['text'] != 0xFFFFFFFF else None, text_frame=packet['text_frame'])


class Manager:
    def __init__(self, trans=None):
        self.trans = Path(trans) if trans else ROOT.parent / 'boktai3trans'
        self.lock = threading.RLock()
        self.sessions = {}
        self.index = None
        self.rows = None
        self.stopping = threading.Event()
        atexit.register(self.close)
        threading.Thread(target=self._reap, daemon=True).start()

    def _reap(self):
        while not self.stopping.wait(30):
            with self.lock:
                expired = [key for key, s in self.sessions.items() if time.monotonic() - s.used > 180]
                for key in expired:
                    self.sessions.pop(key).close()

    def close(self):
        self.stopping.set()
        with self.lock:
            for session in self.sessions.values():
                session.close()
            self.sessions.clear()

    def checkpoints(self):
        import saves
        with self.lock:
            if self.rows is None:
                bank = self.trans / 'saves'
                self.rows = []
                if bank.is_dir():
                    for row in saves.bank(str(bank)):
                        if 'error' not in row:
                            self.rows.append(dict(row, id=row['file'].split(' ', 1)[0]))
            return [dict(id='title', label='Title screen · start a new game')] + [
                {k: v for k, v in row.items() if k != 'file'} for row in self.rows]

    def status(self):
        return dict(checkpoints=self.checkpoints(), available=(ROOT / 'baserom.gba').is_file(),
                    host_built=(ROOT / 'build' / 'studio' / 'play-host').is_file(),
                    controls={'A': 'X', 'B': 'Z', 'L': 'A', 'R': 'S', 'START': 'Enter', 'SELECT': 'Shift', 'D-pad': 'Arrow keys'},
                    rewind_seconds=12)

    def start(self, checkpoint):
        import saves
        import romlib
        with self.lock:
            self.checkpoints()
            row = next((r for r in self.rows if r['id'] == checkpoint), None)
            if checkpoint != 'title' and not row:
                raise PlayError('Unknown checkpoint')
            if len(self.sessions) >= 2:
                raise PlayError('Two Play sessions are already open. Close one before starting another.')
            # Verify once before running; no ROM contents are sent by the API.
            try:
                romlib.load_rom()
            except SystemExit as e:
                raise PlayError(str(e)) from e
            binary = ROOT / 'build' / 'studio' / 'play-host'
            if not binary.exists() or binary.stat().st_mtime < max((ROOT / 'tools' / 'emu' / p).stat().st_mtime for p in ('play.c', 'Makefile')):
                run = subprocess.run(['make', '-f', 'tools/emu/Makefile', 'build/studio/play-host'], cwd=ROOT,
                                     text=True, capture_output=True, timeout=60)
                (ROOT / 'build' / 'studio').mkdir(parents=True, exist_ok=True)
                (ROOT / 'build' / 'studio' / 'play-build.log').write_text(run.stdout + run.stderr)
                if run.returncode:
                    raise PlayError('Cannot build the mGBA host. See build/studio/play-build.log; the harness needs libmgba development headers.')
            if self.index is None:
                self.index = Index()
            parent = ROOT / 'build' / 'studio' / 'play-sessions'
            parent.mkdir(parents=True, exist_ok=True)
            directory = tempfile.mkdtemp(prefix='session-', dir=parent)
            battery = None
            session = None
            try:
                if row:
                    battery = Path(directory) / 'battery.sav'
                    regs = saves.current(saves.read_sgm(str(self.trans / 'saves' / row['file'])))
                    saves.write_sav(regs, str(battery))
                session = Session(self.index, romlib.baserom_path(), directory, battery)
                session.command('step 553 0 0 232', inspect=False)
                for command in ('step 2 1 0 232', 'step 600 0 0 232'):
                    session.command(command, inspect=False)
                if row:
                    for command in ('step 2 8 0 232', 'step 180 0 0 232', 'step 2 1 0 232', 'step 180 0 0 232', 'step 2 1 0 232', 'step 600 0 0 232'):
                        session.command(command, inspect=False)
                result = session.command('step 1 0 1 232')
                self.sessions[session.id] = session
                return result
            except Exception:
                if session:
                    session.close()
                else:
                    shutil.rmtree(directory)
                raise

    def action(self, req):
        if not isinstance(req, dict):
            raise PlayError('Expected a JSON object')
        action = req.get('action')
        if action == 'start':
            return self.start(req.get('checkpoint', 'title'))
        with self.lock:
            session = self.sessions.get(req.get('session')) if isinstance(req.get('session'), str) else None
        if not session:
            raise PlayError('Session expired. Choose a checkpoint to start again.')
        with session.lock:
            if action == 'close':
                with self.lock:
                    self.sessions.pop(session.id, None)
                session.close()
                return {'ok': True}
            if action == 'step':
                n = integer(req.get('frames', 2), 1, 12, 'Frames')
                keys = integer(req.get('keys', 0), 0, 1023, 'Keys')
                lux = integer(req.get('lux', 232), 0, 255, 'Light sensor')
                trace = req.get('trace', True)
                if not isinstance(trace, bool):
                    raise PlayError('Trace must be true or false')
                return session.command(f'step {n} {keys} {int(trace)} {lux}')
            if action == 'rewind':
                return session.command(f'rewind {integer(req.get("frames", 60), 1, 720, "Rewind frames")}')
            if action == 'snapshot':
                session.used = time.monotonic()
                return session.snapshot()
            if action == 'poke':
                address = integer(req.get('address'), 0x02000000, 0x0203FFFF, 'Address')
                # Only named integer fields of actors alive in this snapshot may be edited.
                current = session.snapshot()
                fields = [f for actor in current['actors'] + [current['game_state']] for f in actor['fields']]
                field = next((f for f in fields if f['address'] == address and f['editable']), None)
                if not field:
                    raise PlayError('Only named integer fields in the current actor or game-state snapshot can be edited')
                bits = field['size'] * 8
                value = integer(req.get('value'), -(1 << (bits - 1)) if field.get('signed') else 0,
                                (1 << (bits - int(field.get('signed', False)))) - 1, 'Value')
                return session.command(f'poke {address} {field["size"]} {value & ((1 << bits) - 1)}')
            raise PlayError('Unknown Play action')


def route(handler, req=None):
    """Small registration hook; shared serve.py stays independent of host details."""
    if handler.path in ('/play', '/play.html') and req is None:
        handler.send(200, (ROOT / 'tools' / 'studio' / 'play.html').read_bytes(), 'text/html; charset=utf-8')
        return True
    if handler.path not in ('/api/play/status', '/api/play/action'):
        return False
    if not hasattr(handler.server, 'play'):
        # Handler threads can arrive together at first use.
        with _REGISTER_LOCK:
            if not hasattr(handler.server, 'play'):
                handler.server.play = Manager(getattr(handler.server, 'trans', None))
    try:
        if handler.path == '/api/play/status' and req is None:
            handler.send(200, handler.server.play.status())
        elif handler.path == '/api/play/action' and req is not None:
            origin = handler.headers.get('Origin')
            if origin and origin != 'http://' + handler.headers.get('Host', ''):
                handler.send(403, {'error': 'Play controls require the Studio origin'})
            else:
                handler.send(200, handler.server.play.action(req))
        else:
            handler.send(405, {'error': 'Unsupported Play method'})
    except PlayError as e:
        handler.send(400, {'error': str(e)})
    except (OSError, RuntimeError, subprocess.TimeoutExpired) as e:
        import logging
        logging.getLogger('studio').exception('Play failed')
        handler.send(503, {'error': f'Play is unavailable: {e}'})
    return True


_REGISTER_LOCK = threading.Lock()
