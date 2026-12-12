"""The timestamp immediately after the sentinel of the U33J actor registry.

This is an inferred date, not the signature that decides save compatibility.
See tools/trilogy/layout.py for independent locations in all three games.
"""
from datetime import datetime, timezone
import struct

START, END = 0x08604998, 0x0860499C
FORMAT = "%Y-%m-%dT%H:%M:%SZ"
NAME = "registry-time.txt"


def utc(seconds):
    return datetime.fromtimestamp(seconds, timezone.utc).strftime(FORMAT)


def decode(raw):
    if len(raw) != 4:
        raise ValueError("expected a single registry timestamp")
    return {NAME: (utc(int.from_bytes(raw, "little")) + "\n").encode("ascii")}


def encode(files):
    try:
        text = files[NAME].decode("ascii").strip()
        when = datetime.strptime(text, FORMAT).replace(tzinfo=timezone.utc)
        if when.strftime(FORMAT) != text:
            raise ValueError
        return struct.pack("<I", int(when.timestamp()))
    except (KeyError, AttributeError, ValueError, struct.error) as exc:
        raise ValueError("use YYYY-MM-DDTHH:MM:SSZ in the unsigned 32-bit date range") from exc
