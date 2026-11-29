#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_SetSpritePalette(struct AnimSprite *, u16);
void SceneHud_RefreshActionIcons(void *);
void SceneHud_LayoutActionGrid(struct SceneHudState *s)
{
    struct SceneVec pos;
    s32 i;

    {
        s16 *base = (s16 *)&pos;
        u32 zero = 0;
        {
            u16 y = 32;
            base[1] = y;
            {
                struct ContactPosition *v = (void *)&pos;
                v->x = 112;
                v->y = y;
                v->z = zero;
                v->pad = zero;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        s->categoryWidgets[i + 10].position = *(struct ContactPosition *)&pos;
        s->categoryWidgets[i + 10].position.x += (i & 3) * 24;
        s->categoryWidgets[i + 10].position.y += (i >> 2) * 24;
    }
    SceneHud_RefreshActionIcons(s);
    AnimSprite_Show(&s->actionPanelWidgets[0]);
    AnimSprite_Show(&s->actionPanelWidgets[1]);
    if (s->actionCategory == 0) {
        struct AnimSprite *w;
        w = (void *)((u8 *)s + 0x2680);
        w->flags &= ~1;
        PauseMenu_SetSpritePalette(w, 0x373);
    }
    AnimSprite_Show(&s->actionPanelWidgets[2]);
    if (s->actionInput[0] & 0x40)
        PauseMenu_SetSpritePalette(&s->actionPanelWidgets[2], 0x373);
    else
        PauseMenu_SetSpritePalette(&s->actionPanelWidgets[2], 0x374);
}
