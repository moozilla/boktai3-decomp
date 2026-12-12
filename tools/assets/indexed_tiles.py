"""Shared GBA 4 bpp OBJ and BG tile packing."""
import numpy as np


def tiles_to_pixels(data, n, tw=1, th=1, cols=16):
    """4bpp tiles (low nibble first) -> a sheet of n glyphs of tw x th tiles, cols per row."""
    a = np.frombuffer(data[:n * tw * th * 32], dtype=np.uint8)
    px = np.empty(a.size * 2, dtype=np.uint8)
    px[0::2], px[1::2] = a & 15, a >> 4
    g = px.reshape(n, th, tw, 8, 8).transpose(0, 1, 3, 2, 4).reshape(n, th * 8, tw * 8)
    rows = -(-n // cols)
    g = np.concatenate([g, np.zeros((rows * cols - n, th * 8, tw * 8), np.uint8)])
    return g.reshape(rows, cols, th * 8, tw * 8).transpose(0, 2, 1, 3).reshape(rows * th * 8, cols * tw * 8)


def pixels_to_tiles(sheet, n, tw=1, th=1, cols=16):
    rows = sheet.shape[0] // (th * 8)
    g = sheet.reshape(rows, th * 8, cols, tw * 8).transpose(0, 2, 1, 3).reshape(-1, th * 8, tw * 8)[:n]
    px = g.reshape(n, th, 8, tw, 8).transpose(0, 1, 3, 2, 4).reshape(-1)
    return (px[0::2] | (px[1::2] << 4)).astype(np.uint8).tobytes()
