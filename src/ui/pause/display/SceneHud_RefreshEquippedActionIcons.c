#define gAnimationPaletteData gPaletteBankData
#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
s32 Frame_GetAction(s32);
s32 Lens_GetInventorySlot(s32);
void SceneHud_RefreshEquippedActionIcons(struct SceneHudState *p)
{
    s32 slot, frameSlot, lensSlot, frameAction, lensId;
    struct AnimSprite *w;
    void *resource;
    if (gGameState->itemSlot <= 7)
        slot = 0;
    else
        slot = gGameState->itemSlot - 8;
    frameSlot = (&gGameState->equippedSlots[8])[slot];
    lensSlot = *(gGameState->equippedLensSlots + gGameState->selectedLensSlot);
    if (frameSlot == -1 || lensSlot == -1) {
        AnimSprite_Hide(&p->comparisonFrameWidget);
        AnimSprite_Hide(&p->comparisonLensWidget);
    } else {
        frameAction = Frame_GetAction(frameSlot);
        lensId = Lens_GetInventorySlot(lensSlot);
        w = &p->comparisonFrameWidget;
        resource = &p->comparisonResource;
        Anim_LoadKeyframe(w, resource, (u16)(frameAction + 1), 0);
        w->flags &= ~1;
        if (lensId <= 5)
            Anim_LoadKeyframe(&p->comparisonLensWidget, resource, 0, 0);
        else
            Anim_LoadKeyframe(&p->comparisonLensWidget, resource, 1, 0);
        AnimSprite_Show(&p->comparisonLensWidget);
        if (lensId <= 5)
            CpuSet(gPaletteBankData + ((0x349 + lensId) << 5), p->comparisonPalette, 0x4000008);
        else
            CpuSet(gPaletteBankData + ((0x18A + lensId) << 5), p->comparisonPalette, 0x4000008);
        p->comparisonLensWidget.paletteBank = 0xB000;
        p->comparisonLensWidget.palette = p->comparisonPalette;
    }
}
