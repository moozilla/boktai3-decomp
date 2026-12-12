#ifndef GUARD_CLOCK_DISPLAY_H
#define GUARD_CLOCK_DISPLAY_H

#include "engine/video/render.h"
#include "system/clock/sun_clock_state.h"

/* Both displays use the same graphics but have separate tilemap accessors.
 * Include this after defining ClockDisplay_GetTile for the current screen. */

static inline void ClockDisplay_DrawCountdown(const struct SunClock *clock)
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
        dst = ClockDisplay_GetTile(0, 4, 15);
        hours = clock->spanAHour;
        minutes = clock->spanAMinute;
    } else {
        dst = ClockDisplay_GetTile(0, 4, 15);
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
    dst = ClockDisplay_GetTile(0, 8, 15);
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
    dst = ClockDisplay_GetTile(0, 16, 15);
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
    dst = ClockDisplay_GetTile(0, 22, 15);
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
