#include "global.h"
#include "render.h"
// MATCHING_CONCESSION: register-pinning
// Scroll the tilemap and draw newly exposed columns.
struct TilemapPanel {
    u8 pad0[0x3c];
    s32 atEnd;
    s32 drawnX;
    s32 scrollX;
    s32 scrollY;
    u8 pad4c[8];
    s32 width;
};
struct BgScroll {
    u8 pad[0x80];
    u16 x;
};
s32 Mod(s32, s32);
void TilemapPanel_DrawRegion(struct TilemapPanel *, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32);
#define DRAW_REGION(panel, column, row, left, top, right, bottom, width, height, offset, firstRow) \
    do {                                                                                           \
        TilemapPanel_DrawRegion(panel, column, row, left, top, right, bottom, width, height,       \
                                offset, firstRow);                                                 \
    } while (0)
#define DRAW_COLUMN(panel, column, cell, row, width, offset)                                       \
    do {                                                                                           \
        s32 cell_ = (cell);                                                                        \
        s32 row_ = (row);                                                                          \
        DRAW_REGION(panel, column, 0, cell_, row_, cell_ + 1, 1, width, 20, offset, row_);         \
    } while (0)

#define DRAW_COLUMN_AND_ADVANCE(panel, column, cell, row, width, offset)                           \
    do {                                                                                           \
        DRAW_COLUMN(panel, column, cell, row, width, offset);                                      \
        (cell)++;                                                                                  \
    } while (0)

// The SF bit-view keeps the address hint through agbcc copy propagation.
// It performs no floating-point conversion.
union PanelPointerBits {
    struct TilemapPanel *panel;
    float value;
};
void sub_08110C9C(struct TilemapPanel *p)
{
    s32 *scroll = &p->scrollX;
    s32 offset;
    s32 top;
    s32 sx;
    s32 right;
    s32 limit;
    s32 diff;
    s32 next;
    s32 x0;
    s32 col;
    s32 cellWidth;
    s32 tileX;
    register s32 phase asm("r0");
    register s32 boundary asm("r4");
    register s32 aligned asm("r0");
    register float owner asm("r1");
    union PanelPointerBits bits;
    sx = Mod(p->scrollX, 256);
    Mod(scroll[1], 256);
    (*(struct BgScroll *)gBgRecords).x = sx;
    limit = scroll[4] - 12;
    right = p->scrollX + 240;
    diff = p->drawnX - right;
    if (diff < 8) {
        tileX = p->scrollX >> 5;
        next = p->drawnX + 7;
        if (tileX > limit) {
            next = p->drawnX;
            p->atEnd = 1;
        }
    } else
        next = p->drawnX;
    if (next == p->drawnX)
        return;
    x0 = next >> 5;
    col = (next & 0xff) >> 3;
    if (diff < 0) {
        cellWidth = 2;
        next += 9;
    } else
        cellWidth = 1;
    phase = 3;
    phase &= col;
    switch (phase) {
        default:
            boundary = next;
            break;

        case 0:
            offset = 0;
            top = 0;
            DRAW_COLUMN(p, col, x0, top, cellWidth, offset);
            boundary = next;
            break;

        case 1:
            offset = 1;
            top = 0;
            DRAW_COLUMN(p, col, x0, top, cellWidth, offset);
            boundary = next;
            break;

        case 2:
            offset = 2;
            top = 0;
            DRAW_COLUMN(p, col, x0, top, cellWidth, offset);
            boundary = next;
            break;

        case 3:
            offset = 3;
            top = 0;
            if (cellWidth == 1) {
                DRAW_COLUMN(p, col, x0, top, cellWidth, offset);
                boundary = next;
                break;
            } else {
                cellWidth = 1;
                DRAW_COLUMN_AND_ADVANCE(p, col, x0, top, cellWidth, offset);
                DRAW_COLUMN(p, (col + 1) & 31, x0, top, cellWidth, top);
                boundary = next;
                break;
            }
    }

    aligned = (boundary >> 3) << 3;
    bits.panel = p;
    owner = bits.value;
    bits.value = owner;
    bits.panel->drawnX = aligned;
}
