#include "ui/title/name_entry.h"
#include "engine/video/palette_resource.h"
#include "gba/io_reg.h"
#include "engine/video/palette_pulse.h"
#include "system/game_state/game_state.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/input.h"
#include "engine/video/render.h"

u8 *PlayerName_GetBuffer(void);

void TextEntry_CopyInitialName(struct NameEntryTask *p, u8 *out)
{
    const u8 *src;
    s32 i;
    if (p->initialName)
        src = p->initialName;
    else if (!p->slot)
        src = PlayerName_GetBuffer();
    else
        src = gGameState->playerName + 16;
    i = 0;
    do {
        u8 c = src[i];
        if (!c)
            break;
        out[i] = c;
        i++;
    } while (i <= 10);
    out[i] = 0;
}

void NameEntry_CopyNameBuffer(const void *src, void *dest)
{
    CpuSet(src, dest, 8);
}

void Menu_DrawText(u32, u32, const u8 *);

void Menu_EraseRect(u32, u32, u32, u32);

void TextEntry_DrawName(const void *src)
{
    u8 text[32];
    s32 i;
    CpuCopy32(src, text, 0x20);
    for (i = 0; i < 5; i++) {
        if (!text[i * 2] && !text[i * 2 + 1]) {
            u8 *placeholder =
                Text_LookupString(Script_ParseStringRef(gNamePlaceholderScript.pageStrings) +
                                  NAME_ENTRY_BLANK_STRING);
            text[i * 2] = placeholder[0];
            text[i * 2 + 1] = placeholder[1];
        }
    }
    Menu_EraseRect(18, 1, 10, 2);
    Menu_DrawText(18, 1, text);
}

/* NameEntry_UpdateCursor: positions the keyboard cursor sprite for the selected key (80 character cells in two 5x8 blocks, then the page/case/back/end buttons) */

static const u8 sNameEntryCursorColumns[] = {0x0, 0x10, 0x20, 0x30, 0x40, 0xFF, 0xFF, 0xFF};

static const u8 sNameEntryCursorRows[] = {0x0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70};

s32 Mod(s32, s32);

s32 Div(s32, s32);

void NameEntry_UpdateCursor(struct NameEntryTask *p)
{
    u8 columns[8];
    u8 rows[8];
    s32 col, row;

    memcpy(columns, sNameEntryCursorColumns, 8);
    memcpy(rows, sNameEntryCursorRows, 8);
    p->widgets[1].flags &= ~1;
    p->widgets[2].flags |= 1;
    p->widgets[5].flags |= 1;
    if (p->selection < 80) {
        col = Mod(p->selection, 5);
        if (p->selection < 40) {
            row = Div(p->selection, 5);
            p->widgets[1].x = columns[col];
            p->widgets[1].y = rows[row];
        } else {
            row = Div(p->selection - 40, 5);
            p->widgets[1].x = columns[col] + 0x58;
            p->widgets[1].y = rows[row];
        }
    } else {
        switch (p->selection - 80) {
            case 0:
                p->widgets[1].x = 0xB0;
                p->widgets[1].y = 0;
                break;
            case 1:
                p->widgets[1].x = 0xC0;
                p->widgets[1].y = 0;
                break;
            case 2:
                p->widgets[1].x = 0xB0;
                p->widgets[1].y = 0x10;
                break;
            case 3:
                p->widgets[1].x = 0xC0;
                p->widgets[1].y = 0x10;
                break;
            case 4:
                p->widgets[2].x = 0;
                p->widgets[2].y = -16;
                p->widgets[2].flags &= ~1;
                p->widgets[1].flags |= 1;
                break;
            case 5:
                p->widgets[2].x = 0;
                p->widgets[2].y = 0;
                p->widgets[1].flags |= 1;
                p->widgets[2].flags &= ~1;
                break;
            case 6:
                p->widgets[5].x = 0;
                p->widgets[5].y = 0;
                p->widgets[1].flags |= 1;
                p->widgets[5].flags &= ~1;
                break;
        }
    }
}

void NameEntry_UpdateCursor(struct NameEntryTask *);

void NameEntry_MoveCursorUp(struct NameEntryTask *p)
{
    switch (p->selection) {
        case 0:
            p->selection = 0x23;
            break;
        case 1:
            p->selection = 0x24;
            break;
        case 2:
            p->selection = 0x25;
            break;
        case 3:
            p->selection = 0x26;
            break;
        case 4:
            p->selection = 0x27;
            break;
        case 40:
            p->selection = 0x4b;
            break;
        case 41:
            p->selection = 0x4c;
            break;
        case 42:
            p->selection = 0x4d;
            break;
        case 43:
            p->selection = 0x4e;
            break;
        case 44:
            p->selection = 0x4f;
            break;
        case 80:
            p->selection = 0x56;
            break;
        case 81:
            p->selection = 0x56;
            break;
        case 82:
            p->selection = 0x50;
            break;
        case 83:
            p->selection = 0x51;
            break;
        case 84:
            p->selection = 0x52;
            break;
        case 85:
            p->selection = 0x54;
            break;
        case 86:
            p->selection = 0x55;
            break;
        default:
            p->selection -= 5;
            break;
    }
    NameEntry_UpdateCursor(p);
    Sound_PlaySong(0xdc);
}

void NameEntry_MoveCursorDown(struct NameEntryTask *p)
{
    switch (p->selection) {
        case 0x23:
            p->selection = 0x0;
            break;
        case 0x24:
            p->selection = 0x1;
            break;
        case 0x25:
            p->selection = 0x2;
            break;
        case 0x26:
            p->selection = 0x3;
            break;
        case 0x27:
            p->selection = 0x4;
            break;
        case 0x4b:
            p->selection = 0x28;
            break;
        case 0x4c:
            p->selection = 0x29;
            break;
        case 0x4d:
            p->selection = 0x2a;
            break;
        case 0x4e:
            p->selection = 0x2b;
            break;
        case 0x4f:
            p->selection = 0x2c;
            break;
        case 0x50:
            p->selection = 0x52;
            break;
        case 0x51:
            p->selection = 0x53;
            break;
        case 0x52:
            p->selection = 0x54;
            break;
        case 0x53:
            p->selection = 0x54;
            break;
        case 0x54:
            p->selection = 0x55;
            break;
        case 0x55:
            p->selection = 0x56;
            break;
        case 0x56:
            p->selection = 0x50;
            break;
        default:
            if (p->characterPage == 1 && p->selection == 0x4a)
                p->selection = 0x4e;
            else
                p->selection += 5;
            break;
    }
    NameEntry_UpdateCursor(p);
    Sound_PlaySong(0xdc);
}

void NameEntry_MoveCursorRight(struct NameEntryTask *p)
{
    switch (p->selection) {
        case 0x4:
            p->selection = 0x28;
            break;
        case 0x9:
            p->selection = 0x2d;
            break;
        case 0xe:
            p->selection = 0x32;
            break;
        case 0x13:
            p->selection = 0x37;
            break;
        case 0x18:
            p->selection = 0x3c;
            break;
        case 0x1d:
            p->selection = 0x41;
            break;
        case 0x22:
            p->selection = 0x46;
            break;
        case 0x27:
            p->selection = 0x4b;
            break;
        case 0x2c:
            p->selection = 0x50;
            break;
        case 0x31:
            p->selection = 0x52;
            break;
        case 0x36:
            p->selection = 0x54;
            break;
        case 0x3b:
            p->selection = 0x55;
            break;
        case 0x40:
            p->selection = 0x56;
            break;
        case 0x45:
            p->selection = 0x56;
            break;
        case 0x4a:
            p->selection = 0x56;
            break;
        case 0x4f:
            p->selection = 0x56;
            break;
        case 0x51:
            p->selection = 0x0;
            break;
        case 0x53:
            p->selection = 0x5;
            break;
        case 0x54:
            p->selection = 0xa;
            break;
        case 0x55:
            p->selection = 0xf;
            break;
        case 0x56:
            p->selection = 0x19;
            break;
        default:
            if (p->characterPage == 1 && p->selection == 0x4e)
                p->selection = 0x4a;
            else
                p->selection += 1;
            break;
    }
    NameEntry_UpdateCursor(p);
    Sound_PlaySong(0xdc);
}

void NameEntry_MoveCursorLeft(struct NameEntryTask *p)
{
    switch (p->selection) {
        case 0x0:
            p->selection = 0x51;
            break;
        case 0x5:
            p->selection = 0x53;
            break;
        case 0xa:
            p->selection = 0x54;
            break;
        case 0xf:
            p->selection = 0x55;
            break;
        case 0x14:
            p->selection = 0x56;
            break;
        case 0x19:
            p->selection = 0x56;
            break;
        case 0x1e:
            p->selection = 0x56;
            break;
        case 0x23:
            p->selection = 0x56;
            break;
        case 0x28:
            p->selection = 0x4;
            break;
        case 0x2d:
            p->selection = 0x9;
            break;
        case 0x32:
            p->selection = 0xe;
            break;
        case 0x37:
            p->selection = 0x13;
            break;
        case 0x3c:
            p->selection = 0x18;
            break;
        case 0x41:
            p->selection = 0x1d;
            break;
        case 0x46:
            p->selection = 0x22;
            break;
        case 0x4b:
            p->selection = 0x27;
            break;
        case 0x50:
            p->selection = 0x2c;
            break;
        case 0x52:
            p->selection = 0x31;
            break;
        case 0x54:
            p->selection = 0x36;
            break;
        case 0x55:
            p->selection = 0x3b;
            break;
        case 0x56:
            p->selection = 0x45;
            break;
        default:
            p->selection -= 1;
            break;
    }
    NameEntry_UpdateCursor(p);
    Sound_PlaySong(0xdc);
}

int Script_ParseStringRef(const void *);

u8 *Text_LookupString(int);

void TextEntry_DrawName(const void *);

u32 NameEntry_AppendChar(struct NameEntryTask *p)
{
    u8 *dst = &p->name[p->position * 2];
    u8 *src;
    u32 r;
    const void *ref;
    if (p->characterPage == 0)
        ref = gNamePlaceholderScript.pageStrings;
    else
        ref = gNamePlaceholderScript.altPageStrings;
    src = Text_LookupString(Script_ParseStringRef(ref) + p->selection);
    dst[0] = src[0];
    dst[1] = src[1];
    if (p->position <= 3) {
        p->position++;
        r = 0;
    } else
        r = 1;
    TextEntry_DrawName(p->name);
    return r;
}

void Menu_SetBackgroundMap(u32 p, u32 b);

void NameEntry_UpdateCursor(struct NameEntryTask *s);

void NameEntry_ToggleCharacterPage(struct NameEntryTask *s)
{
    if (s->characterPage == 0) {
        if (s->selection == 0x4f) {
            s->selection = 0x4e;
        }
        s->characterPage = 1;
        Menu_SetBackgroundMap(s->bg, 1);
    } else {
        s->characterPage = 0;
        Menu_SetBackgroundMap(s->bg, 0);
    }
    NameEntry_UpdateCursor(s);
}

/* NameEntry_Update: per-frame task callback. State 0 handles the d-pad (with key repeat),
 * B (erase, or cancel on an empty name), SELECT (page toggle), START (jump to End) and A
 * (type / toggle / confirm); confirming stores the name and fades out. State 1 waits for
 * the fade, hides the widgets, runs the follow-up script and kills the task. (guess) */

void TextEntry_DrawName(const void *);

s32 Script_ParseStringRef(const void *);

u8 *Text_LookupString(s32);

s32 NameEntry_EraseCharacter(struct NameEntryTask *p)
{
    u8 *ch = &p->name[p->position * 2];
    u8 *placeholder = Text_LookupString(Script_ParseStringRef(gNamePlaceholderScript.pageStrings) +
                                        NAME_ENTRY_BLANK_STRING);
    s32 result = 0;
    if ((ch[0] == 0 && ch[1] == 0) || (ch[0] == placeholder[0] && ch[1] == placeholder[1])) {
        if (p->position == 0) {
            result = 1;
        } else {
            p->position--;
            ch = &p->name[p->position * 2];
            ch[0] = 0;
            ch[1] = 0;
        }
    } else {
        ch[0] = 0;
        ch[1] = 0;
    }
    TextEntry_DrawName(p->name);
    return result;
}

/* NameEntry_Update: per-frame task callback. State 0 handles the d-pad (with key repeat),
 * B (erase, or cancel on an empty name), SELECT (page toggle), START (jump to End) and A
 * (type / toggle / confirm); confirming stores the name and fades out. State 1 waits for
 * the fade, hides the widgets, runs the follow-up script and kills the task. (guess) */

void NameEntry_MoveCursorUp(struct NameEntryTask *);

void NameEntry_MoveCursorDown(struct NameEntryTask *);

void NameEntry_MoveCursorRight(struct NameEntryTask *);

void NameEntry_MoveCursorLeft(struct NameEntryTask *);

s32 NameEntry_EraseCharacter(struct NameEntryTask *);

void NameEntry_ToggleCharacterPage(struct NameEntryTask *);

u32 NameEntry_AppendChar(struct NameEntryTask *);

void Menu_StartFadeOut(s32);

void NameEntry_Update(struct NameEntryTask *p)
{
    s32 r;
    switch (p->state) {
        case 0:
            p->verticalHistory <<= 1;
            p->horizontalHistory <<= 1;
            if (gPadState[0].held & (DPAD_UP | DPAD_DOWN))
                p->verticalHistory |= 1;
            if (gPadState[0].held & (DPAD_LEFT | DPAD_RIGHT))
                p->horizontalHistory |= 1;
            if (p->verticalHistory == 0xFFFF)
                p->verticalRepeat++;
            else
                p->verticalRepeat = 1;
            if (p->horizontalHistory == 0xFFFF)
                p->horizontalRepeat++;
            else
                p->horizontalRepeat = 1;
            if ((gPadState[0].pressed & DPAD_UP) ||
                (Mod(p->verticalRepeat, 5) == 0 && (gPadState[0].held & DPAD_UP)))
                NameEntry_MoveCursorUp(p);
            if ((gPadState[0].pressed & DPAD_DOWN) ||
                (Mod(p->verticalRepeat, 5) == 0 && (gPadState[0].held & DPAD_DOWN)))
                NameEntry_MoveCursorDown(p);
            if ((gPadState[0].pressed & DPAD_RIGHT) ||
                (Mod(p->horizontalRepeat, 5) == 0 && (gPadState[0].held & DPAD_RIGHT)))
                NameEntry_MoveCursorRight(p);
            if ((gPadState[0].pressed & DPAD_LEFT) ||
                (Mod(p->horizontalRepeat, 5) == 0 && (gPadState[0].held & DPAD_LEFT)))
                NameEntry_MoveCursorLeft(p);
            if (gPadState[0].pressed & B_BUTTON) {
                Sound_PlaySong(0xDE);
                r = NameEntry_EraseCharacter(p);
                if (r == 1) {
                    TextEntry_CopyInitialName(p, p->name);
                    p->position = 4;
                    if (p->slot)
                        CpuSet(p->name, gGameState->playerName + 16, 8);
                    gNameEntrySavedState[0] = p->position;
                    gNameEntrySavedState[1] = p->selection;
                    gNameEntrySavedState[p->slot + 2] = 0;
                    Menu_StartFadeOut(p->fadeShift);
                    p->result = 0;
                    p->state = 1;
                    break;
                }
                TextEntry_DrawName(p->name);
            } else if (gPadState[0].pressed & SELECT_BUTTON) {
                Sound_PlaySong(0xDD);
                NameEntry_ToggleCharacterPage(p);
                break;
            } else if ((gPadState[0].pressed & START_BUTTON) && p->selection != 0x56) {
                Sound_PlaySong(0xDD);
                p->selection = 0x56;
                NameEntry_UpdateCursor(p);
                break;
            } else if ((gPadState[0].pressed & A_BUTTON) || (gPadState[0].pressed & START_BUTTON)) {
                Sound_PlaySong(0xDD);
                if (p->selection <= 0x54 && (gPadState[0].pressed & A_BUTTON)) {
                    if (NameEntry_AppendChar(p) == 1) {
                        p->selection = 0x56;
                        NameEntry_UpdateCursor(p);
                    }
                } else {
                    if (p->selection == 0x55 && (gPadState[0].pressed & A_BUTTON))
                        NameEntry_ToggleCharacterPage(p);
                    if (p->selection == 0x56) {
                        s32 count = 0;
                        u8 *str = Text_LookupString(
                            Script_ParseStringRef(gNamePlaceholderScript.pageStrings) +
                            NAME_ENTRY_BLANK_STRING);
                        s32 i;
                        u8 *c;
                        for (i = 8, c = p->name + 8; i >= 0; c -= 2, i -= 2) {
                            if ((c[0] == 0 && c[1] == 0) || (c[0] == str[0] && c[1] == str[1]))
                                count++;
                        }
                        if (count == 5) {
                            TextEntry_CopyInitialName(p, p->name);
                            p->position = 4;
                        }
                        if (p->slot == 0)
                            CpuSet(p->name, PlayerName_GetBuffer(), 8);
                        else
                            CpuSet(p->name, gGameState->playerName + 16, 8);
                        gNameEntrySavedState[0] = p->position;
                        gNameEntrySavedState[1] = p->selection;
                        Menu_StartFadeOut(p->fadeShift = 3);
                        p->state = 1;
                        p->result = 1;
                        break;
                    }
                }
                TextEntry_DrawName(p->name);
            }
            p->widgets[3].x = p->position << 4;
            p->widgets[3].y = 0;
            Palette_UpdateHighlightPulse(&p->keyColors[12], &p->highlightPulseState[0]);
            Palette_UpdateHighlightPulse(&p->cursorColors[12], &p->highlightPulseState[1]);
            break;
        case 1:
            if (p->timer > (1 << p->fadeShift) || p->fadeShift == 0) {
                p->widgets[5].flags |= 1;
                p->widgets[4].flags |= 1;
                p->widgets[3].flags |= 1;
                p->widgets[2].flags |= 1;
                p->widgets[1].flags |= 1;
                p->widgets[0].flags |= 1;
                if (p->result == 0) {
                    Script_Call(gNamePlaceholderScript.cancelScript, 0);
                } else {
                    u32 v = gNamePlaceholderScript.mode;
                    if (v == 0) {
                        u16 *slot;
                        slot = &gGameState->values08[0];
                        *slot = v;
                        slot = &gGameState->values08[1];
                        *slot = v;
                        slot = &gGameState->values08[2];
                        *slot = v;
                        slot = &gGameState->values08[3];
                        *slot = v;
                    }
                    Script_Call(gNamePlaceholderScript.confirmScript, 0);
                }
                Task_Kill(p);
            }
            p->timer++;
            break;
        case 2: /* unused; keeps the original case tree */
            break;
    }
}

void Anim_Remove(void *);

void NameEntry_Destroy(struct NameEntryTask *p)
{
    Bg_DisableDisplay(DISPCNT_MODE_3);
    Anim_Remove(&p->widgets[5]);
    Anim_Remove(&p->widgets[4]);
    Anim_Remove(&p->widgets[3]);
    Anim_Remove(&p->widgets[2]);
    Anim_Remove(&p->widgets[1]);
    Anim_Remove(&p->widgets[0]);
}

/* NameEntry_Initialize: reads the script's "b" (name slot) and "d" (initial name) keywords,
 * loads the slot's current name, counts its blank trailing pairs to place the cursor, then
 * sets up the keyboard backgrounds and six widgets. (guess) */

s32 Script_SeekToKeyword(s32);

s32 Script_GetValue(void);

u8 *Script_GetPc(void);

const u8 *Script_ReadString(const u8 *);

void NameEntry_UpdateCursor(struct NameEntryTask *);

void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);

void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, u32 *);

s32 ResourceHeader_Relocate(void *, void *);

s32 AnimSprite_InitLinked(void *, void *, u16, u32, u8, u8, u8, const void *);

void Menu_StartFadeIn(u32);

s32 NameEntry_Initialize(struct NameEntryTask *screen)
{
    struct PaletteResource *resource;
    s32 count;
    u8 *name;
    u8 *blank;
    s32 i;
    u32 fill;
    void *res;
    void *bg;

    count = 0;
    screen->characterPage = 0;
    screen->slot = 0;
    if (Script_SeekToKeyword('b'))
        screen->slot = Script_GetValue();
    if (Script_SeekToKeyword('d')) {
        screen->initialName = Script_ReadString(Script_GetPc());
        Script_GetPc();
    }
    if (gNamePlaceholderScript.mode == 1) {
        if (gNameEntrySavedState[screen->slot + 2] == 0)
            screen->selection = NAME_ENTRY_KEY_END;
        CpuSet(PlayerName_GetBuffer(), screen->name, 8);
    } else if (gNameEntrySavedState[screen->slot + 2] == 0) {
        TextEntry_CopyInitialName(screen, screen->name);
    } else if (screen->slot == 0) {
        CpuSet(PlayerName_GetBuffer(), screen->name, 8);
    } else {
        CpuSet(gGameState->playerName + 16, screen->name, 8);
    }
    name = screen->name;
    blank = Text_LookupString(Script_ParseStringRef(gNamePlaceholderScript.pageStrings) +
                              NAME_ENTRY_BLANK_STRING);
    for (i = 8; i >= 0; i -= 2) {
        if ((name[i] == 0 && name[i + 1] == 0) ||
            (name[i] == blank[0] && name[i + 1] == blank[1])) {
            count++;
            continue;
        }
        screen->position = i / 2 + 1;
        if (screen->position > 4)
            screen->position = 4;
        break;
    }
    if (count == 5) {
        TextEntry_CopyInitialName(screen, screen->name);
        screen->position = 4;
    }
    if (gNameEntrySavedState[screen->slot + 2] == 0) {
        if (gNamePlaceholderScript.mode)
            screen->selection = NAME_ENTRY_KEY_END;
        gNameEntrySavedState[screen->slot + 2] = 1;
    }
    screen->verticalHistory = 0;
    screen->horizontalHistory = 0;
    screen->verticalRepeat = screen->horizontalRepeat = 1;
    screen->state = 0;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    bg = ScriptProc_Start(0xC091, 0x3536);
    screen->bg = bg;
    fill = 0;
    Bg_SetupLayers(2, 0, bg, 0, 0, 1, &fill);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    resource = ScriptProc_Start(0x92B3, 0x204);
    CpuSet(resource->banks[0], gBgPaletteBuffer, 0x100);
    res = ScriptProc_Start(0xCB05, 0xE2AB);
    ResourceHeader_Relocate(screen->widgets[0].resource, res);
    if (screen->slot == 0)
        AnimSprite_InitLinked(&screen->widgets[0], screen->widgets[0].resource, 0x33, 0x10, 0, 0, 0,
                              NULL);
    else
        AnimSprite_InitLinked(&screen->widgets[0], screen->widgets[0].resource, 0x3D, 0x10, 0, 0, 0,
                              NULL);
    ResourceHeader_Relocate(screen->widgets[1].resource, res);
    AnimSprite_InitLinked(&screen->widgets[1], screen->widgets[1].resource, 0x16, 0x10, 0, 0, 0,
                          NULL);
    ResourceHeader_Relocate(screen->widgets[3].resource, res);
    AnimSprite_InitLinked(&screen->widgets[3], screen->widgets[3].resource, 0x18, 0x10, 0, 0, 0,
                          NULL);
    ResourceHeader_Relocate(screen->widgets[2].resource, res);
    AnimSprite_InitLinked(&screen->widgets[2], screen->widgets[2].resource, 0x17, 0x10, 0, 0, 0,
                          NULL);
    screen->widgets[2].flags |= 1;
    screen->savedKeyPalette = screen->widgets[1].palette;
    CpuSet(screen->savedKeyPalette, screen->keyColors, 0x10);
    screen->widgets[1].palette = screen->keyColors;
    screen->widgets[3].palette = screen->keyColors;
    screen->widgets[2].palette = screen->keyColors;
    screen->widgets[1].paletteBank = 0xE000;
    screen->widgets[3].paletteBank = 0xE002;
    screen->widgets[2].paletteBank = 0xE001;
    res = ScriptProc_Start(0xCB05, 0x530D);
    ResourceHeader_Relocate(screen->widgets[4].resource, res);
    AnimSprite_InitLinked(&screen->widgets[4], screen->widgets[4].resource, 0x8C, 0x10, 1, 0, 0,
                          NULL);
    ResourceHeader_Relocate(screen->widgets[5].resource, res);
    AnimSprite_InitLinked(&screen->widgets[5], screen->widgets[5].resource, 0x8D, 0x10, 0, 0, 0,
                          NULL);
    screen->widgets[4].flags &= ~1;
    screen->widgets[5].flags |= 1;
    screen->savedCursorPalette = screen->widgets[5].palette;
    CpuSet(screen->savedCursorPalette, screen->cursorColors, 0x10);
    screen->widgets[5].palette = screen->cursorColors;
    screen->widgets[5].paletteBank = 0xE010;
    TextEntry_DrawName(screen->name);
    NameEntry_UpdateCursor(screen);
    screen->fadeShift = gNamePlaceholderScript.fadeShift;
    Menu_StartFadeIn(screen->fadeShift);
    return 0;
}

void NameEntryParams_SetFromScript(void)
{
    if (Script_SeekToKeyword('h'))
        gNamePlaceholderScript.altPageStrings = Script_GetPc();
    if (Script_SeekToKeyword('k'))
        gNamePlaceholderScript.pageStrings = Script_GetPc();
    if (Script_SeekToKeyword('o'))
        gNamePlaceholderScript.confirmScript = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        gNamePlaceholderScript.cancelScript = Script_GetValue();
    if (Script_SeekToKeyword('p'))
        gNamePlaceholderScript.mode = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        gNamePlaceholderScript.fadeShift = Script_GetValue();
    else
        gNamePlaceholderScript.fadeShift = 5;
}

void NameEntry_Update(struct NameEntryTask *);

void NameEntry_Destroy(struct NameEntryTask *);

void *NameEntry_Create(void)
{
    void *r = Task_Create(0xb, sizeof(struct NameEntryTask));
    if (r != 0) {
        Task_SetCallbacks(r, NameEntry_Update, NameEntry_Destroy);
        if (NameEntry_Initialize(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}
