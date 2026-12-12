#include "engine/engine_pause.h"
#include "ui/widgets/selection_panel.h"
#include "engine/video/palette_pulse.h"
#include "scene/areas/area_effect_link.h"
#include "ui/dialogue/scrolling_dialogue.h"
#include "engine/runtime.h"
#include "script/script_utility.h"
#include "engine/math/monster_particle_random.h"

void TextWindow_StartPlayback(s32);

s32 TextWindow_Clear(s32);

u8 StateFlags_TestIndexedFlag(s32);

void CharacterModel_InitPalettes(void *, s32);

void ActorSprite_InitPartDrawings(void *, void *, u32);

void CharacterPreview_PositionParts(void *, void *, void *, s32);

void CharacterModel_SetAnimationFlags(void *, s32);

void CharacterModel_SetComponentRenderMode(void *, s32);

void SceneActorStyle_InitializeFromGameState(void *);

void CharacterModel_UpdatePairedAnimations(void *, s32);

void CharacterModel_RemoveAnimations(void *);

void PaletteFade_CycleMenuColors(struct CharacterPaletteCycle *cycle);

void Bg_SetLayerMap(u32, void *, u16);

void GameState_SetResultIndex(s32);

void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

void LinkSession_SetMenuRequest(u32);

s32 LinkSession_GetSessionState(void);

void RecordPanel_LoadBackground(void *);

void SelectionPanel_CreateTextWindows(void *);

void RecordPanel_ShowName(void *);

void RecordPanel_RefreshEntryLabels(void *);

void RecordPanel_DrawTime(void *);

void Video_DrawClockAndValueOnBackground(u32);

void ModifierMenu_InitSelectionSnapshot(void *, void *);

/* The last column per page. */
u8 gSelectionPanelMaxColumns[] = {5, 4};

static inline u8 SelectionPanel_IsEntryUnlocked(struct SelectionPanel *panel)
{
    if (StateFlags_TestIndexedFlag(SelectionPanel_GetSelection(panel)))
        return 1;
    return 0;
}

static inline u32 SelectionPanel_GetLinkModeFlag(void)
{
    return Engine_PauseBits(0x800);
}

static inline void SelectionPanel_RefreshBackgroundOnEntry(struct SelectionPanel *panel)
{
    if (panel->entering) {
        Bg_SetLayerMap(3, panel->backgroundResource, 1);
        BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
        RecordPanel_DrawTime(panel);
        Video_DrawClockAndValueOnBackground(3);
        panel->timer = 0;
        panel->pulseFrame = 0;
        panel->entering = 0;
    }
}

void SelectionPanel_ClearTextWindows(struct SelectionPanel *panel)
{
    s32 i;
    TextWindow_Clear(panel->windows[0]);
    for (i = 0; i < 6; i++)
        TextWindow_Clear(panel->windows[i + 1]);
}

void SelectionPanel_InitEntryIds(struct SelectionPanel *panel)
{
    panel->entryIds[0] = 0x1e;
    panel->entryIds[2] = 0x2f;
    panel->entryIds[3] = 0x1d;
    panel->entryIds[4] = 1;
    panel->entryIds[5] = 0x21;
    panel->entryIds[6] = 0x26;
    if (SelectionPanel_GetLinkModeFlag())
        panel->entryIds[1] = 0x20;
    else
        panel->entryIds[1] = 0x1f;
    panel->entryIds[7] = 0x41;
    panel->entryIds[8] = 0x42;
    panel->entryIds[9] = 0x7f;
}

void SelectionPanel_InitializeWidgets(struct SelectionPanel *panel)
{
    s32 i;
    void *t;
    t = ScriptProc_Start(0xCB05, 0x1289);
    panel->widgetScript = t;
    ResourceHeader_Relocate(&panel->widgetResource, t);
    for (i = 0; i <= 6; i++) {
        AnimSprite_InitLinked(&panel->widgets[i], &panel->widgetResource, panel->entryIds[i], 0x10,
                              1, 0, 0, 0);
        panel->cachedIds[i] = 0xFFFF;
    }
    panel->widgets[3].paletteBank = 0xA008;
    panel->widgets[3].palette = panel->widgetPalette;
    CpuSet(gPaletteBankData + 0x64E0, panel->widgetPalette, 0x04000008);
    t = ScriptProc_Start(0xCB05, 0x530D);
    panel->auxiliaryScript = t;
    ResourceHeader_Relocate(&panel->auxiliaryResource, t);
    for (i = 7; i <= 9; i++) {
        AnimSprite_InitLinked(&panel->widgets[i], &panel->auxiliaryResource, panel->entryIds[i],
                              0x10, 1, 0, 0, 0);
        panel->cachedIds[i] = 0xFFFF;
        if (SelectionPanel_GetLinkModeFlag())
            panel->widgets[i].flags |= 1;
    }
    panel->widgets[6].attribute1A = 0;
    panel->widgets[3].attribute1A = 0;
}

void SelectionPanel_PositionWidgets(struct SelectionPanel *panel)
{
    s32 i;
    for (i = 0; i <= 9; i++) {
        switch (i) {
            case 2:
                panel->widgets[i].position.x = 0;
                panel->widgets[i].position.y = -24;
                break;
            case 7:
                panel->widgets[i].position.x = 0x60;
                panel->widgets[i].position.y = 0x10;
                break;
            case 8:
                panel->widgets[i].position.x = 0x60;
                panel->widgets[i].position.y = 0x10;
                break;
            case 9:
                panel->widgets[i].position.x = 8;
                panel->widgets[i].position.y = 8;
                break;
            default:
                panel->widgets[i].position.x = 0;
                panel->widgets[i].position.y = 0;
                break;
        }
    }
}

void SelectionPanel_InitPreview(struct SelectionPanel *panel)
{
    struct SceneInputPackedPosition pos;
    struct CharacterPreviewActor *preview;
    u32 frame;
    if (SelectionPanel_GetLinkModeFlag()) {
        struct AreaEffectLinkState *source = gLinkSession;
        u8 *values;
        if (!source || source->unavailable != 1)
            return;
        values = source->outgoingPayload;
        if (!values)
            return;
        preview = &panel->preview;
        preview->kind = values[0];
        preview->form = values[2];
        preview->variant = values[1];
        preview->extra = values[4];
        preview->palette = values[3];
        frame = values[3];
        preview->model.playerIndex = 0;
    } else {
        preview = &panel->preview;
        SceneActorStyle_InitializeFromGameState(&preview->kind);
        frame = preview->palette;
        preview->model.playerIndex = 0;
    }
    pos.x = 0x30;
    pos.y = 0x50;
    pos.z = 0;
    ActorSprite_InitPartDrawings(preview, &preview->model, 0x3d99);
    CharacterPreview_PositionParts(preview, &preview->model, &pos, 0);
    CharacterModel_SetAnimationFlags(&preview->model, 0);
    CharacterModel_SetComponentRenderMode(&preview->model, 0);
    CharacterModel_InitPalettes(&preview->model, frame);
}

void SelectionPanel_HideDisplayObjects(struct SelectionPanel *panel)
{
    s32 i;
    for (i = 0; i < 10; i++)
        panel->widgets[i].flags |= 1;
    CharacterModel_SetAnimationFlags(&panel->preview.model, 1);
}

void SelectionPanel_RemoveWidgets(struct SelectionPanel *panel)
{
    s32 i;
    for (i = 0; i < 10; i++)
        Anim_Remove(&panel->widgets[i]);
}

void SelectionPanel_HandleInput(struct SelectionPanel *panel)
{
    s32 changed = 0;
    if (panel->maximumPage != 0) {
        if (gPadState[0].pressed & (DPAD_LEFT | L_BUTTON)) {
            panel->page--;
            if (panel->page < panel->minimumPage)
                panel->page = panel->maximumPage;
            changed = 1;
        } else if (gPadState[0].pressed & (DPAD_RIGHT | R_BUTTON)) {
            panel->page++;
            if (panel->page > panel->maximumPage)
                panel->page = panel->minimumPage;
            changed = 1;
        }
        if (changed) {
            if (panel->page == 0) {
                panel->entryIds[1] = 0x1f;
                panel->maximumColumn = gSelectionPanelMaxColumns[0];
            } else {
                panel->entryIds[1] = 0x20;
                panel->maximumColumn = gSelectionPanelMaxColumns[1];
            }
            if (panel->column > panel->maximumColumn)
                panel->column = panel->maximumColumn;
            AnimSprite_SelectGlyph(&panel->widgets[1], &panel->widgetResource, panel->entryIds[1]);
            RecordPanel_RefreshEntryLabels(panel);
        }
    }
    if (gPadState[0].pressed & DPAD_UP) {
        panel->column--;
        if (panel->column < 0)
            panel->column = panel->maximumColumn;
        changed = 1;
    } else if (gPadState[0].pressed & DPAD_DOWN) {
        panel->column++;
        if (panel->column > panel->maximumColumn)
            panel->column = 0;
        changed = 1;
    }
    if (gPadState[0].held & DPAD_UP) {
        if (panel->heldKeys & 0x80)
            panel->repeat = 0;
        else
            panel->repeat++;
        panel->heldKeys = 0x40;
    } else if (gPadState[0].held & DPAD_DOWN) {
        if (panel->heldKeys & 0x40)
            panel->repeat = 0;
        else
            panel->repeat++;
        panel->heldKeys = 0x80;
    } else {
        panel->repeat = 0;
    }
    if (panel->repeat > 10) {
        if (gPadState[0].held & DPAD_UP) {
            panel->column--;
            if (panel->column < 0)
                panel->column = panel->maximumColumn;
        } else if (gPadState[0].held & DPAD_DOWN) {
            panel->column++;
            if (panel->column > panel->maximumColumn)
                panel->column = 0;
        }
        changed = 1;
    }
    if (changed) {
        RecordPanel_DrawTime(panel);
        panel->repeat = 0;
        Sound_PlaySong(0xdc);
    }
    panel->widgets[3].position.y = panel->column << 4;
}

void SelectionPanel_InitializeTextState(struct SelectionPanel *panel)
{
    panel->lastDescription = 0xFF;
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestShow();
}

void SelectionPanel_UpdateDescription(struct SelectionPanel *panel)
{
    s32 selection = SelectionPanel_GetSelection(panel);
    if (selection < 0)
        selection = 0;
    if (panel->lastDescription != selection) {
        ScrollingDialogue_ClearScript();
        if (StateFlags_TestIndexedFlag(selection)) {
            ScrollingDialogue_SetScript(
                Text_LookupString(Script_ParseStringRef(panel->descriptionText) + selection));
        } else {
            ScrollingDialogue_SetScript(
                Text_LookupString(Script_ParseStringRef(panel->descriptionText) + 12));
        }
        panel->lastDescription = selection;
    }
}

s32 SelectionPanel_GetSelection(struct SelectionPanel *panel)
{
    s32 index;
    switch (panel->page) {
        case 0:
            index = 0;
            break;
        case 1:
            index = 6;
            break;
        default:
            return 0;
    }
    index += panel->column;
    return index;
}

void SelectionPanel_Close(struct SelectionPanel *panel)
{
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    SelectionPanel_HideDisplayObjects(panel);
    LinkSession_SetMenuRequest(1);
    Task_Kill(panel);
}

void SelectionPanel_CommitSelection(struct SelectionPanel *panel)
{
    struct AreaEffectLinkState *context = gLinkSession;
    if (context && context->unavailable == 1) {
        if (context->configuration.menu.exchangeValue) {
            if (panel->column > 4)
                panel->column = Mod(ParticleRandom_ReadSample((const u16 *)RANDOM_TABLE_ADDR), 5);
            /* This protocol writes only the low byte of the shared exchange word. */
            context->configuration.menu.exchangeValue[0] = SelectionPanel_GetSelection(panel);
        }
    }
}

void SelectionPanel_RunSelectionScript(struct SelectionPanel *panel)
{
    s32 value;
    struct ScriptUtilityArguments args;
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    SelectionPanel_HideDisplayObjects(panel);
    if (panel->selectionScript) {
        value = SelectionPanel_GetSelection(panel);
        args.count = 1;
        args.values = &value;
        Script_Call(panel->selectionScript, &args);
        SelectionPanel_SetState(panel, SelectionPanel_OnTransitionIdle, SELECTION_PANEL_SCRIPT);
    }
}

void SelectionPanel_RunCancelScript(struct SelectionPanel *panel)
{
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    SelectionPanel_HideDisplayObjects(panel);
    if (panel->cancelScript) {
        Script_Call(panel->cancelScript, 0);
        SelectionPanel_SetState(panel, SelectionPanel_OnTransitionIdle, SELECTION_PANEL_SCRIPT);
    }
}

void SelectionPanel_OnCloseRequested(struct SelectionPanel *panel)
{
    if (panel->entering) {
        SelectionPanel_CommitSelection(panel);
        SelectionPanel_Close(panel);
        panel->entering = 0;
    }
}

void SelectionPanel_UpdateConfirmTransition(struct SelectionPanel *panel)
{
    if (panel->entering) {
        ScreenTransition_SendCommand(3, 4, 4, 4, 4, 0xffff, 0);
        GameState_SetResultIndex(panel->column + panel->page * 6);
        panel->timer = 0;
        panel->entering = 0;
    }
    CharacterModel_UpdatePairedAnimations(&panel->preview.model, 0);
    PaletteFade_CycleMenuColors(&panel->paletteCycle);
    Palette_UpdateHighlightPulse(&panel->widgetPalette[12], &panel->pulseFrame);
    if (panel->timer <= 31)
        ++panel->timer;
    else
        SelectionPanel_RunSelectionScript(panel);
}

void SelectionPanel_UpdateCancelTransition(struct SelectionPanel *panel)
{
    if (panel->entering) {
        ScreenTransition_SendCommand(3, 4, 4, 4, 4, 0xffff, 0);
        panel->timer = 0;
        panel->entering = 0;
    }
    CharacterModel_UpdatePairedAnimations(&panel->preview.model, 0);
    PaletteFade_CycleMenuColors(&panel->paletteCycle);
    Palette_UpdateHighlightPulse(&panel->widgetPalette[12], &panel->pulseFrame);
    if (panel->timer <= 31)
        ++panel->timer;
    else
        SelectionPanel_RunCancelScript(panel);
}

void SelectionPanel_OnTransitionIdle(void)
{
}

void SelectionPanel_UpdateInput(struct SelectionPanel *panel)
{
    void (*cb)(struct SelectionPanel *);
    SelectionPanel_RefreshBackgroundOnEntry(panel);
    CharacterModel_UpdatePairedAnimations(&panel->preview.model, 0);
    PaletteFade_CycleMenuColors(&panel->paletteCycle);
    Palette_UpdateHighlightPulse(&panel->widgetPalette[12], &panel->pulseFrame);
    if (panel->timer < 30) {
        panel->timer++;
        return;
    }
    SelectionPanel_HandleInput(panel);
    SelectionPanel_UpdateDescription(panel);
    panel->previousSelection = panel->selection;
    if (gPadState[0].pressed & A_BUTTON) {
        if (SelectionPanel_IsEntryUnlocked(panel)) {
            Sound_PlaySong(0xdd);
            if (SelectionPanel_GetLinkModeFlag()) {
                SelectionPanel_SetState(panel, SelectionPanel_OnCloseRequested,
                                        SELECTION_PANEL_CONFIRM);
            } else {
                SelectionPanel_SetState(panel, SelectionPanel_UpdateConfirmTransition,
                                        SELECTION_PANEL_CONFIRM);
            }
        } else {
            Sound_PlaySong(0x192);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        if (!SelectionPanel_GetLinkModeFlag()) {
            cb = SelectionPanel_UpdateCancelTransition;
            panel->update = cb;
            panel->entering = 1;
            panel->state = SELECTION_PANEL_CANCEL;
            Sound_PlaySong(0xde);
        }
    }
}

s32 SelectionPanel_Update(struct SelectionPanel *panel)
{

    if (SelectionPanel_GetLinkModeFlag()) {
        if (LinkSession_GetSessionState() == 0) {
            ScrollingDialogue_HideImmediately();
            Task_Kill(panel);
            return -1;
        }
    }
    if (panel->update != 0)
        panel->update(panel);
    return 1;
}

s32 SelectionPanel_OnDestroy(struct SelectionPanel *panel)
{
    SelectionPanel_ClearTextWindows(panel);
    SelectionPanel_RemoveWidgets(panel);
    CharacterModel_RemoveAnimations(&panel->preview.model);
    gConfirmPanel = 0;
    return 1;
}

s32 SelectionPanel_InitializeFromScript(struct SelectionPanel *panel)
{
    if (Script_SeekToKeyword('s')) {
        panel->sourceScript = Script_GetTextSourcePc();
        if (panel->sourceScript == 0)
            return -1;
    }
    if (Script_SeekToKeyword('c')) {
        panel->contextScript = Script_GetTextSourcePc();
        if (panel->contextScript == 0)
            return -1;
    }
    if (Script_SeekToKeyword('a')) {
        panel->descriptionText = Script_GetTextSourcePc();
        if (panel->descriptionText == 0)
            return -1;
    }
    if (Script_SeekToKeyword('n')) {
        panel->nameScript = Script_GetPc();
        if (panel->nameScript == 0)
            return -1;
    }
    if (SelectionPanel_GetLinkModeFlag()) {
        panel->page = 1;
        panel->maximumPage = 0;
        panel->maximumColumn = 5;
        panel->repeat = 0;
        panel->heldKeys = 0;
        panel->column = 0;
    } else {
        panel->page = 0;
        panel->maximumPage = 1;
        panel->maximumColumn = 5;
        panel->repeat = 0;
        panel->heldKeys = 0;
        panel->column = 0;
    }
    panel->selectionScript = Script_GetKeywordValue('e', 0);
    panel->cancelScript = Script_GetKeywordValue('C', 0);
    Bg_ClearTilemap(3);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(0);
    RecordPanel_LoadBackground(panel);
    SelectionPanel_InitEntryIds(panel);
    SelectionPanel_InitializeWidgets(panel);
    SelectionPanel_InitPreview(panel);
    SelectionPanel_PositionWidgets(panel);
    ModifierMenu_InitSelectionSnapshot(&panel->paletteCycle, panel->paletteResource);
    SelectionPanel_CreateTextWindows(panel);
    RecordPanel_ShowName(panel);
    SelectionPanel_InitializeTextState(panel);
    SelectionPanel_UpdateDescription(panel);
    SelectionPanel_SetState(panel, SelectionPanel_UpdateInput, SELECTION_PANEL_INPUT);
    panel->widgets[9].flags |= 1;
    if (Script_GetKeywordValue('f', 0)) {
        ScreenTransition_SendCommand(2, 5, 4, 4, 4, 0xFFFF, 0);
    }
    gConfirmPanel = panel;
    return 1;
}

struct SelectionPanel *SelectionPanel_Create(void)
{
    struct SelectionPanel *panel;
    if (gConfirmPanel != 0)
        return gConfirmPanel;
    panel = Task_Create(0xb, 0xd38);
    if (panel != 0) {
        Task_SetCallbacks(panel, (void (*)(void *))SelectionPanel_Update,
                          (void (*)(void *))SelectionPanel_OnDestroy);
        if (SelectionPanel_InitializeFromScript(panel) < 0) {
            Task_Kill(panel);
            return 0;
        }
    }
    return panel;
}
