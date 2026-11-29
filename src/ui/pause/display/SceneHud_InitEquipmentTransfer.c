#define SceneHud_SetWidgetPalette PauseMenu_SetSpritePalette
#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 Inventory_GetEquipmentId(u32);
void SceneHud_GetActionIconPosition(void *, int);
void PauseMenu_SetSpritePalette(struct AnimSprite *, u16);
void SceneHud_InitEquipmentTransfer(struct SceneHudState *p, s32 index, s32 from, s32 to)
{
    struct AnimSprite *w = &p->motionWidgets[index];
    w->flags &= ~1;
    Anim_LoadKeyframe(w, &p->motionResource, (u16)(Inventory_GetEquipmentId(from) + 0xf0), 1);
    SceneHud_GetActionIconPosition(&w->position, from);
    SceneHud_GetActionIconPosition(&p->actionTargets[index], to);
    PauseMenu_SetSpritePalette(w, p->categoryWidgets[from + 10].paletteBank);
}
