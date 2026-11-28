#define SceneHud_SetWidgetPalette PauseMenu_SetSpritePalette
#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_SetWidgetPalette(struct AnimSprite *, u16);
void PauseInventory_RefreshConsumableIcons(void *);
void SceneHud_LayoutAlternateActionGrid(struct SceneHudState *s)
{
    struct SceneVec pos;
    s32 i;

    {
        struct ContactPosition *v = (void *)&pos;
        u16 x = 112, y = 32;
        v->x = x;
        v->y = y;
        v->z = 0;
        v->pad = 0;
    }
    for (i = 0; i < 16; i++) {
        s->categoryWidgets[i + 10].position = *(struct ContactPosition *)&pos;
        s->categoryWidgets[i + 10].position.x += (i & 3) * 24;
        s->categoryWidgets[i + 10].position.y += (i >> 2) * 24;
    }
    PauseInventory_RefreshConsumableIcons(s);
    AnimSprite_Show(&s->actionPanelWidgets[0]);
    AnimSprite_Show(&s->actionPanelWidgets[1]);
    {
        struct AnimSprite *w = (void *)((void *)s + 0x2680);
        w->flags &= ~1;
        SceneHud_SetWidgetPalette(w, 0x373);
    }
    AnimSprite_Show(&s->actionPanelWidgets[2]);
    if (s->actionInput[0] & 0x40)
        SceneHud_SetWidgetPalette(&s->actionPanelWidgets[2], 0x373);
    else
        SceneHud_SetWidgetPalette(&s->actionPanelWidgets[2], 0x374);
}
