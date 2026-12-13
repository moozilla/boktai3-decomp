#include "ui/world_map.h"
#include "engine/video/render.h"

void Palette_InterpolateBanks(void *, void *, void *, int, int);

void Bg_ResetDisplay(void);

void Hud_SetMode(s32);

u8 *BgGfx_LoadMapCached(u16);

void Bg_SetupLayers(int, int, void *, int, int, int, void *);

void Bg_SetPriority(u32, s32);

void BgGfx_LoadTilemapAtPosition(s32, s32, s32);

void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

void Video_SetRenderCallbacks(s32, void *, void *, void *);

void SpriteOam_QueueProjectedSprites(void);

void Sprite_RenderScaledList(void);

void sub_08219624(void);

s32 SunClock_GetPhase(void);

static const struct MenuCursorEntry sWorldMapCursorEntries[9] = {
    {44, 96, {32, 84, 58, 102, 1, 4}},     {64, 130, {54, 120, 80, 142, 5}},
    {132, 88, {120, 78, 148, 90, 4, 3}},   {192, 64, {178, 42, 210, 76, 2, 5}},
    {56, 64, {32, 32, 90, 80, 0, 2}},      {200, 112, {178, 102, 214, 132, 3, 1}},
    {112, 32, {94, 8, 120, 40, 2, 3}},     {160, 24, {136, 8, 192, 24, 2, 3}},
    {128, 136, {116, 120, 144, 156, 5, 1}}};

void *memcpy(void *, const void *, u32);

static inline u32 Test(struct MenuCursor *cursor, u32 mask)
{
    return cursor->stateFlags & mask;
}

static inline u32 Entry_TestFlags(struct MenuCursorEntry *entry, u32 mask)
{
    return entry->bounds.flags & mask;
}

void PositionMotion_InitTimedInterpolation(struct PositionMotion *motion,
                                           struct ContactPosition *position,
                                           struct ContactPosition *from, struct ContactPosition *to,
                                           u16 duration)
{
    motion->position = position;
    motion->from = *from;
    motion->to = *to;
    *position = *from;
    motion->mode = 0xc;
    motion->duration = duration;
    motion->timer = 0;
    motion->active = 1;
}

void WorldMap_SetUpdate(struct WorldMapMenu *menu, void (*update)(struct WorldMapMenu *))
{
    menu->update = update;
    menu->timer = 0;
}

void WorldMap_ShowIndicators(struct WorldMapMenu *menu)
{
    menu->animations[1].flags &= ~1;
    AnimSprite_Show(&menu->animations[2]);
    AnimSprite_Show(&menu->animations[3]);
    AnimSprite_Show(&menu->animations[4]);
    AnimSprite_Show(&menu->animations[5]);
    AnimSprite_Show(&menu->animations[8]);
    menu->animations[0].flags &= ~1;
    AnimSprite_Show(&menu->animations[10]);
    AnimSprite_Show(&menu->animations[9]);
    AnimSprite_Show(&menu->animations[11]);
}

void WorldMap_UpdateIndicators(struct WorldMapMenu *menu)
{
    u32 available = menu->availableEntries;
    struct AnimSpriteResource *resource = &menu->resource;
    struct AnimSprite *sprites = menu->animations;
    struct MenuCursorEntry *entry;
    if (available & 2)
        Anim_LoadKeyframe(&sprites[1], resource, 14, 0);
    else
        Anim_LoadKeyframe(&sprites[1], resource, 13, 0);
    if (available & 4)
        Anim_LoadKeyframe(&sprites[2], resource, 16, 0);
    else
        Anim_LoadKeyframe(&sprites[2], resource, 15, 0);
    if (available & 8)
        Anim_LoadKeyframe(&sprites[3], resource, 18, 0);
    else
        Anim_LoadKeyframe(&sprites[3], resource, 17, 0);
    if (available & 16)
        Anim_LoadKeyframe(&sprites[4], resource, 20, 0);
    else
        Anim_LoadKeyframe(&sprites[4], resource, 19, 0);
    if (available & 32)
        Anim_LoadKeyframe(&sprites[5], resource, 22, 0);
    else
        Anim_LoadKeyframe(&sprites[5], resource, 21, 0);
    if (available & 64) {
        Anim_LoadKeyframe(&sprites[6], resource, 23, 0);
        AnimSprite_Show(&sprites[6]);
    } else
        AnimSprite_Hide(&sprites[6]);
    if (available & 128) {
        Anim_LoadKeyframe(&sprites[7], resource, 24, 0);
        AnimSprite_Show(&sprites[7]);
    } else
        AnimSprite_Hide(&sprites[7]);
    if (available & 256) {
        Anim_LoadKeyframe(&sprites[8], resource, 26, 0);
        AnimSprite_Show(&sprites[8]);
    } else
        AnimSprite_Hide(&sprites[8]);
    if (available & 1)
        Anim_LoadKeyframe(&sprites[0], resource, 28, 0);
    else
        Anim_LoadKeyframe(&sprites[0], resource, 27, 0);
    if (menu->selection >= 0 && Test(menu->selectionCursor, 2)) {
        AnimSprite_Show(&sprites[9]);
        Anim_LoadKeyframe(&sprites[9], resource, (u16)(menu->selection + 29), 0);
    } else
        AnimSprite_Hide(&sprites[9]);
    if (menu->update == WorldMap_UpdateTimedEffect || !menu->update) {
        AnimSprite_Hide(&menu->animations[11]);
        AnimSprite_Hide(&menu->animations[12]);
    } else {
        sprites = &menu->animations[11];
        entry = MenuCursor_GetEntry(menu->selectionCursor, menu->initialSelection);
        if (entry) {
            sprites->width = entry->x;
            sprites->height = entry->y;
            AnimSprite_Show(sprites);
        } else {
            sprites->width = 0;
            sprites->height = 0;
            AnimSprite_Hide(sprites);
        }
        if ((u16)menu->cancelSelection <= 8) {
            sprites = &menu->animations[12];
            entry = MenuCursor_GetEntry(menu->selectionCursor, menu->cancelSelection);
            if (entry) {
                sprites->width = entry->x + 16;
                sprites->height = entry->y;
                AnimSprite_Show(sprites);
            } else {
                sprites->width = 0;
                sprites->height = 0;
                AnimSprite_Hide(sprites);
            }
        } else
            AnimSprite_Hide(&menu->animations[12]);
    }
}

void WorldMap_BlendPaletteBanks(u8 *output, u8 *from, u8 *to, int amount, int shift, int bankCount)
{
    int bank;
    for (bank = 0; bank < bankCount; bank++) {
        Palette_InterpolateBanks(output + bank * 32, from + bank * 32, to + bank * 32, amount,
                                 shift);
    }
}

/* Bytes of one 16-color palette bank. */
#define PALETTE_BANK_SIZE 0x20

void WorldMap_ApplyPalettePhase(struct WorldMapMenu *menu, u32 phase)
{
    u8 *base = menu->palettes;
    u8 *extra;
    u32 flags = menu->availableEntries;
    if (flags & 0x80)
        extra = base + 9 * PALETTE_BANK_SIZE;
    else
        extra = 0;
    switch (phase) {
        case 0:
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base, base + 6 * PALETTE_BANK_SIZE,
                                       0x30, 6, 3);
            if (extra)
                WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE,
                                           base + 2 * PALETTE_BANK_SIZE, extra, 0x30, 6, 1);
            break;
        case 1:
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base, base + 6 * PALETTE_BANK_SIZE,
                                       0x10, 6, 3);
            if (extra)
                WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE,
                                           base + 2 * PALETTE_BANK_SIZE, extra, 0x10, 6, 1);
            break;
        case 2:
            CpuSet(base, gBgPaletteBuffer, CPU_SET_32BIT | (3 * PALETTE_BANK_SIZE / 4));
            break;
        case 3:
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base, base + 3 * PALETTE_BANK_SIZE,
                                       0x10, 6, 3);
            break;
        case 4:
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base + 3 * PALETTE_BANK_SIZE,
                                       base + 6 * PALETTE_BANK_SIZE, 0x30, 6, 3);
            if (extra)
                WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE,
                                           base + 5 * PALETTE_BANK_SIZE, extra, 0x30, 6, 1);
            break;
        case 5:
            CpuSet(base + 6 * PALETTE_BANK_SIZE, gBgPaletteBuffer,
                   CPU_SET_32BIT | (3 * PALETTE_BANK_SIZE / 4));
            if (extra)
                CpuSet(base + 9 * PALETTE_BANK_SIZE, (u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE,
                       CPU_SET_32BIT | (PALETTE_BANK_SIZE / 4));
            break;
    }
}

void WorldMap_BlendTimedPalettes(struct WorldMapMenu *menu)
{
    u8 *base = menu->palettes;
    u8 *extra;
    u32 flags = menu->availableEntries;
    if (flags & 0x80)
        extra = base + 9 * PALETTE_BANK_SIZE;
    else
        extra = 0;
    switch (menu->mode) {
        case 0:
        case 2:
            if (!extra)
                extra = base + 8 * PALETTE_BANK_SIZE;
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base + 3 * PALETTE_BANK_SIZE,
                                       base + 6 * PALETTE_BANK_SIZE, menu->elapsed, menu->shift, 2);
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE,
                                       base + 5 * PALETTE_BANK_SIZE, extra, menu->elapsed,
                                       menu->shift, 1);
            break;
        case 1:
        case 3:
            if (!extra)
                extra = base + 8 * PALETTE_BANK_SIZE;
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer, base + 6 * PALETTE_BANK_SIZE, base,
                                       menu->elapsed, menu->shift, 2);
            WorldMap_BlendPaletteBanks((u8 *)gBgPaletteBuffer + 2 * PALETTE_BANK_SIZE, extra,
                                       base + 2 * PALETTE_BANK_SIZE, menu->elapsed, menu->shift, 1);
            break;
    }
}

void WorldMap_ProcessConfirm(struct WorldMapMenu *menu)
{
    if (gPadState[0].pressed & A_BUTTON) {
        struct MenuCursor *cursor = menu->selectionCursor;
        u32 mask = 4;
        if (cursor->stateFlags & mask)
            Sound_PlaySong(0x192);
        else if ((cursor->stateFlags & 2) && menu->selection >= 0) {
            if (menu->entryValues[menu->selection])
                WorldMap_BeginFadeOut(menu);
            MenuCursor_SetSelectionFlag(menu->selectionCursor);
        }
    }
}

void WorldMap_OnUnusedTransition(void)
{
}

void WorldMap_InitializeAnimations(struct WorldMapMenu *menu)
{
    struct AnimSpriteResource *resource = ScriptProc_Start(0xcb05, 0xa2db);
    if (resource) {
        struct AnimSprite *anim;
        void *palette;
        s32 i;
        menu->resource = *resource;
        ResourceHeader_Relocate(&menu->resource, resource);
        anim = menu->animations;
        palette = gPaletteBankData + 0x63c0;
        for (i = 0; i < 13; i++) {
            AnimSprite_InitLinked(anim, &menu->resource, 0, 0x10, 2, 0, 0x3c, 0);
            anim->palette = palette;
            anim->attribute1A = 3;
            anim++;
        }
        Anim_LoadKeyframe(&menu->animations[10], &menu->resource, 12, 0);
        menu->animations[10].attribute1A = 1;
        Anim_LoadKeyframe(&menu->animations[9], &menu->resource, 30, 0);
        menu->animations[9].attribute1A = 2;
        Anim_LoadKeyframe(&menu->animations[11], &menu->resource, 0, 0);
        menu->animations[11].attribute1A = 2;
        Anim_LoadKeyframe(&menu->animations[12], &menu->resource, 1, 0);
        menu->animations[12].attribute1A = 2;
    }
}

void WorldMap_InitializeBackground(struct WorldMapMenu *menu)
{
    u8 *background;
    s32 config[2];
    Bg_DisableDisplay(0xf00);
    Bg_ResetDisplay();
    Hud_SetMode(7);
    Bg_EnableDisplay(0xd00);
    background = BgGfx_LoadMapCached(0xdcf7);
    config[0] = 1;
    config[1] = 0;
    Bg_SetupLayers(1, 0, background, 0, 0, 2, config);
    Bg_SetPriority(3, 3);
    Bg_SetPriority(2, 2);
    menu->palettes = (u8 *)ScriptProc_Start(0x92b3, 0x7e1e) + 0x14;
    CpuSet(menu->palettes, gBgPaletteBuffer, 0x04000080);
}

void WorldMap_ConfigureDisplay(void)
{
    BgGfx_LoadTilemapAtPosition(3, 8, 0x48);
    BgGfx_LoadTilemapAtPosition(2, 0, 0);
    BgGfx_LoadTilemapAtPosition(0, 0, 0);
    Hud_SetMode(7);
}

void WorldMap_BeginFadeIn(struct WorldMapMenu *menu)
{
    ScreenTransition_SendCommand(2, 5, 4, 4, 4, 0xFFFF, 0);
    WorldMap_SetUpdate(menu, WorldMap_UpdateOpeningDelay);
}

void WorldMap_BeginFadeOut(struct WorldMapMenu *menu)
{
    ScreenTransition_SendCommand(3, 5, 4, 4, 4, 0xFFFF, 0xFFFF);
    WorldMap_SetUpdate(menu, WorldMap_UpdateScriptDelay);
}

void WorldMap_BeginSelection(struct WorldMapMenu *menu)
{
    if (menu->inputDisabled == 0)
        MenuCursor_EnableInput(menu->selectionCursor);
    WorldMap_SetUpdate(menu, WorldMap_UpdateSelection);
}

void WorldMap_StartTimedEffect(struct WorldMapMenu *menu, s32 shift, s32 mode)
{
    if (shift > 0)
        menu->shift = shift;
    else
        menu->shift = 7;
    menu->elapsed = 0;
    menu->mode = mode;
    menu->inputDisabled = 1;
    MenuCursor_Hide(menu->selectionCursor);
    AnimSprite_Hide(&menu->animations[11]);
    AnimSprite_Hide(&menu->animations[12]);
    WorldMap_SetUpdate(menu, WorldMap_UpdateTimedEffect);
}

void WorldMap_UpdateTimedEffect(struct WorldMapMenu *menu)
{
    WorldMap_BlendTimedPalettes(menu);
    menu->elapsed++;
    if (menu->elapsed > (1 << menu->shift))
        WorldMap_SetUpdate(menu, 0);
}

void WorldMap_UpdateSelection(struct WorldMapMenu *menu)
{
    s32 selectedIndex;
    if (menu->selectionCursor == 0)
        selectedIndex = -1;
    else
        selectedIndex = menu->selectionCursor->selectedIndex;
    menu->selection = selectedIndex;
    WorldMap_ProcessConfirm(menu);
}

void WorldMap_UpdateOpeningDelay(struct WorldMapMenu *menu)
{
    s32 selectedIndex;
    if (menu->selectionCursor == 0)
        selectedIndex = -1;
    else
        selectedIndex = menu->selectionCursor->selectedIndex;
    menu->selection = selectedIndex;
    menu->timer++;
    if (menu->timer > 0x3c)
        WorldMap_BeginSelection(menu);
}

void WorldMap_UpdateScriptDelay(struct WorldMapMenu *menu)
{
    menu->timer++;
    if (menu->timer > 0x3c)
        Script_Call(menu->entryValues[menu->selection], 0);
}

void WorldMap_OnUpdate(struct WorldMapMenu *menu)
{
    WorldMap_ConfigureDisplay();
    WorldMap_UpdateIndicators(menu);
    if (menu->update)
        Callback_InvokeActor(menu, menu->update);
}

void WorldMap_Destroy(struct WorldMapMenu *menu)
{
    s32 i;
    for (i = 0; i < 13; i++) {
        if (menu->animations[i].active)
            Anim_Remove(&menu->animations[i]);
    }
    if (menu->selectionCursor)
        menu->selectionCursor = 0;
    gSelectionPanel = 0;
}

void WorldMap_CreateSelectionCursor(struct WorldMapMenu *menu, s32 selection)
{
    struct MenuCursorEntry entries[9];
    s32 i;
    memcpy(entries, sWorldMapCursorEntries, sizeof(entries));
    for (i = 0; i < 9; i++) {
        if (menu->availableEntries & (1 << i))
            entries[i].bounds.flags = 0;
        else if (i >= 6 && i <= 8)
            entries[i].bounds.flags |= 3;
        else
            entries[i].bounds.flags |= 2;
    }
    if (!Entry_TestFlags(&entries[8], 1)) {
        entries[1].bounds.previous = 8;
        entries[5].bounds.next = 8;
    }
    if (!Entry_TestFlags(&entries[6], 1)) {
        entries[2].bounds.next = 6;
        if (!Entry_TestFlags(&entries[7], 1))
            entries[6].bounds.next = 7;
        else
            entries[3].bounds.previous = 6;
    }
    if (!Entry_TestFlags(&entries[7], 1)) {
        entries[3].bounds.previous = 7;
        if (!Entry_TestFlags(&entries[6], 1))
            entries[7].bounds.previous = 6;
        else
            entries[2].bounds.next = 7;
    }
    menu->selectionCursor = MenuCursor_Create(1, selection, 9, entries);
}

s32 WorldMap_InitializeFromScript(struct WorldMapMenu *menu, void *arg)
{
    s32 i;
    Video_SetRenderCallbacks(0, SpriteOam_QueueProjectedSprites, Sprite_RenderScaledList,
                             sub_08219624);
    WorldMap_InitializeBackground(menu);
    WorldMap_InitializeAnimations(menu);
    if (Script_SeekToKeyword('p')) {
        for (i = 0; i < 9; i++)
            menu->entryValues[i] = Script_GetValue();
    } else {
        for (i = 0; i < 9; i++)
            menu->entryValues[i] = 0;
    }
    if (Script_SeekToKeyword('P'))
        menu->initialSelection = Script_GetValue();
    else
        menu->initialSelection = 0;
    if (Script_SeekToKeyword('C'))
        menu->cancelSelection = Script_GetValue();
    else
        menu->cancelSelection = -1;
    if (Script_SeekToKeyword('c') && Script_GetValue() == 0)
        menu->inputDisabled = 1;
    menu->availableEntries = 0;
    if (Script_SeekToKeyword('f')) {
        for (i = 0; i < 9; i++) {
            if (Script_GetValue())
                menu->availableEntries |= 1 << i;
        }
    }
    menu->selection = menu->initialSelection;
    menu->unknown524 = 0;
    if (Script_SeekToKeyword('b'))
        WorldMap_ApplyPalettePhase(menu, Script_GetValue());
    else
        WorldMap_ApplyPalettePhase(menu, SunClock_GetPhase());
    WorldMap_CreateSelectionCursor(menu, menu->initialSelection);
    MenuCursor_Hide(menu->selectionCursor);
    WorldMap_BeginFadeIn(menu);
    return 0;
}

void WorldMap_StartTimedEffectFromScript(void)
{
    struct WorldMapMenu *menu = gSelectionPanel;
    if (menu) {
        if (Script_SeekToKeyword('f')) {
            s32 mode = Script_GetValue();
            WorldMap_StartTimedEffect(menu, Script_GetKeywordValue('t', 7), mode);
        }
    }
}

void WorldMap_SetVisibleFromScript(void)
{
    struct WorldMapMenu *menu = (void *)gSelectionPanel;
    if (!menu)
        return;
    if (!menu->selectionCursor)
        return;
    if (Script_GetKeywordValue('v', 0)) {
        menu->inputDisabled = 0;
        MenuCursor_EnableInput(menu->selectionCursor);
    } else {
        menu->inputDisabled = 1;
        MenuCursor_Hide(menu->selectionCursor);
    }
}

struct WorldMapMenu *WorldMap_Create(void *arg)
{
    struct WorldMapMenu *menu;
    if (gSelectionPanel)
        return 0;
    menu = Task_Create(8, sizeof(*menu));
    if (menu) {
        Task_SetCallbacks(menu, (void (*)(void *))WorldMap_OnUpdate,
                          (void (*)(void *))WorldMap_Destroy);
        if (WorldMap_InitializeFromScript(menu, arg) < 0) {
            Task_Kill(menu);
            return 0;
        }
    }
    gSelectionPanel = menu;
    return menu;
}
