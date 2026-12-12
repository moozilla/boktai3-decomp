"""GCX save signature and the boundary between text and procedures.

The same layout occurs after the resolved directory in nine builds.
inspect() uses file offsets and works with the trilogy scanner's Bank.
"""
import datetime as dt
import struct


# Interpreted as Unix seconds, stored unconditionally by Script_LoadScript.
# Rebuilding a mod must not substitute today's date for the shipped value.
U33J_SIGNATURE_UTC = "2005-06-03T12:50:31Z"


def signature(utc):
    """Pack one canonical UTC second for the main save compatibility check."""
    if isinstance(utc, str) and len(utc) == 20 and utc.endswith("Z"):
        try:
            when = dt.datetime.fromisoformat(utc[:-1]).replace(tzinfo=dt.timezone.utc)
            seconds = int(when.timestamp())
            if when.strftime("%Y-%m-%dT%H:%M:%SZ") == utc and 0 <= seconds < 1 << 32:
                return struct.pack("<I", seconds)
        except ValueError:
            pass
    raise ValueError("expected a UTC save signature in YYYY-MM-DDTHH:MM:SSZ format within u32 Unix time")


def alignment(end):
    """Fill through the next word boundary, starting after the last NUL."""
    return b"FON"[:(-end) % 4]


def inspect(data, image, base):
    """Resolve the end of the last text entry and the empty section header.

    Require a stock contiguous bank. A script relocation or text overlay
    can leave the old section in place and point the engine elsewhere.
    """
    if not (0 <= image < base <= len(data)-16):
        raise ValueError("expected a GCX header")
    seconds = struct.unpack_from("<I", data, image)[0]
    when = dt.datetime.fromtimestamp(seconds, dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    body, index, text, fourth = (base + n for n in struct.unpack_from("<4I", data, base))
    if ((body | index | text | fourth) & 3 or
            not base+16 <= index < text < fourth == body-4 <= len(data)-8):
        raise ValueError("expected a stock GCX bank with an empty fourth section")
    last = text + (struct.unpack_from("<I", data, text-4)[0] & 0x7fffffff)
    end = data.find(b"\0", last, fourth) + 1
    if not end or data[end:fourth] != alignment(end):
        raise ValueError("expected the last string and GCX alignment prefix")
    return dict(saveSignatureUtc=when, textEnd=end, alignmentBytes=fourth-end,
                sectionThree=fourth, sectionThreeHeader=struct.unpack_from("<I", data, fourth)[0],
                bodySizeAt=body)
