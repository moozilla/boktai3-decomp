#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 Inventory_GetConsumableId(u32);
void SceneHud_GetActionIconPosition(void *, int);
void PauseMenu_SetSpritePalette(void *, u16);
void SceneHud_PrepareActionTransferToSlot(struct SceneHudState *p, s32 index, s32 action,
                                          s32 target)
{
    struct AnimSprite *animSprite = &p->motionWidgets[index];
    animSprite->flags &= ~1;
    Anim_LoadKeyframe(animSprite, &p->motionResource,
                      (u16)(Inventory_GetConsumableId(action) + 0x121), 1);
    SceneHud_GetActionIconPosition(&animSprite->position, action);
    SceneHud_GetActionIconPosition(&p->actionTargets[index], target);
    PauseMenu_SetSpritePalette(animSprite, p->categoryWidgets[action + 10].paletteBank);
}
