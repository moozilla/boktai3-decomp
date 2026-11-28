#include "bosses/hresvelgr/hresvelgr_travel.h"

void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);

static inline void SetPose(struct SceneVec *p, s16 x, s16 y, s16 z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

void Hresvelgr_UpdateTimedPose(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *saved = actor;
    struct BossActionState *action = &actor->action;
    if (actor->changed) {
        actor->changed = 0;
        SceneActors_StartUnmirroredAnimation(actor, &actor->animation, &actor->animationData, 20, 1,
                                             0);
        ActionState_Reset(action);
        ActionState_SetState(action, 0);
        Sound_PlaySong(0x4cf);
    }
    switch (action->state) {
        case 0:
            if (!action->frame) {
                SetPose(&actor->delta, 0, 64, 0);
                action->frame++;
            }
            actor->velocity = actor->delta;
            if (--actor->delta.y <= 0)
                ActionState_AdvanceState(action);
            break;
        case 1:
            actor->finished = 1;
            break;
    }
    saved->motionX = 0;
    saved->motionY = 0;
    saved->motionZ = 0;
    saved->motionW = 0;
    Hresvelgr_SetFlags(actor, 12);
}
