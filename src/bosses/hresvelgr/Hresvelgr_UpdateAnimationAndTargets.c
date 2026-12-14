#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "ui/hud/scene_indicator.h"
#include "engine/math/scene_vec_polar.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
// confidence=low: updates render shake and cached bearings/distances to tracked positions.
void Hresvelgr_DispatchSceneMessages(void *);
void Obj_StepPosition(void *);
void SceneActors_UpdateAnimation(void *, void *, void *);
void SceneActors_UpdateTargetMetrics(void *);
s32 Math_Atan2(s32, s32);
static inline u32 TestFlags(struct HresvelgrTravelActor *p, u32 mask)
{
    return p->base.actionFlags & mask;
}

void Hresvelgr_UpdateAnimationAndTargets(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *owner = actor;
    struct SceneActorBody *sprite = &actor->base.body;
    s32 i;
    Hresvelgr_DispatchSceneMessages(actor);
    Obj_StepPosition(sprite);
    if (!TestFlags(actor, 0x800000))
        SceneActors_UpdateAnimation(actor, &actor->animation, &actor->animationData);
    actor->animation.position.x = sprite->position.x;
    actor->animation.position.y = sprite->position.y;
    actor->animation.position.z = sprite->position.z;
    if (actor->renderShake) {
        u32 angle;
        s32 x, z;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        angle = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        actor->animation.position.x +=
            SceneVec_TruncateComponent(gSineTable[(angle + 64) & 255] * (actor->renderShake << 2));
        actor->animation.position.z +=
            SceneVec_TruncateComponent(gSineTable[angle & 255] * (actor->renderShake << 2));
        actor->renderShake--;
    }
    SceneActors_UpdateTargetMetrics(owner);
    for (i = 0; i < actor->playerCount; i++) {
        struct SceneActorBody *body = &owner->base.body;
        if (owner->base.playerPositions[i]) {
            s32 x = owner->base.playerPositions[i]->x - body->position.x;
            s32 z = owner->base.playerPositions[i]->z - body->position.z;
            owner->base.playerBearings[i] = Math_Atan2(x, z);
            owner->base.playerDistances[i] = x * x + z * z;
        }
    }
}
