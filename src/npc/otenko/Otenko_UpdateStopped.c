#include "npc/otenko/command_sound.h"
#include "engine/engine.h"
s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);
void Actor_OnHiddenIdleUpdate(void);
void Otenko_UpdateStopped(void *unused, struct OtenkoActor *npc)
{
    if (npc->animationEntered) {
        npc->animationEntered = 0;
        npc->done = 0;
        Actor_PlayAnimationEntry(npc, 5, 2, 0, 4);
        Otenko_PlayCommandSound(npc, 0x11F, OTENKO_COMMAND_SUPPRESS_ENTRY_SOUND, TRUE);
    }
    npc->displayFlags |= 1;
    if ((u8)Callback_InvokeActor(npc, npc->animationCallback) != 1 &&
        DisplayAnimation_TestFinished(&npc->display)) {
        npc->done = 1;
        OtenkoActor_EnterUpdate(npc, Actor_OnHiddenIdleUpdate, 1);
    }
}
