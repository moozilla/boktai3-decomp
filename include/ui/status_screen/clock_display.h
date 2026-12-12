#ifndef GUARD_CLOCK_DISPLAY_H
#define GUARD_CLOCK_DISPLAY_H

#include "engine/video/render.h"
#include "system/clock/sun_clock_state.h"

#include "ui/status_screen/numeric_overlay.h"
#include "ui/status_screen/status_screen.h"

enum ClockDisplayScreen { CLOCK_STATUS, CLOCK_OVERLAY };

static inline u16 *ClockDisplay_Tile(enum ClockDisplayScreen screen, u32 x)
{
    if (screen == CLOCK_OVERLAY)
        return NumericOverlay_GetTileMapPtr(0, x, 15);
    return StatusScreen_GetTilePtr(0, x, 15);
}

static inline void ClockDisplay_DrawCountdown(const struct SunClock *clock,
                                              enum ClockDisplayScreen screen)
{
    int digits[2];
    u16 *dst;
    int row, col, labelWidth, firstTile;
    u32 hours, minutes;

    if (!clock)
        return;

    /* The first label is common. Count down to the next sunrise or sunset. */
    if (clock->phase == SUN_PHASE_PRE_SUNRISE || clock->phase == SUN_PHASE_POST_SUNSET ||
        clock->phase == SUN_PHASE_NIGHT) {
        dst = ClockDisplay_Tile(screen, 4);
        hours = clock->spanAHour;
        minutes = clock->spanAMinute;
    } else {
        dst = ClockDisplay_Tile(screen, 4);
        hours = clock->spanBHour;
        minutes = clock->spanBMinute;
    }
    for (row = 0; row < 2; row++) {
        firstTile = 0x6a;
        for (col = 0; col < 4; col++)
            dst[col] = ((row << 4) + firstTile + col) | 0xD000;
        dst += gBgRecords[0].width * 2;
    }

    /* The two event labels occupy different rows of the same tileset. */
    dst = ClockDisplay_Tile(screen, 8);
    if (clock->phase == SUN_PHASE_PRE_SUNRISE || clock->phase == SUN_PHASE_POST_SUNSET ||
        clock->phase == SUN_PHASE_NIGHT) {
        labelWidth = 2;
        firstTile = 0x6e;
    } else {
        labelWidth = 2;
        firstTile = 0x4e;
    }
    for (row = 0; row < 2; row++) {
        for (col = 0; col < labelWidth; col++)
            dst[col] = ((row << 4) + firstTile + col) | 0xD000;
        dst += gBgRecords[0].width * 2;
    }

    digits[0] = Div(hours, 10);
    digits[1] = hours - digits[0] * 10;
    dst = ClockDisplay_Tile(screen, 16);
    for (row = 0; row < 2; row++) {
        for (col = 0; col < 2; col++) {
            u16 *out = &dst[col];
            int tile = digits[col] + 0x60;
            *out = ((row << 4) + tile) | 0xD000;
        }
        dst += gBgRecords[0].width * 2;
    }

    digits[0] = Div(minutes, 10);
    digits[1] = minutes - digits[0] * 10;
    dst = ClockDisplay_Tile(screen, 22);
    for (row = 0; row < 2; row++) {
        for (col = 0; col < 2; col++) {
            u16 *out = &dst[col];
            int tile = digits[col] + 0x60;
            *out = ((row << 4) + tile) | 0xD000;
        }
        dst += gBgRecords[0].width * 2;
    }
}

#endif
