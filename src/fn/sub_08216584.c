#include "global.h"

// MATCHING_CONCESSION: register-pinning

s32 Mod(s32, s32);

struct BgTilemapLayer {
    s16 mode; /* 0x00: 1 wraps the origin, 2 fills off-map cells from the table */
    u8 unk02[0x0E];
    s16 tileX, tileY; /* 0x10, 0x12: origin last drawn */
    u8 unk14[4];
    s16 pitchField; /* 0x18: blocks per map row = pitchField >> 4 */
    u8 unk1A[2];
    s16 mapW, mapH;       /* 0x1C, 0x1E: map size, doubled when used */
    s16 screenX, screenY; /* 0x20, 0x22 */
    u8 *tiles;            /* 0x24: 8-byte metatiles (TL, TR, BL, BR) */
    u16 *map;             /* 0x28: default source map */
    u16 *output;          /* 0x2C: 32x32 BG tilemap */
};

extern struct BgTilemapLayer gBgRecords[4];

#define BG_TILEMAP_BLOCK(coordinate)                                                               \
    ((coordinate) >= 0 ? (coordinate) >> 5 : -((-(coordinate)) >> 5))

static inline s32 BgTilemap_DivideBy32(s32 coordinate)
{
    if (coordinate >= 0)
        return coordinate >> 5;
    return -((-coordinate) >> 5);
}

struct TilemapBlockIndex {
    s32 value;
};
static inline struct TilemapBlockIndex BgTilemap_GetBlockIndex(s32 coordinate)
{
    struct TilemapBlockIndex result;
    result.value = BgTilemap_DivideBy32(coordinate);
    return result;
}

static inline void BgTilemap_DrawRowCell(u16 *out, u8 *tiles, s32 m, s32 xi, s32 rowTop,
                                         s32 rowBottom)
{
    if (!(xi & 1)) {
        out[xi + rowTop] = *(u16 *)(tiles + ((u32)m << 3) + 0);
        out[xi + rowBottom] = *(u16 *)(tiles + ((u32)m << 3) + 4);
    } else {
        out[xi + rowTop] = *(u16 *)(tiles + ((u32)m << 3) + 2);
        out[xi + rowBottom] = *(u16 *)(tiles + ((u32)m << 3) + 6);
    }
}

static inline void BgTilemap_DrawBoundedColumn(u16 *out, u8 *tiles, s32 m, s32 xi, s32 yi,
                                               s32 parity)
{
    if (!parity) {
        out[xi + (yi << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 0);
        out[xi + ((yi + 1) << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 4);
    } else {
        out[xi + (yi << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 2);
        out[xi + ((yi + 1) << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 6);
    }
}

static inline void BgTilemap_DrawUnboundedColumn(u16 *out, u8 *tiles, s32 m, s32 xi, s32 yi)
{
    if (!(xi & 1)) {
        out[xi + (yi << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 0);
        out[xi + ((yi + 1) << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 4);
    } else {
        out[xi + (yi << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 2);
        out[xi + ((yi + 1) << 5)] = *(u16 *)(tiles + ((u32)m << 3) + 6);
    }
}

/* Tiles i0..i1-1 of the row at map tile y, origin ox. */
#define BG_TILEMAP_DRAW_ROW(out_arg, src_arg, tiles_arg, pitch_arg, w2_arg, h2_arg, ox_arg,        \
                            row_arg, i0_arg, i1_arg, wrap_arg, check_arg, fill_arg, advance_arg)   \
    {                                                                                              \
        s32 y = ((row_arg));                                                                       \
        s32 x, by, bx, ymeta, blockY, rowTop, rowBottom, page;                                     \
        if ((check_arg) && (y < 0 || y >= (h2_arg))) {                                             \
            y = y & 31;                                                                            \
            rowTop = y << 5;                                                                       \
            rowBottom = (y + 1) << 5;                                                              \
            for (i = (i0_arg), (advance_arg); i < (i1_arg); i++) {                                 \
                x = ((ox_arg) + i) & 31;                                                           \
                (out_arg)[x + rowTop] = (fill_arg);                                                \
                (out_arg)[x + rowBottom] = (fill_arg);                                             \
            }                                                                                      \
        } else {                                                                                   \
            blockY = (wrap_arg) ? BgTilemap_DivideBy32(Mod(y, (h2_arg))) : BG_TILEMAP_BLOCK(y);    \
            by = blockY * (pitch_arg);                                                             \
            y = y & 31;                                                                            \
            ymeta = (y >> 1) << 4;                                                                 \
            rowTop = y << 5;                                                                       \
            rowBottom = (y + 1) << 5;                                                              \
            for (i = (i0_arg), (advance_arg); i < (i1_arg); i++) {                                 \
                x = (ox_arg) + i;                                                                  \
                if ((check_arg) && (x < 0 || x >= (w2_arg))) {                                     \
                    x = x & 31;                                                                    \
                    (out_arg)[x + rowTop] = (fill_arg);                                            \
                    (out_arg)[x + rowBottom] = (fill_arg);                                         \
                    continue;                                                                      \
                }                                                                                  \
                bx = (wrap_arg)    ? BgTilemap_DivideBy32(Mod(x, (w2_arg)))                        \
                     : (check_arg) ? x >> 5                                                        \
                                   : BG_TILEMAP_BLOCK(x);                                          \
                page = (bx + by) << 8;                                                             \
                x = x & 31;                                                                        \
                page = (src_arg)[page + (x >> 1) + ymeta];                                         \
                BgTilemap_DrawRowCell((out_arg), (tiles_arg), page, x, rowTop, rowBottom);         \
            }                                                                                      \
        }                                                                                          \
    }

/* Tiles k = 0, 2, ..., 30 of the column at map tile x, origin oy, for k in [k0, k1). */
// Keep the edge row coordinate and output phases in their observed registers.
#define BG_TILEMAP_DRAW_EDGE_ROW(out_arg, src_arg, tiles_arg, pitch_arg, w2_arg, h2_arg, ox_arg,   \
                                 row_arg, i0_arg, i1_arg, wrap_arg, check_arg, fill_arg,           \
                                 advance_arg)                                                      \
    {                                                                                              \
        register s32 y asm("r3") = ((row_arg));                                                    \
        register s32 x asm("r4");                                                                  \
        register u32 work asm("r0");                                                               \
        s32 by, bx, ymeta, blockY, rowTop, rowBottom, page;                                        \
        if ((check_arg) && (y < 0 || y >= (h2_arg))) {                                             \
            y = y & 31;                                                                            \
            rowTop = y << 5;                                                                       \
            work = y + 1;                                                                          \
            rowBottom = work << 5;                                                                 \
            for (i = (i0_arg), (advance_arg); i < (i1_arg); i++) {                                 \
                x = ((ox_arg) + i) & 31;                                                           \
                work = ((x + rowTop) * sizeof(u16)) + (u32)(out_arg);                              \
                *(u16 *)work = (fill_arg);                                                         \
                work = ((x + rowBottom) * sizeof(u16)) + (u32)(out_arg);                           \
                *(u16 *)work = (fill_arg);                                                         \
            }                                                                                      \
        } else {                                                                                   \
            blockY = (wrap_arg) ? BgTilemap_DivideBy32(Mod(y, (h2_arg))) : BG_TILEMAP_BLOCK(y);    \
            by = blockY * (pitch_arg);                                                             \
            y = y & 31;                                                                            \
            ymeta = (y >> 1) << 4;                                                                 \
            rowTop = y << 5;                                                                       \
            work = y + 1;                                                                          \
            rowBottom = work << 5;                                                                 \
            for (i = (i0_arg), (advance_arg); i < (i1_arg); i++) {                                 \
                x = (ox_arg) + i;                                                                  \
                if ((check_arg) && (x < 0 || x >= (w2_arg))) {                                     \
                    x = x & 31;                                                                    \
                    work = ((x + rowTop) * sizeof(u16)) + (u32)(out_arg);                          \
                    *(u16 *)work = (fill_arg);                                                     \
                    work = ((x + rowBottom) * sizeof(u16)) + (u32)(out_arg);                       \
                    *(u16 *)work = (fill_arg);                                                     \
                    continue;                                                                      \
                }                                                                                  \
                bx = (wrap_arg)    ? BgTilemap_DivideBy32(Mod(x, (w2_arg)))                        \
                     : (check_arg) ? x >> 5                                                        \
                                   : BG_TILEMAP_BLOCK(x);                                          \
                page = (bx + by) << 8;                                                             \
                x = x & 31;                                                                        \
                page = (src_arg)[page + (x >> 1) + ymeta];                                         \
                BgTilemap_DrawRowCell((out_arg), (tiles_arg), page, x, rowTop, rowBottom);         \
            }                                                                                      \
        }                                                                                          \
    }

/* Tiles k = 0, 2, ..., 30 of the column at map tile x, origin oy, for k in [k0, k1). */
#define BG_TILEMAP_DRAW_COLUMN(out_arg, src_arg, tiles_arg, pitch_arg, w2_arg, h2_arg, column_arg, \
                               oy_arg, k0_arg, k1_arg, wrap_arg, check_arg, fill_arg)              \
    {                                                                                              \
        s32 x = ((column_arg));                                                                    \
        struct TilemapBlockIndex blockIndex;                                                       \
        s32 y, by, bx, odd, ymeta, page, parity;                                                   \
        if ((check_arg) && (x < 0 || x >= (w2_arg))) {                                             \
            x = x & 31;                                                                            \
            for (k = (k0_arg); k < (k1_arg); k += 2) {                                             \
                y = ((oy_arg) + k) & 31;                                                           \
                (out_arg)[x + (y << 5)] = (fill_arg);                                              \
                (out_arg)[x + ((y + 1) << 5)] = (fill_arg);                                        \
            }                                                                                      \
        } else {                                                                                   \
            blockIndex = BgTilemap_GetBlockIndex((wrap_arg) ? Mod(x, (w2_arg)) : x);               \
            bx = blockIndex.value;                                                                 \
            x = x & 31;                                                                            \
            odd = x >> 1;                                                                          \
            for (k = (k0_arg), parity = (check_arg) ? x & 1 : 0; k < (k1_arg); k += 2) {           \
                y = (oy_arg) + k;                                                                  \
                if ((check_arg) && (y < 0 || y >= (h2_arg))) {                                     \
                    y = y & 31;                                                                    \
                    (out_arg)[x + (y << 5)] = (fill_arg);                                          \
                    (out_arg)[x + ((y + 1) << 5)] = (fill_arg);                                    \
                    continue;                                                                      \
                }                                                                                  \
                by = (wrap_arg)    ? BgTilemap_DivideBy32(Mod(y, (h2_arg)))                        \
                     : (check_arg) ? y >> 5                                                        \
                                   : BG_TILEMAP_BLOCK(y);                                          \
                page = (bx + by * (pitch_arg)) << 8;                                               \
                y = y & 31;                                                                        \
                ymeta = (y >> 1) << 4;                                                             \
                page = (src_arg)[page + odd + ymeta];                                              \
                if (!(check_arg))                                                                  \
                    BgTilemap_DrawUnboundedColumn((out_arg), (tiles_arg), page, x, y);             \
                else                                                                               \
                    BgTilemap_DrawBoundedColumn((out_arg), (tiles_arg), page, x, y, parity);       \
            }                                                                                      \
        }                                                                                          \
    }

/* Redraw the exposed strips of a small move, or the whole window of a large one. */
// Keep the ring mask cached while parity uses the loop scratch register.
#define BG_TILEMAP_DRAW_BOUNDED_COLUMN(out_arg, src_arg, tiles_arg, pitch_arg, w2_arg, h2_arg,     \
                                       column_arg, oy_arg, k0_arg, k1_arg, wrap_arg, check_arg,    \
                                       fill_arg)                                                   \
    {                                                                                              \
        s32 x = ((column_arg));                                                                    \
        struct TilemapBlockIndex blockIndex;                                                       \
        s32 y, by, bx, odd, ymeta, page, parity;                                                   \
        register s32 ringMask asm("r10");                                                          \
        if ((check_arg) && (x < 0 || x >= (w2_arg))) {                                             \
            x = x & 31;                                                                            \
            for (k = (k0_arg); k < (k1_arg); k += 2) {                                             \
                y = ((oy_arg) + k) & 31;                                                           \
                (out_arg)[x + (y << 5)] = (fill_arg);                                              \
                (out_arg)[x + ((y + 1) << 5)] = (fill_arg);                                        \
            }                                                                                      \
        } else {                                                                                   \
            blockIndex = BgTilemap_GetBlockIndex((wrap_arg) ? Mod(x, (w2_arg)) : x);               \
            bx = blockIndex.value;                                                                 \
            x = x & 31;                                                                            \
            odd = x >> 1;                                                                          \
            k = (k0_arg);                                                                          \
            ringMask = 31;                                                                         \
            asm("" : "+r"(ringMask));                                                              \
            parity = x & 1;                                                                        \
            for (; k < (k1_arg); k += 2) {                                                         \
                y = (oy_arg) + k;                                                                  \
                if ((check_arg) && (y < 0 || y >= (h2_arg))) {                                     \
                    y = y & ringMask;                                                              \
                    (out_arg)[x + (y << 5)] = (fill_arg);                                          \
                    (out_arg)[x + ((y + 1) << 5)] = (fill_arg);                                    \
                    continue;                                                                      \
                }                                                                                  \
                by = (wrap_arg)    ? BgTilemap_DivideBy32(Mod(y, (h2_arg)))                        \
                     : (check_arg) ? y >> 5                                                        \
                                   : BG_TILEMAP_BLOCK(y);                                          \
                page = (bx + by * (pitch_arg)) << 8;                                               \
                y = y & ringMask;                                                                  \
                ymeta = (y >> 1) << 4;                                                             \
                page = (src_arg)[page + odd + ymeta];                                              \
                if (!(check_arg))                                                                  \
                    BgTilemap_DrawUnboundedColumn((out_arg), (tiles_arg), page, x, y);             \
                else                                                                               \
                    BgTilemap_DrawBoundedColumn((out_arg), (tiles_arg), page, x, y, parity);       \
            }                                                                                      \
        }                                                                                          \
    }

/* Redraw the exposed strips of a small move, or the whole window of a large one. */
#define BG_TILEMAP_REDRAW(out_arg, src_arg, tiles_arg, pitch_arg, w2_arg, h2_arg, ox_arg, oy_arg,  \
                          dx_arg, dy_arg, wrap_arg)                                                \
    {                                                                                              \
        s32 start, limit;                                                                          \
        if (!((u32)((dx_arg) + 1) <= 2 && (dy_arg) <= 2 && (dy_arg) >= -2)) {                      \
                                                                                                   \
            for (k = 0; k < 32;)                                                                   \
                BG_TILEMAP_DRAW_ROW((out_arg), (src_arg), (tiles_arg), (pitch_arg), (w2_arg),      \
                                    (h2_arg), (ox_arg), (oy_arg) + k, 0, 32, (wrap_arg), 0, 0,     \
                                    k += 2);                                                       \
        } else {                                                                                   \
            if ((dy_arg) != 0) {                                                                   \
                s32 start, limit;                                                                  \
                if ((dy_arg) > 0) {                                                                \
                    start = 32 - (dy_arg);                                                         \
                    limit = 32;                                                                    \
                } else {                                                                           \
                    start = 0;                                                                     \
                    limit = -(dy_arg);                                                             \
                }                                                                                  \
                for (k = start; k < limit;)                                                        \
                    BG_TILEMAP_DRAW_ROW((out_arg), (src_arg), (tiles_arg), (pitch_arg), (w2_arg),  \
                                        (h2_arg), (ox_arg), (oy_arg) + k, 0, 32, (wrap_arg), 0, 0, \
                                        k += 2);                                                   \
            }                                                                                      \
            if ((dx_arg) != 0) {                                                                   \
                s32 start, limit;                                                                  \
                if ((dx_arg) > 0) {                                                                \
                    start = 32 - (dx_arg);                                                         \
                    limit = 32;                                                                    \
                } else {                                                                           \
                    start = 0;                                                                     \
                    limit = -(dx_arg);                                                             \
                }                                                                                  \
                for (i = start; i < limit; i++)                                                    \
                    BG_TILEMAP_DRAW_COLUMN((out_arg), (src_arg), (tiles_arg), (pitch_arg),         \
                                           (w2_arg), (h2_arg), (ox_arg) + i, (oy_arg), 0, 32,      \
                                           (wrap_arg), 0, 0);                                      \
            }                                                                                      \
        }                                                                                          \
    }

void BgGfx_LoadTilemap(u32 layer, s32 ox, s32 oy, u32 screenX, u32 screenY, u16 *src)
{
    struct BgTilemapLayer *L = &gBgRecords[layer];
    s32 dx, dy, w2, h2, lx, ly, pitch, i, k;
    u16 *out;
    u8 *tiles;
    s32 fill;

    dx = ox - L->tileX;
    dy = oy - L->tileY;
    L->tileX = ox;
    L->tileY = oy;
    L->screenX = screenX;
    L->screenY = screenY;
    if (dx == 0 && dy == 0)
        return;

    out = L->output;
    if (src == NULL)
        src = L->map;
    tiles = L->tiles;
    w2 = L->mapW * 2;
    h2 = L->mapH * 2;
    lx = w2 - 32;
    ly = h2 - 32;
    pitch = L->pitchField >> 4;

    if (L->mode != 1) {
        if (ox < 0 || oy < 0 || ox >= lx || oy >= ly) {
            if (L->mode == 2)
                fill = *(u16 *)(tiles + ((u32)src[0] << 1));
            else
                fill = 0;
            if (!((u32)(dx + 1) <= 2 && dy <= 2 && dy >= -2)) {
                for (k = 0; k < 32;)
                    BG_TILEMAP_DRAW_ROW(out, src, tiles, pitch, w2, h2, ox, oy + k, 0, 32, 0, 1,
                                        fill, k += 2);
            } else {
                if (dx != 0) {
                    i = 0;
                    if (dx > 0)
                        i = 31;
                    BG_TILEMAP_DRAW_BOUNDED_COLUMN(out, src, tiles, pitch, w2, h2, ox + i, oy, 0,
                                                   32, 0, 1, fill);
                }
                if (dy != 0) {
                    k = 0;
                    if (dy > 0)
                        k = 30;
                    BG_TILEMAP_DRAW_EDGE_ROW(out, src, tiles, pitch, w2, h2, ox, oy + k, 0, 32, 0,
                                             1, fill, (void)0);
                }
            }
        } else {
            BG_TILEMAP_REDRAW(out, src, tiles, pitch, w2, h2, ox, oy, dx, dy, 0);
        }
    } else {
        ox %= w2;
        oy %= h2;
        if (ox < 0)
            ox += w2;
        if (oy < 0)
            oy += h2;
        BG_TILEMAP_REDRAW(out, src, tiles, pitch, w2, h2, ox, oy, dx, dy, 1);
    }
}
