#include "global.h"
#include "ui/pause/scene_hud_display.h"

#define SceneHud_BlendPosition PauseMenu_SmoothPoint
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void SceneHud_BlendPosition(void *, void *, s32);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void PauseMenu_SwapItemSlots(void *, u32, u32);
void SceneHud_ShowActionPreview(void *);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_RefreshActionIcons(void *);
void PauseMenu_OnSwapSelectionUpdate(void);
void SceneHud_FinishActionSlide(struct SceneHudState *s)
{
    if (!s->actionTransferDelay) {
        Sound_PlaySong(0x38a);
    }
    s->actionTransferDelay++;
    if (s->actionTransferDelay <= 11) {
        s32 n = 12 - s->actionTransferDelay;
        SceneHud_BlendPosition(&s->motionWidgets[0].position, &s->actionTargets[0], n);
        SceneHud_BlendPosition(&s->motionWidgets[1].position, &s->actionTargets[1], n);
    } else {
        s->motionWidgets[0].flags |= 1;
        s->motionWidgets[1].flags |= 1;
        {
            u32 sel = s->actionSelection;
            unsigned long long off = 0x4387;
            u8 *a;
            a = (u8 *)s + off;
            PauseMenu_SwapItemSlots(s, sel, *a);
        }
        SceneHud_RefreshActionIcons(s);
        Hud_SetInteractionCallback(s, PauseMenu_OnSwapSelectionUpdate, 1);
        Inventory_InitializeSelectionGrid(s->actionInput, 1, 0);
        SceneHud_GetActionIconPosition(&s->categoryWidgets[5].position, s->actionCursor);
        SceneHud_ShowActionPreview(s);
        MenuDisplay_UpdateActionPrompt(s, 4);
        PauseMenu_AddSpriteFlags(s, 6, 1);
        MenuDisplay_SetPaletteOverrides(s, 1, 0, 0, 0);
    }
}
