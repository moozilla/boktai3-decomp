#include "global.h"
#include "npc/manager/scene_actor_lifecycle.h"
s32 Callback_InvokeActor(void *, void *);
s32 SceneCharacter_IsTargetNearAndFacing(void *, void *, s32);
void SceneCharacter_IdleTalkable(void *context, struct SceneActor *p)
{
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        Actor_PlayAnimationEntry(p, 0, 1, 0, 4);
    }
    SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_SOLID);
    if ((u8)Callback_InvokeActor(p, p->query) != 1 &&
        SceneCharacter_IsTargetNearAndFacing(context, p, 0)) {
        SceneActor_SetFlags(p, SCENE_ACTOR_FLAG_TALKABLE);
    }
}
