"""Check for a known native startup failure before mapping Unicorn memory.

On Apple Silicon, Unicorn 2.1.4's init_cache_info first reads hw.cachelinesize.
If that fails or returns zero it falls back to an MRS of CTR_EL0. That fallback
can raise SIGILL on macOS. A child process contains the signal but still opens a
crash dialog. Make the same OS query in the process that will run the emulator.
"""
import ctypes
import os
import sys


def _cache_line_size():
    query = ctypes.CDLL(None).sysctlbyname
    query.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_size_t),
                      ctypes.c_void_p, ctypes.c_size_t]
    query.restype = ctypes.c_int
    size = ctypes.c_uint64()
    length = ctypes.c_size_t(ctypes.sizeof(size))
    if query(b"hw.cachelinesize", ctypes.byref(size), ctypes.byref(length), None, 0):
        return 0
    # The library loads a 32-bit value even when sysctl returns eight bytes.
    return size.value & 0xffffffff if length.value in (4, 8) else 0


def unavailable_reason():
    if os.environ.get("CODEX_SANDBOX") == "seatbelt":
        return "Unicorn cannot run in the seatbelt sandbox (no JIT memory)"
    if sys.platform == "darwin" and os.uname().machine.startswith("arm64"):
        try:
            if _cache_line_size():
                return None
        except (AttributeError, OSError):
            pass
        return "Unicorn disabled because macOS did not provide hw.cachelinesize"
    return None


def require_runtime():
    reason = unavailable_reason()
    if reason:
        raise RuntimeError(reason)


def probe():
    """Minimal execution test for seek's isolated child."""
    require_runtime()
    from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB

    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    uc.mem_map(0x08000000, 0x1000)
    uc.mem_write(0x08000000, b"\x01\x20\x70\x47")  # movs r0, #1; bx lr
    uc.emu_start(0x08000001, 0x08000002)


if __name__ == "__main__":
    probe()
