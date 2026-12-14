#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

#include "scene/motion/scene_facing.h"
void Hresvelgr_SetAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void ActorAction_UpdateDirectionalAnimation(struct HresvelgrTravelActor *actor)
{
    actor->body.direction = actor->targetHeading;
    actor->facing4 = SceneFacing_FourWay(actor->body.direction);
    actor->facing8 = SceneFacing_EightWay(actor->body.direction);
    Hresvelgr_SetFlags(actor, 0x200040);
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0x10, 1, 4);
        Sound_PlaySong(0x4D0);
    }
    if (actor->pulse && actor->animationCompletions > 5)
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}
