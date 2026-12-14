#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

#include "scene/motion/scene_facing.h"
void Hresvelgr_SetAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_MoveDirectionalAnimation(struct HresvelgrTravelActor *actor)
{
    actor->base.body.direction = actor->base.playerBearings[0];
    actor->base.animationFacing4 = SceneFacing_FourWay(actor->base.body.direction);
    actor->base.animationFacing8 = SceneFacing_EightWay(actor->base.body.direction);
    Hresvelgr_SetFlags(actor, 0x200040);
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0x10, 1, 4);
        Sound_PlaySong(0x4D0);
    }
    if (actor->base.animationFinished && actor->base.animationCompletions > 5)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}
