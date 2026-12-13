"""Bounded reuse of compiler products across independent scope commands.

Cache only outputs of the instrumented compiler and self-contained assembly.
The caller always runs cpp on a new command and relocates against current
symbols. Files are addressed by position in a list owned by the caller.
A cache entry supplies neither paths nor executable Python objects.
"""
import atexit
import hashlib
import json
from functools import lru_cache
import os
import shutil
import sqlite3
import struct
import zlib


LIMIT = 128 << 20
MAX_OUTPUT = 64 << 20
HERE = os.path.dirname(os.path.abspath(__file__))


@lru_cache(maxsize=16)
def _digest(path, stamp):
    with open(path, "rb") as stream:
        return hashlib.sha256(stream.read()).hexdigest()


def identity(name):
    """Digest an executable or implementation file once per filesystem version."""
    path = os.path.abspath(name) if os.path.dirname(name) else shutil.which(name)
    if not path:
        raise FileNotFoundError(name)
    st = os.stat(path)
    stamp = st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns
    return path, st.st_mode, _digest(path, stamp)


def key(stage, source, args, controls, files):
    """Exact preprocessed/assembler text including line markers and file names.
    FILES includes the actual executables and caller-supplied fixup inputs.
    A changing or missing dependency is never a hit."""
    try:
        inputs = [identity(name) for name in files]
        inputs.extend(identity(os.path.join(HERE, file))
                      for file in ("artifacts.py", "scope.py", "fast.py"))
    except OSError:
        return None
    locale = {k: v for k, v in os.environ.items()
              if k in ("LANG", "LANGUAGE", "SOURCE_DATE_EPOCH") or k.startswith("LC_")}
    head = json.dumps([stage, args, controls, inputs, locale], sort_keys=True)
    h = hashlib.sha256(head.encode())
    h.update(source.encode())
    return h.digest()


def flags_safe(flags):
    """Unknown options might read or write additional files."""
    return all(flag in {"-O0", "-O1", "-O2", "-mthumb-interwork", "-fhex-asm",
                        "-fno-builtin", "-g"} for flag in flags)


def assembler_safe(assembler):
    return (os.path.basename(assembler[0]) == "arm-none-eabi-as"
            and all(a in {"-mcpu=arm7tdmi", "-mthumb-interwork", "--no-warn"}
                    for a in assembler[1:]))


def _pack(values):
    if sum(len(v) for v in values if v is not None) > MAX_OUTPUT:
        return None
    blocks = []
    for value in values:
        blocks.append(struct.pack("<i", -1 if value is None else len(value)))
        if value is not None:
            blocks.append(value)
    return zlib.compress(b"".join(blocks), 1)


def _unpack(data, count):
    dec = zlib.decompressobj()
    raw = dec.decompress(data, MAX_OUTPUT + 4 * count + 1)
    if not dec.eof or dec.unused_data:
        return None
    pos, files = 0, []
    for _ in range(count):
        size, = struct.unpack_from("<i", raw, pos)
        pos += 4
        if size < -1 or pos + size > len(raw):
            return None
        files.append(raw[pos:pos + size] if size >= 0 else None)
        pos += max(size, 0)
    return files if pos == len(raw) else None


class Store:
    """Opportunistic cache. Lock contention, damage or a read-only cache costs a miss."""
    def __init__(self, path, limit=LIMIT):
        self.path, self.limit = path, limit
        self._db = None

    def connection(self):
        if self._db is None:
            db = sqlite3.connect(self.path, timeout=.01)
            try:
                db.execute("PRAGMA journal_mode=WAL")
                db.execute("PRAGMA synchronous=NORMAL")
                db.execute("CREATE TABLE IF NOT EXISTS products "
                           "(key BLOB UNIQUE, digest BLOB, data BLOB)")
                self.page = db.execute("PRAGMA page_size").fetchone()[0]
            except sqlite3.Error:
                db.close()
                raise
            self._db = db
        return self._db

    def close(self):
        if self._db is not None:
            self._db.close()
            self._db = None

    def get(self, key, count):
        if key is None:
            return None
        try:
            row = self.connection().execute("SELECT digest,data FROM products WHERE key=?",
                                            (key,)).fetchone()
            if row and hashlib.sha256(key + row[1]).digest() == row[0]:
                return _unpack(row[1], count)
        except (sqlite3.Error, TypeError, zlib.error, struct.error):
            pass
        return None

    def put(self, key, values):
        if key is None:
            return
        data = _pack(values)
        if data is None or len(data) > self.limit // 4:
            return
        try:
            with self.connection() as db:
                digest = hashlib.sha256(key + data).digest()
                db.execute("INSERT OR REPLACE INTO products VALUES (?,?,?)", (key, digest, data))
                pages = db.execute("PRAGMA page_count").fetchone()[0]
                free = db.execute("PRAGMA freelist_count").fetchone()[0]
                if (pages - free) * self.page > self.limit:
                    # Amortize eviction. Rowid order is insertion order.
                    total = 0
                    for row, size in db.execute("SELECT rowid,length(data) FROM products ORDER BY rowid DESC"):
                        total += size
                        if total > self.limit * 3 // 4:
                            db.execute("DELETE FROM products WHERE rowid<=?", (row,))
                            break
        except sqlite3.Error:
            pass


@lru_cache(maxsize=2)
def _store(path, pid):
    cache = Store(path)
    atexit.register(cache.close)
    return cache


def enabled():
    return (os.environ.get("SCOPE_REUSE") != "0" and os.environ.get("SCOPE_LINK") != "1"
            and not os.environ.get("SCOPE_AGBCC"))


def store(root):
    """Every command child owns its connection."""
    return _store(os.path.join(root, "products.sqlite3"), os.getpid())
