#include "system/clock/sun_clock_state.h"
#include "global.h"
#include "gba/io_reg.h"
#include "engine/video/palette_pulse.h"
#include "ui/title/date_menu.h"
#include "engine/input.h"
#include "ui/menu_parameters.h"
#include "engine/video/render.h"

void DateMenu_HideAnimations(struct DateMenu *p)
{
    s32 i;
    for (i = 0; i < 12; i++)
        p->digits[i].flags |= 1;
    p->widgets[3].flags |= 1;
    p->widgets[2].flags |= 1;
    p->widgets[1].flags |= 1;
    p->widgets[0].flags |= 1;
}

static const struct ContactPosition sDateMenuDigitPositions[12] = {
    {48, 64},  {56, 64},  {64, 64}, {72, 64}, {112, 64}, {120, 64},
    {160, 64}, {168, 64}, {80, 96}, {88, 96}, {128, 96}, {136, 96}};

s32 AnimSprite_InitLinked(u8 *, void *, u16, u32, u8, u8, u8, const struct ContactPosition *);

void DateMenu_InitializeDigitWidgets(struct DateMenu *menu)
{
    struct ContactPosition pos[12];
    s32 i;
    memcpy(pos, sDateMenuDigitPositions, sizeof(pos));
    for (i = 0; i < 12; i++) {
        AnimSprite_InitLinked((u8 *)&menu->digits[i], menu->widgets[0].resource, 0, 0x30, 0, 0, 0,
                              &pos[i]);
        menu->digits[i].flags |= 1;
    }
    menu->year = 0;
    menu->month = 0;
    menu->day = 0;
    menu->hour = 0;
    menu->minute = 0;
}

s32 SunClock_GetPackedDate(void);

s32 SunClock_GetBaseHour(void);

s32 SunClock_GetBaseMinute(void);

void DateMenu_LoadCurrentDate(struct DateMenu *p)
{
    s32 v;
    s32 i;
    v = SunClock_GetPackedDate() >> 16;
    p->year = ((u32)v >> 12) * 1000 + ((u32)(v & 0xf00) >> 8) * 100 + ((u32)(v & 0xf0) >> 4) * 10 +
              (v & 0xf);
    v = (SunClock_GetPackedDate() & 0xff00) >> 8;
    p->month = ((u32)v >> 4) * 10 + (v & 0xf);
    v = SunClock_GetPackedDate() & 0xff;
    p->day = ((u32)v >> 4) * 10 + (v & 0xf);
    p->hour = SunClock_GetBaseHour();
    p->minute = SunClock_GetBaseMinute();
    for (i = 0; i < 12; i++)
        p->digits[i].flags &= ~1;
}

struct Rect16 {
    s16 x, y, z, w;
};

void Menu_SetTextRect(void *, void *);

void DateMenu_UpdateCursor(struct DateMenu *p)
{
    struct Rect16 r;
    p->widgets[1].flags |= 1;
    p->widgets[2].flags &= ~1;
    switch (p->selection) {
        case 0:
            r.x = 0;
            r.y = 0;
            p->widgets[1].flags &= ~1;
            p->widgets[2].flags |= 1;
            Menu_SetTextRect(&p->widgets[1], &r);
            break;
        case 1:
            r.x = 0;
            r.y = 0;
            Menu_SetTextRect(&p->widgets[2], &r);
            break;
        case 2:
            r.x = 0x30;
            r.y = 0;
            Menu_SetTextRect(&p->widgets[2], &r);
            break;
        case 3:
            r.x = -0x20;
            r.y = 0x20;
            Menu_SetTextRect(&p->widgets[2], &r);
            break;
        case 4:
            r.x = 0x10;
            r.y = 0x20;
            Menu_SetTextRect(&p->widgets[2], &r);
            break;
    }
}

/* DateMenu_UpdateDigits: redraws the year/month/day/hour/minute digit animations whose value changed and clamps the day to the month length */

s32 Mod(s32, s32);

s32 Div(s32, s32);

s32 Anim_LoadKeyframe(void *anim, void *data, u32 index, u32 mode);

s32 Clock_DaysInMonth(s32 year, s32 month);

/* Tentative clock-setting layout of the AnimPanel task. */

void DateMenu_UpdateDigits(struct DateMenu *p)
{
    s32 v, i;
    struct AnimSprite *digits;

    if (p->year != p->oldYear) {
        digits = p->digits;
        v = p->year;
        for (i = 0; i <= 3; i++) {
            Anim_LoadKeyframe(&digits[3 - i], &p->digitResource, (u16)Mod(v, 10), 0);
            v = Div(v, 10);
        }
    }
    if (p->month != p->oldMonth) {
        digits = p->digits + 4;
        v = p->month;
        for (i = 0; i <= 1; i++) {
            Anim_LoadKeyframe(&digits[1 - i], &p->digitResource, (u16)Mod(v, 10), 0);
            v = Div(v, 10);
        }
    }
    if (p->year != p->oldYear || p->month != p->oldMonth) {
        v = Clock_DaysInMonth(p->year, p->month);
        if (p->day > v)
            p->day = v;
    }
    if (p->day != p->oldDay) {
        digits = p->digits + 6;
        v = p->day;
        for (i = 0; i <= 1; i++) {
            Anim_LoadKeyframe(&digits[1 - i], &p->digitResource, (u16)Mod(v, 10), 0);
            v = Div(v, 10);
        }
    }
    if (p->hour != p->oldHour) {
        digits = p->digits + 8;
        v = p->hour;
        for (i = 0; i <= 1; i++) {
            Anim_LoadKeyframe(&digits[1 - i], &p->digitResource, (u16)Mod(v, 10), 0);
            v = Div(v, 10);
        }
    }
    if (p->minute != p->oldMinute) {
        digits = p->digits + 10;
        v = p->minute;
        for (i = 0; i <= 1; i++) {
            Anim_LoadKeyframe(&digits[1 - i], &p->digitResource, (u16)Mod(v, 10), 0);
            v = Div(v, 10);
        }
    }
}

/* DateMenu_HandleClockInput: up/down (with hold repeat) changes the selected year/month/day/hour/minute field with wraparound, then refreshes the digit animations */

void Sound_PlaySong(u32);

void DateMenu_UpdateDigits(struct DateMenu *);

/* Tentative clock-setting layout of the AnimPanel task. */

enum { CLOCK_DIR_NONE, CLOCK_DIR_UP, CLOCK_DIR_DOWN };

void DateMenu_HandleClockInput(struct DateMenu *p)
{
    s32 dir = CLOCK_DIR_NONE;
    s32 days;

    if (gPadState[0].pressed & DPAD_UP) {
        dir = CLOCK_DIR_UP;
    } else if (gPadState[0].pressed & DPAD_DOWN) {
        dir = CLOCK_DIR_DOWN;
    } else if (gPadState[0].held & (DPAD_UP | DPAD_DOWN)) {
        if (++p->repeatTimer > 14 && Mod(p->repeatTimer, 5) == 0) {
            if (gPadState[0].held & DPAD_UP)
                dir = CLOCK_DIR_UP;
            else
                dir = CLOCK_DIR_DOWN;
        }
    } else {
        p->repeatTimer = 0;
    }

    switch (p->selection) {
        case 0:
            if (dir == CLOCK_DIR_UP) {
                if (p->year <= 2098) {
                    p->year++;
                    Sound_PlaySong(0x19A);
                }
            } else if (dir == CLOCK_DIR_DOWN) {
                if (p->year > 2000) {
                    p->year--;
                    Sound_PlaySong(0x19A);
                }
            }
            break;
        case 1:
            if (dir == CLOCK_DIR_UP) {
                if (p->month > 11)
                    p->month = 1;
                else
                    p->month++;
                Sound_PlaySong(0x19A);
            } else if (dir == CLOCK_DIR_DOWN) {
                if (p->month <= 1)
                    p->month = 12;
                else
                    p->month--;
                Sound_PlaySong(0x19A);
            }
            break;
        case 2:
            days = Clock_DaysInMonth(p->year, p->month);
            if (dir == CLOCK_DIR_UP) {
                if (p->day >= days)
                    p->day = 1;
                else
                    p->day++;
                Sound_PlaySong(0x19A);
            } else if (dir == CLOCK_DIR_DOWN) {
                if (p->day <= 1)
                    p->day = days;
                else
                    p->day--;
                Sound_PlaySong(0x19A);
            }
            break;
        case 3:
            if (dir == CLOCK_DIR_UP) {
                if (p->hour > 22)
                    p->hour = 0;
                else
                    p->hour++;
                Sound_PlaySong(0x19A);
            } else if (dir == CLOCK_DIR_DOWN) {
                if (p->hour <= 0)
                    p->hour = 23;
                else
                    p->hour--;
                Sound_PlaySong(0x19A);
            }
            break;
        case 4:
            if (dir == CLOCK_DIR_UP) {
                if (p->minute > 58)
                    p->minute = 0;
                else
                    p->minute++;
                Sound_PlaySong(0x19A);
            } else if (dir == CLOCK_DIR_DOWN) {
                if (p->minute <= 0)
                    p->minute = 59;
                else
                    p->minute--;
                Sound_PlaySong(0x19A);
            }
            break;
    }
    DateMenu_UpdateDigits(p);
}


void DateMenu_HandleClockInput(struct DateMenu *);

void SunClock_SetDateTime(s32, s32, s32, s32, s32, s32, s32);

void Time_CalculateSunriseSunset(s32, s32, s32);

void Menu_StartFadeOut(s32);

void DateMenu_UpdateCursor(struct DateMenu *);

void DateMenu_HideAnimations(struct DateMenu *);

void Script_Call(u32, void *);

void Task_Kill(void *);

void DateMenu_Update(struct DateMenu *p)
{
    switch (p->state) {
        case 2:
            break;
        case 0:
            p->oldYear = p->year;
            p->oldMonth = p->month;
            p->oldDay = p->day;
            p->oldHour = p->hour;
            p->oldMinute = p->minute;
            if (gPadState[0].pressed & DPAD_LEFT) {
                if (p->selection <= 0)
                    p->selection = 4;
                else
                    p->selection--;
                Sound_PlaySong(0xDC);
            } else if (gPadState[0].pressed & DPAD_RIGHT) {
                if (p->selection > 3)
                    p->selection = 0;
                else
                    p->selection++;
                Sound_PlaySong(0xDC);
            }
            DateMenu_HandleClockInput(p);
            if (gPadState[0].pressed & START_BUTTON) {
                Sound_PlaySong(0xDD);
                SunClock_SetDateTime(p->year, p->month, p->day, p->hour, p->minute, 0, 1);
                Time_CalculateSunriseSunset(0x23A666, 0x8BC000, 0);
                gSunClock.usedFallbackDate = 0;
                Menu_StartFadeOut(p->fadeShift);
                p->state = 1;
                p->result = 1;
            }
            DateMenu_UpdateCursor(p);
            Palette_UpdateHighlightPulse(&p->colors[12], p->pulseState);
            break;
        case 1:
            if (p->timer > (1 << p->fadeShift)) {
                DateMenu_HideAnimations(p);
                if (p->result == 0)
                    Script_Call(gDateMenuParameters.cancelProc, 0);
                else
                    Script_Call(gDateMenuParameters.confirmProc, 0);
                Task_Kill(p);
            }
            p->timer++;
            break;
    }
}

void Anim_Remove(void *);

/* Tentative panel family: four main animations and twelve small entries. */

void DateMenu_Destroy(struct DateMenu *p)
{
    s32 i;
    for (i = 0; i < 12; i++)
        Anim_Remove(&p->digits[i]);
    Anim_Remove(&p->widgets[3]);
    Anim_Remove(&p->widgets[2]);
    Anim_Remove(&p->widgets[1]);
    Anim_Remove(&p->widgets[0]);
}

void Bg_ClearTilemap(u32);

void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);

void *ScriptProc_Start(u32, u32);

void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, u32 *);

s32 ResourceHeader_Relocate(void *, void *);

void DateMenu_LoadCurrentDate(struct DateMenu *);

void DateMenu_UpdateDigits(struct DateMenu *);

void Menu_StartFadeIn(u32);

s32 DateMenu_Initialize(struct DateMenu *menu)
{
    void *resource;
    u32 layer;
    void *bg;
    menu->state = 0;
    menu->selection = 0;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    bg = ScriptProc_Start(0xC091, 0x3536);
    layer = 2;
    Bg_SetupLayers(2, 0, bg, 0, 0, 1, &layer);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    CpuSet((u8 *)ScriptProc_Start(0x92B3, 0x204) + 0x14, gBgPaletteBuffer, 0x100);

    resource = ScriptProc_Start(0xCB05, 0xE2AB);
    ResourceHeader_Relocate(menu->widgets[0].resource, resource);
    menu->digitResource = *(struct AnimSpriteResource *)menu->widgets[0].resource;
    AnimSprite_InitLinked((u8 *)&menu->widgets[0], menu->widgets[0].resource, 0x34, 0x10, 0, 0, 0,
                          NULL);
    ResourceHeader_Relocate(menu->widgets[1].resource, resource);
    AnimSprite_InitLinked((u8 *)&menu->widgets[1], menu->widgets[1].resource, 0x26, 0x10, 0, 0, 0,
                          NULL);
    ResourceHeader_Relocate(menu->widgets[2].resource, resource);
    AnimSprite_InitLinked((u8 *)&menu->widgets[2], menu->widgets[2].resource, 0x27, 0x10, 0, 0, 0,
                          NULL);
    menu->widgets[1].flags |= 1;
    menu->widgets[2].flags |= 1;
    menu->savedPalette = menu->widgets[1].palette;
    CpuSet(menu->savedPalette, menu->colors, 0x10);
    menu->widgets[1].palette = menu->colors;
    menu->widgets[2].palette = menu->colors;
    menu->widgets[1].paletteBank = 0xE000;
    menu->widgets[2].paletteBank = 0xE001;
    resource = ScriptProc_Start(0xCB05, 0x530D);
    ResourceHeader_Relocate(menu->widgets[3].resource, resource);
    AnimSprite_InitLinked((u8 *)&menu->widgets[3], menu->widgets[3].resource, 0x80, 0x10, 0, 0, 0,
                          NULL);
    DateMenu_InitializeDigitWidgets(menu);
    DateMenu_LoadCurrentDate(menu);
    DateMenu_UpdateDigits(menu);
    if (gDateMenuParameters.flag == 1)
        menu->fadeShift = 0;
    else
        menu->fadeShift = 3;
    Menu_StartFadeIn(menu->fadeShift);
    return 0;
}

s32 Script_SeekToKeyword(s32);

s32 Script_GetValue(void);

void DateMenu_SetParametersFromScript(void)
{
    if (Script_SeekToKeyword(0x6f))
        gDateMenuParameters.confirmProc = Script_GetValue();
    if (Script_SeekToKeyword(0x63))
        gDateMenuParameters.cancelProc = Script_GetValue();
    if (Script_SeekToKeyword(0x66))
        gDateMenuParameters.flag = Script_GetValue();
}

void *Task_Create(s32, s32);

void Task_SetCallbacks(void *, void *, void *);

void DateMenu_Update(struct DateMenu *);

void DateMenu_Destroy(struct DateMenu *);

void *DateMenu_Create(void)
{
    struct DateMenu *r = Task_Create(0xb, sizeof(struct DateMenu));
    if (r != 0) {
        Task_SetCallbacks(r, DateMenu_Update, DateMenu_Destroy);
        if (DateMenu_Initialize(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}
