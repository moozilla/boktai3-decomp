#include "global.h"
#include "ui/pause/scene_hud_display.h"

void SceneHud_FadeOutPage(struct SceneHudState *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));

void Hud_UpdateSecondPostScriptWait(struct SceneHudState *p)
{
    Anim_Step(&p->accountAnimation, &p->accountResource);
    if (++p->pageFadeTimer > 149)
        Hud_SetUpdateCallback(p, SceneHud_FadeOutPage);
}
