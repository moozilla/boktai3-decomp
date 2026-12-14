#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"
void Hresvelgr_SetAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SetRandomTravelTarget(struct HresvelgrTravelActor *);
void Hresvelgr_SteerTowardTarget(struct HresvelgrTravelActor *);
s32 SceneMover_IsNearTarget(void *, s32);
void Hresvelgr_UpdateTargetMotion(struct HresvelgrTravelActor *actor)
{
    Hresvelgr_SetFlags(actor, 0x400040);
    if (actor->changed) {
        actor->changed = 0;
        ZeroFill8(&actor->delta);
        actor->body.direction = actor->targetHeading;
        actor->facing4 = SceneFacing_FourWay(actor->body.direction);
        actor->facing8 = SceneFacing_EightWay(actor->body.direction);
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
        Hresvelgr_SetRandomTravelTarget(actor);
    }
    if ((u8)Callback_InvokeActor(actor, actor->callback))
        return;
    if (actor->pulse)
        Sound_PlaySong(0x3d9);
    if (!SceneMover_IsNearTarget(actor, 4)) {
        Hresvelgr_SteerTowardTarget(actor);
        if (++actor->phaseFrame > 0x40) {
            actor->phaseFrame = 1;
            Hresvelgr_SetRandomTravelTarget(actor);
        }
    } else
        Hresvelgr_SetRandomTravelTarget(actor);
}
