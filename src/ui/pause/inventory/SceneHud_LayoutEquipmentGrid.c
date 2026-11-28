#define SceneInput_SetWidgetPalette PauseMenu_SetSpritePalette
#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshEquipmentIcons(void *, int);
void PauseMenu_SetSpritePalette(void *, u16);
static inline void InitPosition(struct ContactPosition *v, s16 x, s16 y, s16 z, s16 pad)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->pad = pad;
}
void SceneHud_LayoutEquipmentGrid(struct SceneHudState *p)
{
    struct ContactPosition position;
    s32 i;

    InitPosition(&position, 0x70, 0x20, 0, 0);
    for (i = 0; i < 16; i++) {
        p->categoryWidgets[i + 10].position = position;
        p->categoryWidgets[i + 10].position.x += (i & 3) * 24;
        p->categoryWidgets[i + 10].position.y += (i >> 2) * 24;
    }
    SceneHud_RefreshEquipmentIcons(p, 0);
    AnimSprite_Show(&p->actionPanelWidgets[0]);
    AnimSprite_Show(&p->actionPanelWidgets[1]);
    {
        struct AnimSprite *c = (void *)((u8 *)p + 0x2680);
        c->flags &= ~1;
        PauseMenu_SetSpritePalette(c, 0x373);
    }
    AnimSprite_Show(&p->actionPanelWidgets[2]);
    if (p->actionInput[0] & 0x40)
        PauseMenu_SetSpritePalette(&p->actionPanelWidgets[2], 0x373);
    else
        PauseMenu_SetSpritePalette(&p->actionPanelWidgets[2], 0x374);
}
