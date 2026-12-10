#include "npc/otenko/otenko_actor.h"
#include "engine/engine.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void Actor_OnHiddenIdleUpdate(void);
void Otenko_UpdateStopped(void *unused, struct OtenkoActor *npc)
{
    s32 two;
    s32 m;
    if (npc->animationEntered) {
        npc->animationEntered = 0;
        npc->done = 0;
        Actor_PlayAnimationEntry(npc, 5, 2, 0, 4);
        two = 2;
        if ((npc->commandFlags & two) == 0)
            Sound_PlaySong(0x11F);
        m = -3;
        npc->commandFlags = m & npc->commandFlags;
    }
    npc->displayFlags |= 1;
    if ((u8)Callback_InvokeActor(npc, npc->animationCallback) != 1 &&
        DisplayAnimation_TestFinished(&npc->display)) {
        npc->done = 1;
        OtenkoActor_EnterUpdate(npc, Actor_OnHiddenIdleUpdate, 1);
    }
}
