"""Compile original music for the cartridge's native MP2K player.

The JSON source contains pitches, timing and references to instruments.
Only a local build reads existing samples. Song headers, tracks and new
instrument tables go in the free ROM tail before script/art allocations.
"""
from dataclasses import dataclass
from functools import lru_cache
import re
import struct

from . import project as p
from datafmt.m4a_songs import LENGTHS
import m4a


PLAYERS = 0x082643EC
PPQN = 24
_MAX_TICKS = 65535
_SONG_RATE = 16777216 / 280896  # MP2K accumulates tempo once per hardware frame


# Source song, program, key for a split or drum map, and transposition
# to bring the sample into concert pitch. Envelopes are native bytes.
_PALETTE = {
    "bell":       (23, 118, 60, -12, (255, 243, 0, 216)),
    "chime":      (1, 98, 60, -24, (255, 245, 0, 226)),
    "piano":      (10, 102, 60, -12, (255, 237, 32, 190)),
    "flute":      (3, 104, 60, -12, (178, 228, 178, 108)),
    "reed":       (16, 101, 60, 0, (160, 228, 175, 142)),
    "pluck":      (38, 97, 60, 0, (255, 243, 0, 134)),
    "pizzicato":  (97, 109, 60, 0, (255, 235, 0, 138)),
    "soft":       (22, 114, 60, -12, (170, 235, 63, 192)),
    "choir":      (22, 116, 60, -12, (48, 240, 178, 190)),
    "whistle":    (20, 110, 60, -12, (128, 233, 111, 138)),
    "pulse":      (37, 71, 60, -12, (255, 221, 160, 110)),
    "kick":       (1, 127, 36, 0, None),
    "snare":      (1, 127, 38, 0, None),
    "hat":        (1, 127, 42, 0, None),
    "tambourine": (1, 127, 54, 0, None),
}


def instruments():
    """Editable definitions. A source ID selects its instrument bank only."""
    result = {}
    for name, (source, program, anchor, transpose, adsr) in _PALETTE.items():
        row = dict(source=source, program=program, anchor=anchor, transpose=transpose)
        if adsr is not None:
            row["adsr"] = list(adsr)
        result[name] = row
    return result


def _integer(value, lo, hi, what):
    p._check(type(value) is int and lo <= value <= hi, f"expected {what} in {lo}..{hi}")
    return value


def _fields(value, required, optional, what):
    p._check(isinstance(value, dict) and required <= value.keys() <= required | optional,
             f"invalid {what}, requires {', '.join(sorted(required))} and allows {', '.join(sorted(optional))}")


@lru_cache(maxsize=1)
def _sound():
    """The same native song and sample boundaries as the Studio sound browser."""
    return m4a.walk(p._bank().rom)


def _valid_id(value):
    return _integer(value, 1, len(_sound().songs)-1, "song ID")


@lru_cache(maxsize=1)
def empty_ids():
    """Available, nonzero IDs. Every one is a zero-track entry on player zero."""
    return tuple(i for i, _, count, _ in _sound().songs if i and not count
                 and _sound().u32(m4a.SONG_TABLE + i*8 + 4) == 0)


def _voice(spec, image):
    if isinstance(spec, str):
        p._check(spec in _PALETTE, f"unknown instrument {spec!r}")
        spec = instruments()[spec]
    _fields(spec, {"source", "program"}, {"anchor", "transpose", "adsr"}, "instrument")
    source = _valid_id(spec["source"])
    program = _integer(spec["program"], 0, 127, "program")
    key = _integer(spec.get("anchor", 60), 0, 127, "anchor")
    transpose = _integer(spec.get("transpose", 0), -127, 127, "transposition")
    sound = _sound()
    _, _, count, group = sound.songs[source]
    p._check(count and group in sound.voicegroups, f"song {source} has no instrument bank")
    at = group + 12*program
    kind = sound.b(at)
    # Freeze one concrete tone for the whole track. This preserves its
    # sample and envelope without exposing unbounded key-split indexing.
    if kind & 0xc0:
        group = sound.u32(at+4)
        if kind & 0x40:
            mapping = sound.u32(at+8)
            p._check(p.ROM <= mapping <= p.LIMIT-128, "invalid key split")
            key = sound.b(mapping+key)
        at = group + 12*key
    p._check(p.ROM <= at <= p.LIMIT-12 and sound.b(at) in (0, 8),
             f"song {source} program {program} has no DirectSound tone at that key")
    sample = sound.u32(at+4)
    end = sound.samples.get(sample, 0)
    p._check(sample+17 < end <= p.LIMIT and sample % 4 == 0 and
             sound.u32(sample+12) > 0 and sound.u32(sample+4) > 0,
             "invalid DirectSound wave")
    if sound.b(sample+3) & 0xc0:
        p._check(sound.u32(sample+8) < sound.u32(sample+12), "invalid wave loop")
    start, stop = sample-p.ROM, end-p.ROM
    p._check(image[start:stop] == sound.rom[start:stop], f"conflicting sample at {sample:#x}")
    tone = sound.rom[at-p.ROM:at-p.ROM+12]
    if "adsr" in spec:
        adsr = spec["adsr"]
        p._check(isinstance(adsr, list) and len(adsr) == 4, "adsr needs attack, decay, sustain and release")
        tone = tone[:8] + bytes(_integer(v, 0, 255, "envelope byte") for v in adsr)
    return tone, transpose, sample


def pitch(value):
    """MIDI numbers or scientific pitch, so C4=60. MP2K listings call this Cn3."""
    if isinstance(value, str):
        m = re.fullmatch(r"([A-G])([#b]?)(-1|[0-9])", value)
        p._check(m, f"invalid pitch {value!r}")
        step, accidental, octave = m.groups()
        degree = (0, 2, 4, 5, 7, 9, 11)["CDEFGAB".index(step)]
        value = 12*(int(octave)+1) + degree + {"": 0, "#": 1, "b": -1}[accidental]
    return _integer(value, 0, 127, "MIDI pitch")


@dataclass(frozen=True, order=True)
class Note:
    at: int
    key: int
    length: int
    velocity: int


def notes(source, *, velocity=96, gate=90):
    """Parse an editable part and return (notes, extent in ticks).

    D5:12/90 is an eighth note with velocity 90. Use + for simultaneous
    pitches and r for a rest. A barline is visual. For arbitrary onsets
    pass event records with at, pitch, length and optional velocity.
    Explicit event lengths are exact, without gate scaling.
    """
    _integer(velocity, 1, 127, "velocity")
    _integer(gate, 1, 100, "gate percentage")
    result, ticks = [], 0

    def add(at, key, length, level):
        _integer(at, 0, _MAX_TICKS-1, "onset")
        _integer(length, 1, LENGTHS[-1]+127, "note length")
        _integer(level, 1, 127, "velocity")
        result.append(Note(at, pitch(key), length, level))

    if isinstance(source, str):
        for token in source.replace("|", " ").split():
            m = re.fullmatch(r"([^:/]+)(?::([0-9]{1,5}))?(?:/([0-9]{1,3}))?", token)
            p._check(m, f"invalid note {token!r}")
            keys, duration, level = m.groups()
            step = _integer(int(duration or PPQN), 1, _MAX_TICKS, "step")
            if keys != "r":
                for key in keys.split("+"):
                    add(ticks, key, max(1, step*gate//100), int(level or velocity))
            else:
                p._check(level is None, "a rest cannot have velocity")
            ticks += step
    else:
        p._check(isinstance(source, list), "expected a score string or event list")
        for event in source:
            _fields(event, {"at", "pitch", "length"}, {"velocity"}, "note")
            add(event["at"], event["pitch"], event["length"], event.get("velocity", velocity))
            ticks = max(ticks, event["at"] + event["length"])
    p._check(result, "track contains no notes")
    _integer(ticks, 1, _MAX_TICKS, "track length")
    return sorted(result), ticks


def _wait(stream, ticks):
    while ticks:
        n = max(v for v in LENGTHS if v <= ticks)
        stream.append(0x80 + LENGTHS.index(n))
        ticks -= n


def _stream(part, base, index, length, bpm, loop):
    events, transpose, volume, pan = part
    out = bytearray([0xbc, 0])  # KEYSH
    if index == 0:
        out.extend((0xbb, bpm//2))
    out.extend((0xbd, index, 0xbe, volume, 0xbf, 64+pan))
    top = base + len(out)
    cursor = 0
    for note in events:
        _wait(out, note.at - cursor)
        cursor = note.at
        key = _integer(note.key+transpose, 0, 127, "transposed pitch")
        gate = max(v for v in LENGTHS if v <= note.length)
        out.extend((0xcf + LENGTHS.index(gate), key, note.velocity))
        if note.length > gate:
            out.append(note.length-gate)
    _wait(out, length-cursor)
    if loop:
        out += b"\xb2" + struct.pack("<I", top)
    out.append(0xb1)
    return out


def _compile(song, image, start):
    _fields(song, {"id", "name", "bpm", "tracks"}, {"ticks", "loop", "player"}, "song")
    sid = _valid_id(song["id"])
    p._check(sid in empty_ids(), f"song {sid} already has music")
    name = song["name"]
    p._check(isinstance(name, str) and 1 <= len(name.strip()) <= 80 and name.isprintable(),
             "expected a printable song name up to 80 characters")
    bpm = _integer(song["bpm"], 2, 510, "bpm")
    p._check(bpm % 2 == 0, "native tempo requires even bpm")
    loop = song.get("loop", False)
    p._check(type(loop) is bool, "expected boolean loop")
    player = song.get("player", 10)
    p._check(type(player) is int and player in (10, 12), "expected music player 10 or 12")
    tracks = song["tracks"]
    slots = struct.unpack_from("<H", image, PLAYERS-p.ROM+12*player+8)[0]
    p._check(isinstance(tracks, list) and 1 <= len(tracks) <= slots,
             f"player {player} needs 1..{slots} tracks")
    count = len(tracks)
    group = start + 8 + 4*count
    # Leave a complete voicegroup for binary readers which walk all 128
    # programs. No sample or song body from the source game is duplicated.
    body = bytearray(12*128)
    parts, samples, edges = [], [], []
    extent, note_count = 0, 0
    for i, track in enumerate(tracks):
        _fields(track, {"instrument", "notes"}, {"velocity", "gate", "volume", "pan"}, "track")
        tone, transpose, sample = _voice(track["instrument"], image)
        samples.append(sample)
        body[12*i:12*i+12] = tone
        volume = _integer(track.get("volume", 70), 1, 127, "track volume")
        pan = _integer(track.get("pan", 0), -64, 63, "pan")
        events, ticks = notes(track["notes"], velocity=track.get("velocity", 96), gate=track.get("gate", 90))
        extent = max(extent, ticks)
        parts.append((events, transpose, volume, pan))
        for note in events:
            edges.extend(((note.at, 1), (note.at+note.length, -1)))
        note_count += len(events)
    active, peak = 0, 0
    for _, delta in sorted(edges):
        active += delta
        peak = max(active, peak)
    p._check(peak <= 12, "score would need more than 12 simultaneous DirectSound voices")
    ticks = _integer(song.get("ticks", extent), extent, _MAX_TICKS, "song length")
    header = bytearray(struct.pack("<4BI", count, 0, 10, 128, group))
    track_addresses = []
    for i, part in enumerate(parts):
        at = group + len(body)
        track_addresses.append(at)
        header += struct.pack("<I", at)
        body.extend(_stream(part, at, i, ticks, bpm, loop))
        body.extend(bytes(-len(body) % 4))
    report = dict(id=sid, name=name, player=player, header=start, group=group,
                  tracks=track_addresses, samples=samples, notes=note_count,
                  peak=peak, ticks=ticks, bpm=bpm, loop=loop, seconds=ticks*150/(_SONG_RATE*bpm))
    return header+body, report


def rebuild(songs, rom=None, *, free_start=p.FREE):
    """Return a new image and half-open write ranges, payloads before slots."""
    p._check(isinstance(songs, list), "expected a list of songs")
    p._check(type(free_start) is int and p.FREE <= free_start <= p.LIMIT and not free_start % 4,
             "free_start must be word aligned in the ROM tail")
    original = p._bank().rom
    if rom is None:
        rom = original
    p._check(isinstance(rom, (bytes, bytearray)) and len(rom) == len(original)
             and rom[0xac:0xb0] == b"U33J", "expected a 16 MiB U33J image")
    start = PLAYERS-p.ROM
    stop = m4a.SONG_TABLE-p.ROM
    p._check(rom[start:stop] == original[start:stop], "conflicting music player table")
    changes, ranges = [], []
    out = bytearray(rom)
    cursor = free_start
    for song in songs:
        blob, info = _compile(song, rom, cursor)
        sid = info["id"]
        p._check(not any(c["id"] == sid for c in changes), f"duplicate song ID {sid}")
        end = cursor + len(blob)
        p._check(end <= p.LIMIT and not any(rom[cursor-p.ROM:end-p.ROM]),
                 f"song {sid} exceeds the available ROM tail")
        out[cursor-p.ROM:end-p.ROM] = blob
        info["end"] = end
        changes.append(info)
        ranges.append(dict(start=cursor, end=end, what=f"song {sid}"))
        cursor = end
    for info in changes:
        sid, player = info["id"], info["player"]
        at = m4a.SONG_TABLE + sid*8
        off = at-p.ROM
        p._check(rom[off:off+8] == original[off:off+8], f"song {sid} already redirected")
        struct.pack_into("<IHH", out, off, info["header"], player, player)
        ranges.append(dict(start=at, end=at+8, what=f"song slot {sid}"))
    return bytes(out), dict(freeStart=free_start, freeUsed=cursor-free_start, ranges=ranges, changes=changes)


def preset(name):
    """Fresh editable JSON score for 'boots', 'music_box' or 'race'."""
    from .themes import SONGS
    p._check(isinstance(name, str) and name in SONGS, f"unknown song preset {name!r}")
    return SONGS[name]()
