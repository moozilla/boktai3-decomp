#include "ui/pause/play_stats.h"
#include "engine/math/monster_particle_random.h"

static void (*sPlayStatsScreenHandlers[])(struct PlayStatsScreen *) = {
    PlayStats_UpdateResults,
};

static const u8 sPlayStatsLabelPlayTime[] = {0x50, 0x4C, 0x41, 0x59, 0x20, 0x54,
                                             0x49, 0x4D, 0x45, 0,    0,    0};
static const u8 sPlayStatsLabelEnergy[] = {0x45, 0x4E, 0x45, 0x52, 0x47, 0x59, 0, 0};
static const u8 sPlayStatsLabelPlaySide[] = {0x50, 0x4C, 0x41, 0x59, 0x20, 0x53,
                                             0x49, 0x44, 0x45, 0,    0,    0};
static const u8 sPlayStatsLabelPlayStyle[] = {0x50, 0x4C, 0x41, 0x59, 0x20, 0x53,
                                              0x54, 0x59, 0x4C, 0x45, 0,    0};

static const u8 sPlayStatsSideWhite[] = {0x57, 0x48, 0x49, 0x54, 0x45, 0, 0, 0};
static const u8 sPlayStatsSideBlack[] = {0x42, 0x4C, 0x41, 0x43, 0x4B, 0, 0, 0};
static const u8 sPlayStatsSideRed[] = {0x20, 0x20, 0x52, 0x45, 0x44, 0, 0, 0};
static const u8 sPlayStatsStyleSword[] = {0x20, 0x20, 0x20, 0x53, 0x57, 0x4F,
                                          0x52, 0x44, 0,    0,    0,    0};
static const u8 sPlayStatsStyleGun[] = {0x20, 0x20, 0x20, 0x20, 0x20, 0x47, 0x55, 0x4E, 0, 0, 0, 0};
static const u8 sPlayStatsStyleNone[] = {0x4E, 0x4F, 0x20, 0x53, 0x54, 0x59, 0x4C, 0x45, 0};

void Menu_EraseRect(u32, u32, u32, u32);

void Menu_DrawText(u32, u32, const u8 *);

void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);

void Bg_SetLayerMap(u32, void *, u16);

void GameState_UpdateCounterBalanceRank(void);

void GameStats_SelectLeadingCounter(void);

void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

s32 SceneActorManager_Exists(void)
{
    if (gSceneActorListManager)
        return 1;
    return 0;
}

void PlayStats_SetState(struct PlayStatsScreen *screen, u32 screenId)
{
    u32 flags;
    screen->screen = screenId;
    screen->screenTimer = 0;
    screen->callback = sPlayStatsScreenHandlers[screenId];
    {
        u32 mask = 1;
        flags = screen->flags;
        flags |= mask;
    }
    screen->state = 0;
    screen->timer = 0;
    screen->flags = flags | 2;
}

void PlayStats_RemoveAnimations(struct PlayStatsScreen *screen)
{
    s32 i;
    for (i = 0; i < 8; i++)
        Anim_Remove(&screen->entries[i]);
    Anim_Remove(&screen->entries[8]);
    Anim_Remove(&screen->entries[9]);
}

void PlayStats_HideEntryAnimations(struct PlayStatsScreen *screen)
{
    s32 i;
    for (i = 0; i < 8; i++)
        screen->entries[i].flags |= 1;
}

void PlayStats_DrawLabels(struct PlayStatsScreen *screen)
{
    Menu_EraseRect(2, 4, 10, 1);
    Menu_DrawText(2, 4, sPlayStatsLabelPlayTime);
    Menu_EraseRect(2, 7, 10, 1);
    Menu_DrawText(2, 7, sPlayStatsLabelEnergy);
    Menu_EraseRect(2, 10, 10, 1);
    Menu_DrawText(2, 10, sPlayStatsLabelPlaySide);
    Menu_EraseRect(2, 13, 10, 1);
    Menu_DrawText(2, 13, sPlayStatsLabelPlayStyle);
}

static inline u32 PlayStats_TakeFlag(struct PlayStatsScreen *task, u32 mask)
{
    u32 flags = task->flags;
    u32 value = flags & mask;
    if (value)
        value = 1;
    task->flags = flags & ~mask;
    return value;
}

static inline void PlayStats_Enter(struct PlayStatsScreen *task, s32 state)
{
    task->state = state;
    task->timer = 0;
    {
        u32 bit = 2;
        task->flags |= bit;
    }
}

void PlayStats_UpdateResults(struct PlayStatsScreen *task)
{
    u8 text[12];
    u8 blank[12];
    s32 i;
    s16 v;

    if (PlayStats_TakeFlag(task, 1)) {
        Bg_ClearTilemap(0);
        BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
        Bg_ClearTilemap(2);
        BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
        Bg_ClearTilemap(3);
        BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
        {
            u32 mapId = 11;
            Bg_SetLayerMap(2, task->layerMap, mapId);
            BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
            task->mapId = mapId;
        }
        GameState_UpdateCounterBalanceRank();
        GameStats_SelectLeadingCounter();
        PlayStats_DrawLabels(task);
        PlayStats_Enter(task, 0);
    }

    switch (task->state) {
        case 0:
            if (PlayStats_TakeFlag(task, 2))
                ScreenTransition_SendCommand(0, 5, 4, 4, 4, 0xFFFF, 0);
            if (task->timer > 0x20)
                PlayStats_Enter(task, 1);
            break;
        case 1:
            if (PlayStats_TakeFlag(task, 2))
                task->soundCued = 0;
            text[2] = text[5] = ':';
            if (task->timer <= 0x3b) {
                text[0] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
                text[1] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
            } else {
                text[0] = task->timeText[0];
                text[1] = task->timeText[1];
            }
            if (task->timer <= 0x68) {
                text[3] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
                text[4] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
            } else {
                text[3] = task->timeText[3];
                text[4] = task->timeText[4];
            }
            if (task->timer <= 0x95) {
                text[6] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
                text[7] = Mod(ParticleRandom_ReadDirectSample(gRandomTable), 10) + '0';
                if (task->timer & 1)
                    Sound_PlaySong(0x273);
            } else {
                text[6] = task->timeText[6];
                text[7] = task->timeText[7];
                if (!task->soundCued) {
                    Sound_PlaySong(0x167);
                    task->soundCued = 1;
                }
            }
            text[8] = 0;
            Menu_EraseRect(0x14, 4, 8, 2);
            Menu_DrawText(0x14, 4, text);
            if (task->timer > 0xd2 || (gPadState[1] & 1)) {
                if (!task->soundCued) {
                    Sound_PlaySong(0x167);
                    task->soundCued = 1;
                }
                PlayStats_Enter(task, 2);
            }
            break;
        case 2:
            if (PlayStats_TakeFlag(task, 2)) {
                Menu_EraseRect(0x14, 4, 8, 2);
                Menu_DrawText(0x14, 4, task->timeText);
                task->soundCued = 0;
                blank[0] = ' ';
                blank[1] = ' ';
                blank[2] = ',';
                blank[3] = ' ';
                blank[4] = ' ';
                blank[5] = ' ';
                blank[6] = ',';
                blank[7] = ' ';
                blank[8] = ' ';
                blank[9] = ' ';
                blank[10] = 0;
                Menu_EraseRect(0x12, 7, 0xa, 2);
                Menu_DrawText(0x12, 7, blank);
            }
            if (task->timer <= 0x3b) {
                void *frames = task->resources;
                const u16 *table = gRandomTable;
                struct AnimSprite *entry = task->entries;
                u32 *cursor = &gRandomIndex;
                for (i = 7; i >= 0; i--) {
                    u32 random;
                    *cursor = (*cursor + 1) & 1023;
                    PARTICLE_RANDOM_READ_SAMPLE(random, table, *cursor);
                    Anim_LoadKeyframe(entry, frames, (u16)Mod(random, 10), 1);
                    entry->flags &= ~1;
                    entry++;
                }
                if (task->timer & 1)
                    Sound_PlaySong(0x273);
            } else {
                PlayStats_HideEntryAnimations(task);
                Menu_EraseRect(0x12, 7, 0xa, 2);
                Menu_DrawText(0x12, 7, task->valueText);
                if (!task->soundCued) {
                    Sound_PlaySong(0x167);
                    task->soundCued = 1;
                }
                PlayStats_Enter(task, 3);
            }
            if (gPadState[1] & 1) {
                if (!task->soundCued) {
                    Sound_PlaySong(0x167);
                    task->soundCued = 1;
                }
                PlayStats_Enter(task, 3);
            }
            break;
        case 3:
            if (PlayStats_TakeFlag(task, 2)) {
                PlayStats_HideEntryAnimations(task);
                Menu_EraseRect(0x12, 7, 0xa, 2);
                Menu_DrawText(0x12, 7, task->valueText);
            }
            if (task->timer > 0x3c || (gPadState[1] & 1)) {
                Menu_EraseRect(0x17, 0xa, 8, 2);
                v = gGameState->unk660;
                switch (v) {
                    case 0:
                        Menu_DrawText(0x17, 0xa, sPlayStatsSideWhite);
                        break;
                    case 1:
                        Menu_DrawText(0x17, 0xa, sPlayStatsSideBlack);
                        break;
                    case 2:
                    default:
                        Menu_DrawText(0x17, 0xa, sPlayStatsSideRed);
                        break;
                }
                Sound_PlaySong(0x167);
                PlayStats_Enter(task, 4);
            }
            break;
        case 4:
            PlayStats_TakeFlag(task, 2);
            if (task->timer > 0x3c || (gPadState[1] & 1)) {
                struct GameState **game = &gGameState;
                Menu_EraseRect(0x13, 0xd, 0xc, 2);
                v = (*game)->unk662;
                switch (v) {
                    case 0:
                        Menu_DrawText(0x14, 0xd, sPlayStatsStyleSword);
                        break;
                    case 4:
                        Menu_DrawText(0x14, 0xd, sPlayStatsStyleGun);
                        break;
                    case 5:
                    default:
                        Menu_DrawText(0x14, 0xd, sPlayStatsStyleNone);
                        break;
                }
                Sound_PlaySong(0x167);
                PlayStats_Enter(task, 5);
            }
            break;
        case 5:
            PlayStats_TakeFlag(task, 2);
            if (task->timer > 0x3c) {
                AnimSprite_Show(&task->entries[9]);
                PlayStats_Enter(task, 6);
            }
            break;
        case 6:
            PlayStats_TakeFlag(task, 2);
            if (gPadState[1] & 8) {
                Sound_PlaySong(0xdd);
                PlayStats_Enter(task, 7);
            }
            break;
        case 7:
            if (PlayStats_TakeFlag(task, 2))
                ScreenTransition_SendCommand(1, 5, 4, 4, 4, 0xFFFF, 0);
            if (task->timer > 0x20)
                PlayStats_Enter(task, 0x63);
            break;
        case 0x63:
            PlayStats_TakeFlag(task, 2);
            if (task->timer > 0x1e) {
                Script_Call(task->script, 0);
                Bg_ClearTilemap(0);
                BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
                Bg_ClearTilemap(2);
                BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
                Bg_ClearTilemap(3);
                BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
                Task_Kill(task);
            }
            break;
        default:
            break;
    }
}

u32 PlayStats_Update(struct PlayStatsScreen *screen)
{
    if ((screen->flags & 1) == 0)
        screen->screenTimer++;
    if ((screen->flags & 2) == 0)
        screen->timer++;
    Callback_InvokeActor(screen, screen->callback);
    return 0;
}

static const u8 sPlayStatsWidgetPositions[8] = {0x90, 0x98, 0xA8, 0xB0, 0xB8, 0xC8, 0xD0, 0xD8};

void *memcpy(void *, const void *, u32);

void Bg_SetupLayers(u32, u32, void *, u32, u32, u32, void *);

u32 PlayStats_OnTaskDestroy(struct PlayStatsScreen *screen)
{
    PlayStats_RemoveAnimations(screen);
    return 0;
}

void PlayStats_LoadBackground(struct PlayStatsScreen *screen)
{
    u32 v[1];
    void *r;
    r = ScriptProc_Start(0xC091, 0x3536);
    screen->layerMap = r;
    v[0] = 0xb;
    Bg_SetupLayers(1, 0, r, 0, 0, 1, v);
}

void PlayStats_LoadPalette(struct PlayStatsScreen *screen)
{
    screen->palettes = ScriptProc_Start(0x92B3, 0x204) + 0x14;
    CpuSet(screen->palettes, gBgPaletteBuffer, 0x04000028);
}

void PlayStats_InitializeWidgets(struct PlayStatsScreen *screen)
{
    u8 data[8];
    struct SceneInputPackedPosition dims;
    int i;
    struct AnimSprite *animSprite;

    memcpy(data, sPlayStatsWidgetPositions, 8);
    dims.y = 0x38;
    dims.z = 0;

    for (i = 0; i <= 7; i++) {
        dims.x = data[i];
        AnimSprite_InitLinked(&screen->entries[i], &screen->resources[0], 0, 0x30, 0, 0, 0x3c,
                              &dims);
        AnimSprite_Hide(&screen->entries[i]);
    }

    AnimSprite_InitLinked(&screen->entries[8], &screen->resources[0], 0x3c, 0x30, 0, 0, 0x3c, NULL);

    animSprite = &screen->entries[9];
    AnimSprite_InitLinked(animSprite, &screen->resources[1], 0x80, 0x30, 0, 0, 0x3c, NULL);
    animSprite->flags |= 1;
}

void PlayStats_LoadResources(struct PlayStatsScreen *screen)
{
    struct AnimSpriteResource *r;
    r = ScriptProc_Start(0xCB05, 0xE2AB);
    screen->resources[0] = *r;
    ResourceHeader_Relocate(&screen->resources[0], r);
    r = ScriptProc_Start(0xCB05, 0x530D);
    screen->resources[1] = *r;
    ResourceHeader_Relocate(&screen->resources[1], r);
    PlayStats_InitializeWidgets(screen);
}

s32 PlayStats_Initialize(struct PlayStatsScreen *screen)
{
    s32 hours, minutes, seconds;
    s32 value, i;
    u8 c;

    if (Script_SeekToKeyword('e'))
        screen->script = Script_GetValue();
    screen->flags = 0;
    screen->screen = 0;
    screen->screenTimer = 0;
    screen->state = 0;
    screen->timer = 0;
    screen->mapId = -1;
    PlayStats_LoadBackground(screen);
    PlayStats_LoadPalette(screen);
    PlayStats_LoadResources(screen);
    hours = Div(gGameState->unk614, 216000);
    minutes = Div(gGameState->unk614, 3600) - hours * 60;
    seconds = Div(gGameState->unk614, 60) - hours * 3600 - minutes * 60;
    if (hours > 99) {
        screen->timeText[0] = '9';
        screen->timeText[1] = '9';
        screen->timeText[3] = '5';
        screen->timeText[4] = '9';
        screen->timeText[6] = '5';
        screen->timeText[7] = '9';
    } else {
        c = Mod(hours, 10) + '0';
        screen->timeText[1] = c;
        hours = Div(hours, 10);
        c = Mod(hours, 10) + '0';
        screen->timeText[0] = c;
        c = Mod(minutes, 10) + '0';
        screen->timeText[4] = c;
        minutes = Div(minutes, 10);
        c = Mod(minutes, 10) + '0';
        screen->timeText[3] = c;
        c = Mod(seconds, 10) + '0';
        screen->timeText[7] = c;
        seconds = Div(seconds, 10);
        c = Mod(seconds, 10) + '0';
        screen->timeText[6] = c;
    }
    screen->timeText[5] = ':';
    screen->timeText[2] = ':';
    screen->timeText[8] = 0;
    value = gGameState->unk520;
    if (value > 99999999)
        value = 99999999;
    for (i = 9; i >= 0; i--) {
        if (value == 0) {
            if (i == 9)
                screen->valueText[9] = '0';
            else
                screen->valueText[i] = ' ';
        } else if (i == 2 || i == 6) {
            screen->valueText[i] = ',';
        } else {
            c = Mod(value, 10) + '0';
            screen->valueText[i] = c;
            value = Div(value, 10);
        }
    }
    screen->valueText[10] = 0;
    PlayStats_SetState(screen, 0);
    if (Script_SeekToKeyword('s'))
        screen->scriptPc[0] = Script_GetPc();
    if (Script_SeekToKeyword('T'))
        screen->scriptPc[1] = Script_GetPc();
    if (Script_SeekToKeyword('p'))
        screen->scriptPc[2] = Script_GetPc();
    return 0;
}

struct PlayStatsScreen *PlayStats_Create(void)
{
    struct PlayStatsScreen *screen = Task_Create(0xb, sizeof(*screen));
    if (screen != 0) {
        Task_SetCallbacks(screen, (void (*)(void *))PlayStats_Update,
                          (void (*)(void *))PlayStats_OnTaskDestroy);
        if (PlayStats_Initialize(screen) < 0) {
            Task_Kill(screen);
            return 0;
        }
    }
    return screen;
}
