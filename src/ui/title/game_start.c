#include "ui/title/game_start_menu.h"
#include "gba/io_reg.h"
#include "system/game_state/game_state.h"
#include "global.h"
#include "engine/video/display_sprite_playback.h"
#include "ui/menu_parameters.h"
#include "engine/video/render.h"
#include "engine/runtime.h"
#include "engine/ram.h"
#include "engine/input.h"
#include "engine/engine.h"
static const struct GameStartSeqs sGameStartSaveInfoSequences = {{0, 4, 1}};
static const u8 sGameStartTitleTiles[] = {
    0x1B, 0x17, 0x14, 9,    0x1A, 1,    0xA,  0x17, 0x1F, 1,    1,    1, 1, 1, 1, 1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1, 1, 1, 1, 1,
    0xC,  9,    0x1A, 0x13, 1,    0xA,  0x17, 0x1F, 1,    1,    1,    1, 1, 1, 1, 1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1, 1, 1, 1, 1,
    0x1E, 9,    0x15, 0x18, 0x11, 0x1A, 0xD,  1,    0xA,  0x17, 0x1F, 1, 1, 1, 1, 1,
    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1, 1, 1, 1, 1};

static const u8 sGameStartSaveInfoMisc[] = {0x80, 0x6B, 0x80, 0xAB, 0x80, 0x71,
                                            0x0,  0x0,  0x0,  0x0,  0x0,  0x0};

u8 Save_LoadSelectedSlot(void);

u8 Save_LoadAlternateSlot(void);

s32 GameStart_LoadAvailableSave(struct GameStart *unused)
{
    s32 result;
    if (Save_LoadSelectedSlot()) {
        gGameState->flag86E = 1;
        result = 1;
    } else if (Save_LoadAlternateSlot()) {
        gGameState->flag86E = 1;
        result = 0;
    } else {
        gGameState->flag86E = 0;
        result = -1;
    }
    {
        s16 flag = gGameState->flag86E;
        if (flag)
            GameState_BackupActiveRegions(flag);
    }
    return result;
}

void GameStart_RunInitHook(struct GameStart *unused)
{
}

enum SavePortrait { SAVE_PORTRAIT_SOLAR, SAVE_PORTRAIT_DARK, SAVE_PORTRAIT_VAMPIRE };

/* The save screen retains all three portrait assets and the form mapping. */

static inline u16 SavePortraitForForm(s16 form)
{
    if (form == 0)
        return SAVE_PORTRAIT_SOLAR;
    if (form == 5)
        return SAVE_PORTRAIT_DARK;
    return SAVE_PORTRAIT_VAMPIRE;
}

/* Draws the name, player portrait and title, play time, and level from a save file. */

void GameStart_DrawSaveInfo(struct GameStart *p)
{
    u8 text[0x20];
    struct GameStartSeqs seqs;
    /* Solar Boy, Dark Boy, and Vampire Boy each occupy two 16-tile strips. */
    u8 titleTiles[6][16];
    s32 i;
    const u8 *s;

    seqs = sGameStartSaveInfoSequences;
    memcpy(titleTiles, sGameStartTitleTiles, sizeof(titleTiles));
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    if ((s16)gGameState->flag86E != 0) {
        u8 misc[10];
        s32 portraitIndex;
        s32 hours, minutes, level;
        u8 *q;
        struct AnimSprite *tens;
        struct AnimSpriteResource *res;
        struct AnimSprite *minuteOnes, *minuteTens, *colon, *levelOnes, *hourOnes;

        memcpy(misc, sGameStartSaveInfoMisc, sizeof(misc));
        s = PlayerName_GetBuffer();
        Menu_EraseRect(8, 7, 12, 2);
        Menu_DrawText(8, 7, s);
        {
            u16 portrait = SavePortraitForForm(gGameState->form);
            u16 selected = portrait < 1 ? portrait : SAVE_PORTRAIT_SOLAR;
            portraitIndex = selected;
        }
        Anim_SetSequence(&p->cursorSequence, p->cursorResource, (u16)seqs.seq[portraitIndex], 0, 0);
        PlayerCue_StepSequenceEnded((struct ContactSwarmSprite *)(&p->cursor),
                                    (struct DisplaySequenceState *)(&p->cursorSequence));
        p->cursor.flags &= ~1;
        for (i = 0; i <= 11; i++) {
            Bg_SetTilemapEntry(3, i + 8, 6, titleTiles[portraitIndex][i], 0, 2);
            hourOnes = &p->timeDigits[1];
            minuteOnes = &p->timeDigits[4];
            minuteTens = &p->timeDigits[3];
            colon = &p->timeDigits[2];
            levelOnes = &p->levelDigits[1];
        }
        Menu_EraseRect(3, 10, 24, 2);
        CpuFill32(0, text, sizeof(text));
        s = Text_LookupString(Script_ParseStringRef((void *)gListMenuParameters.aBlock) +
                              MenuSequence_GetSelectedMessage());
        q = text;
        while (*s)
            *q++ = *s++;
        Menu_DrawText(3, 10, text);
        if (gGameState->lap > 0)
            p->decoration.flags &= ~1;

        tens = &p->timeDigits[0];
        hours = Div(gGameState->unk614, 0x34bc0);
        minutes = Div(gGameState->unk614, 0xe10) - hours * 60;
        if (hours > 99) {
            hours = 99;
            minutes = 59;
        }
        res = &p->itemResource;
        Anim_LoadKeyframe(hourOnes, res, (u16)Mod(hours, 10), 0);
        hours = Div(hours, 10);
        Anim_LoadKeyframe(tens, res, (u16)Mod(hours, 10), 0);
        tens->flags &= ~1;
        tens[1].flags &= ~1;
        Anim_LoadKeyframe(minuteOnes, res, (u16)Mod(minutes, 10), 0);
        minutes = Div(minutes, 10);
        Anim_LoadKeyframe(minuteTens, res, (u16)Mod(minutes, 10), 0);
        minuteTens->flags &= ~1;
        minuteOnes->flags &= ~1;
        colon->flags &= ~1;

        if (gGameState->form == 6) {
            level = gGameState->level + 10;
            if (level > 99)
                level = 99;
        } else {
            level = gGameState->level;
        }
        tens = &p->levelDigits[0];
        Anim_LoadKeyframe(levelOnes, &p->itemResource, (u16)Mod(level, 10), 0);
        level = Div(level, 10);
        Anim_LoadKeyframe(tens, &p->itemResource, (u16)Mod(level, 10), 0);
        tens->flags &= ~1;
        tens[1].flags &= ~1;
        s = Text_LookupString(Script_ParseStringRef((void *)gListMenuParameters.mBlock) + 3);
        Menu_EraseRect(0x15, 7, 3, 2);
        Menu_DrawText(0x15, 7, s);
    } else {
        for (i = 0; i <= 8; i++)
            Bg_SetTilemapEntry(3, i + 8, 6, 1, 0, 2);
        p->cursor.flags |= 1;
        s = Text_LookupString(Script_ParseStringRef((void *)gListMenuParameters.mBlock) + 2);
        Menu_EraseRect(8, 6, 0x12, 2);
        Menu_DrawText(8, 6, s);
    }
    s = Text_LookupString(Script_ParseStringRef((void *)gListMenuParameters.mBlock) + 9);
    Menu_EraseRect(3, 0xe, 0x18, 2);
    Menu_DrawText(3, 0xe, s);
}

void GameStart_UpdateSelectionPalette(struct GameStart *p)
{
    u16 first = 0, second = 0;
    u16 *color;
    s32 base = 10;
    switch (p->selection) {
        case 0:
            color = &first;
            break;
        case 1:
            color = &second;
            break;
        default:
            return;
    }
    if (p->pulseTimer < base)
        *color = 31;
    else if (p->pulseTimer < base + 10)
        *color = 31;
    else if (p->pulseTimer < base + 18)
        *color = 27;
    else if (p->pulseTimer < base + 26)
        *color = 18;
    else if (p->pulseTimer < base + 34)
        *color = 10;
    else if (p->pulseTimer < base + 42)
        *color = 18;
    else
        *color = 27;
    if (++p->pulseTimer >= base + 50)
        p->pulseTimer = base;
    gBgPaletteBuffer[45] = first;
    gBgPaletteBuffer[44] = second;
}

// Task update: menu input (state 0), then fade out and run the chosen script (state 1).

void GameStart_Update(struct GameStart *p)
{
    s32 state;
    switch (state = p->state) {
        case 0:
            GameStart_UpdateSelectionPalette(p);
            if (gPadState[0].pressed & B_BUTTON) {
                Sound_PlaySong(0xDE);
                p->fadeSpeed = 3;
                Menu_StartFadeOut(3);
                Sound_PauseChannel10(2);
                p->state = 1;
                p->result = 0;
                break;
            }
            if (gPadState[0].pressed & A_BUTTON) {
                if (p->selection == 0) {
                    Sound_PlaySong(0xE0);
                    p->fadeSpeed = 3;
                    Menu_StartFadeOut(3);
                    Sound_PauseChannel10(2);
                    p->state = 1;
                    p->result = 1;
                } else {
                    Sound_PlaySong(0xDD);
                    p->fadeSpeed = 0;
                    Menu_StartFadeOut(0);
                    p->state = 1;
                    p->result = 2;
                }
                break;
            }
            if ((s16)gGameState->flag86E == 0)
                break;
            if (gPadState[0].pressed & DPAD_UP) {
                if (--p->selection < 0)
                    p->selection = 1;
            } else if (gPadState[0].pressed & DPAD_DOWN) {
                if (++p->selection > 1)
                    p->selection = 0;
            } else
                break;
            p->pulseTimer = state;
            Sound_PlaySong(0x37C);
            break;
        case 1:
            if (p->fadeTimer > (1 << p->fadeSpeed)) {
                p->cursor.flags |= 1;
                p->title.flags |= 1;
                p->decoration.flags |= 1;
                p->background.flags |= 1;
                if (p->result == 0)
                    Script_Call(gListMenuParameters.c, 0);
                else if (p->result == 2) {
                    gClockSynced = 0;
                    Script_Call(gListMenuParameters.f, 0);
                } else if (p->result == 1 && gGameState->unk5A4 != 0) {
                    gClockSynced = 0;
                    Script_Call(gListMenuParameters.l, 0);
                    gEnginePauseFlags = 0;
                    gSceneTransitionFlags = 0x11;
                    Script_SetEntryProcedure((s16)gGameState->unk5A4);
                }
                Task_Kill(p);
            }
            p->fadeTimer++;
            break;
        case 2:
            break;
    }
}

void GameStart_Destroy(struct GameStart *p)
{
    s32 i;
    Bg_DisableDisplay(DISPCNT_MODE_3);
    for (i = 0; i < 2; i++)
        Anim_Remove(&p->levelDigits[i]);
    for (i = 0; i < 5; i++)
        Anim_Remove(&p->timeDigits[i]);
    Sprite_Remove(&p->cursor);
    Anim_Remove(&p->title);
    Anim_Remove(&p->decoration);
    Anim_Remove(&p->background);
}

// Tentative: sets up the Game Start screen (backgrounds, widgets, cursor sprite, save state).

s32 GameStart_Init(struct GameStart *p)
{
    u32 layers;
    struct GameStartPos pos;
    void *res;
    void *bg;
    s32 i;
    Bg_ClearTilemap(0);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    bg = ScriptProc_Start(0xc091, 0x3536);
    layers = 4;
    Bg_SetupLayers(2, 0, bg, 0, 0, 1, &layers);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    CpuSet(((struct GameStartPalette *)ScriptProc_Start(0x92b3, 0x204))->colors, gBgPaletteBuffer,
           0x100);
    res = ScriptProc_Start(0xcb05, 0xe2ab);
    ResourceHeader_Relocate((u8 *)&p->backgroundResource, res);
    p->itemResource = p->backgroundResource;
    AnimSprite_InitLinked((u8 *)&p->background, (u8 *)&p->backgroundResource, 0x36, 0x10, 0, 0, 0,
                          0);
    ResourceHeader_Relocate((u8 *)&p->decorationResource, res);
    AnimSprite_InitLinked((u8 *)&p->decoration, (u8 *)&p->decorationResource, 0x28, 0x10, 0, 0, 0,
                          0);
    p->decoration.flags |= 1;
    p->decoration.position.x = 0;
    p->decoration.position.y = -0x20;
    res = ScriptProc_Start(0xcb05, 0x530d);
    ResourceHeader_Relocate((u8 *)&p->titleResource, res);
    AnimSprite_InitLinked((u8 *)&p->title, (u8 *)&p->titleResource, 0x8a, 0x10, 0, 0, 0, 0);
    p->title.position.x = 0;
    p->title.position.y = -8;
    AnimData_Load(&p->cursorGraphics, 0x593a);
    Sprite_Init((u8 *)&p->cursor, &p->cursorGraphics, 0x11);
    p->cursor.position.x = 0x18;
    p->cursor.position.y = 0x2c;
    p->cursorResource = ScriptProc_Start(0x922e, 0x4bbf);
    Anim_SetSequence((u8 *)&p->cursorSequence, p->cursorResource, 0, 0, 0);
    PlayerCue_StepSequenceEnded(&p->cursor, &p->cursorSequence);
    pos.x = 0xa8;
    pos.y = 0x28;
    for (i = 0; i <= 4; i++) {
        AnimSprite_InitLinked((u8 *)&p->timeDigits[i], (u8 *)&p->itemResource,
                              (i == 2) ? (0x14) : (0), 0x30, 1, 0, 0x3c, &pos);
        p->timeDigits[i].position.x += i * 8;
        p->timeDigits[i].flags |= 1;
    }

    pos.x = 0xc0;
    pos.y = 0x38;
    for (i = 0; i <= 1; i++) {
        AnimSprite_InitLinked((u8 *)&p->levelDigits[i], (u8 *)&p->itemResource, 0, 0x30, 1, 0, 0x3c,
                              &pos);
        p->levelDigits[i].position.x += i * 8;
        p->levelDigits[i].flags |= 1;
    }

    p->fadeSpeed = 0;
    if (gListMenuParameters.b == 1)
        Menu_StartFadeIn(0);
    else
        Menu_StartFadeIn(3);
    if (gListMenuParameters.b == 0) {
        for (i = 0; i < 0x18; i++)
            gAnimPanelSavedSelections[i] = 0x41;
        gAnimPanelSavedSelections[0x18] = 0;
        gNameEntrySavedState[0] = 4;
        gNameEntrySavedState[1] = 0;
        if (gListMenuParameters.b == 0) {
            p->saveIndex = GameStart_LoadAvailableSave(p);
            Sound_PlaySong(0xb3);
            goto check;
        }
    }
    if ((s16)gGameState->flag86E != 0)
        GameState_RestoreActiveRegions();
check:
    if ((s16)gGameState->flag86E == 0)
        p->selection = 1;

    GameStart_DrawSaveInfo(p);
    GameStart_RunInitHook(p);
    return 0;
}

/* Parameters at 0x020003A0 (meaning unknown). */

void GameStart_SetParametersFromScript(void)
{
    if (Script_SeekToKeyword('m'))
        gListMenuParameters.mBlock = Script_GetPc();
    if (Script_SeekToKeyword('a'))
        gListMenuParameters.aBlock = Script_GetPc();
    if (Script_SeekToKeyword('l'))
        gListMenuParameters.l = Script_GetValue();
    if (Script_SeekToKeyword('f'))
        gListMenuParameters.f = Script_GetValue();
    if (Script_SeekToKeyword('F'))
        gListMenuParameters.F = Script_GetValue();
    if (Script_SeekToKeyword('c'))
        gListMenuParameters.c = Script_GetValue();
    if (Script_SeekToKeyword('b'))
        gListMenuParameters.b = Script_GetValue();
}

void *GameStart_Create(void)
{
    void *r = Task_Create(0xb, sizeof(struct GameStart));
    if (r != 0) {
        Task_SetCallbacks(r, GameStart_Update, GameStart_Destroy);
        if (GameStart_Init(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}
