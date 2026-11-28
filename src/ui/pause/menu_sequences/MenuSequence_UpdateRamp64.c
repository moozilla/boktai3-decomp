#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void Hud_InitSelectionBounds(u32, u32);
s32 Anim_Step(void *, void *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void SelectionMenu_UpdateConfirmInput(struct SceneHudState *);

void MenuSequence_UpdateRamp64(struct SceneHudState *p)
{
    if (p->pageFadeTimer <= 15)
        Hud_InitSelectionBounds(p->pageFadeTimer * 4, 0);
    else
        Hud_InitSelectionBounds(64, 0);
    Anim_Step(&p->accountAnimation, &p->accountResource);
    Anim_Step(&p->accountCursor, &p->accountResource);
    if (++p->pageFadeTimer > 15)
        Hud_SetUpdateCallback(p, SelectionMenu_UpdateConfirmInput);
}
