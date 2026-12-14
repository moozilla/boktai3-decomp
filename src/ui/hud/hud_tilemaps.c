#include "ui/hud/scene_hud_map.h"
#include "engine/video/render.h"
#include "ui/pause/scene_hud_display.h"
#include "system/clock/sun_clock.h"
#include "ui/widgets/scene_input_panel.h"

u16 *SceneHud_GetMapCell(u32 layerIndex, u32 x, u32 y)
{
    struct BackgroundLayer *layer = &gBgRecords[layerIndex];
    u8 *base = (u8 *)layer->map;
    return (u16 *)(base + ((x & 31) << 1) + ((y & 31) << 6));
}

void SceneHud_FillDigitBacking(u32 x, u32 y, s32 count)
{
    u16 *cell = SceneHud_GetMapCell(0, x, y);

    for (; count > 0; count--)
        *cell++ = 0xF001;
}

void SceneHud_FillEmptyDigitRow(u32 x, u32 y, s32 count)
{
    u16 *cell = SceneHud_GetMapCell(0, x, y);

    for (; count > 0; count--)
        *cell++ = 0xF020;
}

static inline void DrawDecimalDigits(u16 *cell, s32 value, s32 divisor, s32 style)
{
    s32 base = (style << 4) + 0x21;
    while (divisor > 0) {
        s32 digit = Div(value, divisor);
        u32 glyph = (u16)(digit + base);

        *cell++ = glyph | 0xF000;
        value -= digit * divisor;
        divisor = Div(divisor, 10);
    }
}

void SceneHud_DrawDecimal(s32 value, s32 divisor, u32 x, u32 y, s32 style)
{
    DrawDecimalDigits(SceneHud_GetMapCell(0, x, y), value, divisor, style);
}

/* The first highlighted cell of the centered meter, by count - 1. */
const u8 gSceneHudMeterStartByCount[] = {4, 3, 3, 2, 2, 1, 1, 0};
const u16 gSceneHudMeterFilledTiles[] = {0xF0C3, 0xF0C3, 0xF0C3, 0xF0C3,
                                         0xF0C3, 0xF0C3, 0xF0C3, 0xF0C5};
const u16 gSceneHudMeterEmptyTiles[] = {0xF0C7, 0xF0C7, 0xF0C7, 0xF0C7,
                                        0xF0C7, 0xF0C7, 0xF0C7, 0xFCC8};

void SceneHud_DrawCenteredMeter(s32 count)
{
    u16 *cell = SceneHud_GetMapCell(0, 5, 2);
    s32 i = 0;
    s32 start = gSceneHudMeterStartByCount[count - 1];
    s32 end = start + count;
    const u16 *empty = gSceneHudMeterEmptyTiles;
    u32 offset = 0;
    const u16 *selected = gSceneHudMeterFilledTiles;
    do {
        if (i >= start && i < end) {
            *cell++ = *(const u16 *)(offset + (u32)selected);
            empty++;
        } else {
            *cell++ = *empty;
            empty++;
        }
        offset += 2;
        i++;
    } while (i <= 7);
}

void SceneHud_DrawClock(u32 mode)
{
    u16 *output = SceneHud_GetMapCell(0, 20, 0);
    if (mode == 0) {
        *output++ = 0xF0BD;
        *output++ = 0xF0B1;
        *output++ = 0xF0BB;
        SceneHud_DrawDecimal(SunClock_GetBaseHour(), 10, 24, 0, 0);
        SceneHud_DrawDecimal(SunClock_GetBaseMinute(), 10, 27, 0, 0);
    } else if (mode == 1) {
        *output++ = 0xF07C;
        *output++ = 0xF07D;
        *output++ = 0xF07E;
        SceneHud_DrawDecimal(gSunClock.hourA, 10, 24, 0, 0);
        SceneHud_DrawDecimal(gSunClock.minuteA, 10, 27, 0, 0);
    } else {
        *output++ = 0xF07C;
        *output++ = 0xF07D;
        *output++ = 0xF07F;
        SceneHud_DrawDecimal(gSunClock.hourB, 10, 24, 0, 0);
        SceneHud_DrawDecimal(gSunClock.minuteB, 10, 27, 0, 0);
    }
}

void SceneHud_DrawNumericStatus(u32 mode)
{
    u16 *output = SceneHud_GetMapCell(0, 20, 1);
    if (mode == 0) {
        *output++ = 0xF0C0;
        *output++ = 0xF0BB;
        *output++ = 0xF0B2;
        output[0] = 0xF061;
        output[1] = 0xF001;
        SceneHud_DrawDecimal(gGameState->solarBankBalance, 10000, 24, 1, 0);
    } else if (mode == 1) {
        *output++ = 0xF0BA;
        *output++ = 0xF0D0;
        *output++ = 0xF0BB;
        output[0] = 0xF061;
        output[1] = 0xF020;
        SceneHud_DrawDecimal(gGameState->darkLoanBalance, 10000, 24, 1, 1);
    } else {
        *output++ = 0xF0B5;
        *output++ = 0xF0B6;
        *output++ = 0xF0BB;
        output[0] = 0xF0BF;
        output[1] = 0xF061;
        SceneHud_DrawDecimal(gGameState->carriedSoll, 10000, 24, 1, 0);
    }
}

void SceneHud_SetKeyframePaletteBank(struct AnimSprite *target, u32 bank)
{
    target->paletteBank = bank;
    target->palette = (u16 *)(gPaletteBankData + (target->paletteBank << 5));
}

/* SceneHud_UpdateFeaturePalettes: Sets up to three animSprite palette banks to 0x374 or 0x373 according to owner flag masks 4/8/16; preserves the existing provisional alias */

void SceneHud_UpdateFeaturePalettes(const void *owner, struct AnimSprite *first,
                                    struct AnimSprite *second, struct AnimSprite *third)
{
    if (first) {
        if (SceneInput_TestGridFlags(owner, 4))
            SceneHud_SetKeyframePaletteBank(first, 0x374);
        else
            SceneHud_SetKeyframePaletteBank(first, 0x373);
    }
    if (second) {
        if (SceneInput_TestGridFlags(owner, 8))
            SceneHud_SetKeyframePaletteBank(second, 0x374);
        else
            SceneHud_SetKeyframePaletteBank(second, 0x373);
    }
    if (third) {
        if (SceneInput_TestGridFlags(owner, 16))
            SceneHud_SetKeyframePaletteBank(third, 0x374);
        else
            SceneHud_SetKeyframePaletteBank(third, 0x373);
    }
}

void SceneHud_ShowFourDigits(struct SceneInputPanel *parent, const struct ContactPosition *position,
                             s32 value, u32 label)
{
    void *resource = &parent->widgetResource;
    struct AnimSprite *animSprite = &parent->sprites[SCENE_PANEL_NUMBER_LABEL];
    s32 digits[4];
    s32 i;

    animSprite->flags &= ~1;
    animSprite->position = *position;
    Anim_LoadKeyframe(animSprite, resource, (u16)(label + 0xA8), 1);
    animSprite = &parent->sprites[SCENE_PANEL_NUMBER_DIGITS];
    digits[0] = Div(value, 1000);
    value -= digits[0] * 1000;
    digits[1] = Div(value, 100);
    value -= digits[1] * 100;
    digits[2] = Div(value, 10);
    value -= digits[2] * 10;
    digits[3] = value;
    for (i = 0; i < 4; i++) {
        animSprite->flags &= ~1;
        Anim_LoadKeyframe(animSprite, resource, (u16)(digits[i] + 0xAA), 1);
        animSprite->position = *position;
        animSprite->position.x += i * 6;
        animSprite++;
    }
}

void SceneHud_HideFourDigits(struct SceneInputPanel *parent)
{
    struct AnimSprite *animSprite = &parent->sprites[SCENE_PANEL_NUMBER_LABEL];
    s32 i;

    for (i = 0; i < 5; i++) {
        animSprite->flags |= 1;
        animSprite++;
    }
}
