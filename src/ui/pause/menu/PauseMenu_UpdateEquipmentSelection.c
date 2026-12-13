#include "global.h"
#include "engine/video/palette_pulse.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "player/player.h"
#include "engine/video/render.h"

void Hud_DrawHealthRatio(struct SceneHudState *, s32, s32, s32);
void Hud_DrawEnergyRatio(struct SceneHudState *, s32, s32, s32);
void Hud_DrawPlayerValue(struct SceneHudState *, s32, s32, s32);
void PauseMenu_FinishEquipmentSelection(struct SceneHudState *);
s32 PauseMenu_GetSelectedListEntryType(struct SceneHudState *);
void SelectionPanel_RefreshVisibleEntries(struct SceneHudState *);
void SceneHud_RefreshSecondaryOptions(struct SceneHudState *);
void SelectionPanel_RefreshSecondaryEntries(struct SceneHudState *);
void SceneHud_TickWidgetSlides(struct SceneHudState *);

static inline s32 Player_IsEquipmentLocked(struct Player *owner)
{
    if (gEngineFlags & 0x1000)
        goto zero;
    if ((u8)(owner->actionMode - 1) <= 1)
        goto one;
zero:
    return 0;
one:
    return 1;
}
static inline s32 PauseMenu_IsEquipmentLocked(struct SceneHudState *p)
{
    if (gEngineFlags & 0x1000)
        goto zero;
    if ((u8)(p->actionOwner->actionMode - 1) <= 1)
        goto one;
zero:
    return 0;
one:
    return 1;
}

void PauseMenu_UpdateEquipmentSelection(struct SceneHudState *p)
{
    Hud_DrawHealthRatio(p, 0, 3, 1);
    Hud_DrawEnergyRatio(p, 0, 3, 2);
    Hud_DrawPlayerValue(p, 0, 3, 3);
    if (!(gPadState[0].held & SELECT_BUTTON) && !p->primarySlideTimer && !p->secondarySlideTimer &&
        !p->tertiarySlideTimer) {
        PauseMenu_FinishEquipmentSelection(p);
    } else {
        if ((gPadState[0].pressed & L_BUTTON) && !p->primarySlideTimer && p->primaryVisible) {
            struct Player *owner = p->actionOwner;
            if (owner->actionRequest.blocked || Player_IsEquipmentLocked(owner)) {
                Sound_PlaySong(0x192);
            } else {
                Sound_PlaySong(0x10B);
                p->primarySelection++;
                if (p->primarySelection >= p->primaryVisible)
                    p->primarySelection = 0;
                *p->primarySelectionOutput = p->primaryOptions[p->primarySelection].value;
                p->primarySlideTimer = 8;
                SelectionPanel_RefreshVisibleEntries(p);
            }
        }
        if ((gPadState[0].pressed & R_BUTTON) && !p->secondarySlideTimer && p->secondaryCount) {
            if (PauseMenu_IsEquipmentLocked(p)) {
                Sound_PlaySong(0x192);
            } else {
                Sound_PlaySong(0x10B);
                p->selection++;
                if (p->selection >= p->secondaryCount)
                    p->selection = 0;
                {
                    s16 *out = &gGameState->itemSlot;
                    *out = p->secondaryOptions[p->selection].value;
                }
                p->secondarySlideTimer = 8;
                SceneHud_RefreshSecondaryOptions(p);
            }
        }
        if (PauseMenu_GetSelectedListEntryType(p) && (gPadState[0].pressed & B_BUTTON) &&
            p->tertiaryVisible) {
            if (PauseMenu_IsEquipmentLocked(p)) {
                Sound_PlaySong(0x192);
            } else {
                Sound_PlaySong(0x10B);
                p->tertiarySelection++;
                if (p->tertiarySelection >= p->tertiaryVisible)
                    p->tertiarySelection = 0;
                {
                    s16 *out = &gGameState->selectedLensSlot;
                    *out = (s8)p->tertiaryOptions[p->tertiarySelection].slot;
                }
                p->tertiarySlideTimer = 8;
                SelectionPanel_RefreshSecondaryEntries(p);
            }
        }
    }
    SceneHud_TickWidgetSlides(p);
    Palette_UpdateHighlightPulse(gBgPaletteBank13Color2, &p->unknown13F0);
}
