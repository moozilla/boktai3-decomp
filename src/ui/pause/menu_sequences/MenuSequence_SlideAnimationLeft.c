#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

s32 Anim_Step(void *, void *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void SceneHud_FadeOutPage(struct SceneHudState *);

void MenuSequence_SlideAnimationLeft(struct SceneHudState *p)
{
    Anim_Step(&p->accountAnimation, &p->accountResource);
    if (p->accountAnimation.position.x > -88)
        p->accountAnimation.position.x -= 5;
    if (++p->pageFadeTimer > 149)
        Hud_SetUpdateCallback(p, SceneHud_FadeOutPage);
}
