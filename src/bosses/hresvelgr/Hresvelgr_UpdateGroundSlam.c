#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"

/* tentative: rises, then dives until it lands and spawns a ground burst */

void Hresvelgr_SetAnimation(void *, void *, void *, s32, s32, s32);
void Sound_PlaySong(u32);
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SetCosineScaledVelocity(void *, u32, u32);
void HresvelgrEffectPool_CreateEntry(void *, u32, u32, u32, u32);
static inline void SetVector(struct SceneVec *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
void Hresvelgr_UpdateGroundSlam(struct HresvelgrTravelActor *actor)
{
    struct BossActionState *action = &actor->action;
    struct SceneVec pos;
    Hresvelgr_SetFlags(actor, 0x600040);
    if (actor->changed) {
        actor->changed = 0;
        ActionState_Reset(action);
        actor->facing = actor->targetHeading;
        actor->facing4 = SceneFacing_FourWay(actor->facing);
        actor->facing8 = SceneFacing_EightWay(actor->facing);
    }
    switch (action->state) {
        case 0:
            if (action->frame == 0) {
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0, 1, 0);
                action->frame++;
            } else if (action->frame > 0x40)
                ActionState_SetState(action, 1);
            else
                action->frame++;
            break;
        case 1:
            if (action->frame == 0)
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 0x13, 2, 4);
            else
                Hresvelgr_SetFlags(actor, 0x800000);
            if (++action->frame > 0x10)
                ActionState_SetState(action, 2);
            break;
        case 2:
            if (action->frame == 0) {
                Sound_PlaySong(0x3E2);
                action->frame++;
            }
            Hresvelgr_SetCosineScaledVelocity(actor, 0x10, action->frame << 2);
            if (actor->pulse) {
                s32 x = actor->position.x;
                s32 z = actor->position.z;
                SetVector(&pos, x, 0x200, z);
                HresvelgrEffectPool_CreateEntry(&pos, actor->side << 6, 10, 4, 0x20);
                Sound_PlaySong(0x3DA);
                ActionState_SetState(action, 3);
            } else
                action->frame++;
            break;
        case 3:
            actor->finished = 1;
            break;
    }
    Callback_InvokeActor(actor, actor->callback);
}
