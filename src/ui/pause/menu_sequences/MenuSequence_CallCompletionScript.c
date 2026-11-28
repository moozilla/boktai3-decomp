#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/engine.h"

s32 Anim_Step(void *, void *);
s32 MessageWindow_ShowMessage(s32);
int MessageWindow_SetNumberArgument(int, int);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void Hud_UpdateSecondPostScriptWait(struct SceneHudState *);

void MenuSequence_CallCompletionScript(struct SceneHudState *p)
{
    Anim_Step(&p->accountAnimation, &p->accountResource);
    if (++p->pageFadeTimer > 149) {
        MessageWindow_ShowMessage(5);
        if (p->accountCompletionScript)
            Script_Call(p->accountCompletionScript, 0);
        else
            MessageWindow_SetNumberArgument(0, 3);
        Hud_SetUpdateCallback(p, Hud_UpdateSecondPostScriptWait);
    }
}
