#include "global.h"
#include "engine/engine.h"
#include "npc/story_character/state_actor.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/actor/scene_actors.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "bosses/count/count.h"
// confidence=low: Count per-frame update: animation, scale wobble, shake, cached target bearings.
void Obj_StepPosition(void *);
void SceneActors_DispatchCommands(void *);
void SceneActorGraphics_OscillateScale(void *);
s32 Math_Atan2(s32, s32);

void Count_UpdateFrame(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    struct Count *owner = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    s32 i;
    SceneActors_DispatchCommands(count);
    Obj_StepPosition(body);
    SceneActors_UpdateAnimation((struct StateActor *)owner, &count->animation,
                                &count->animationResource);
    SceneActorGraphics_OscillateScale(owner);
    body->position.y = count->groundHeight + (count->hoverHeight >> 4);
    count->animation.position.y = body->position.y;
    count->animation.position.x = body->position.x;
    count->animation.position.z = body->position.z;
    if (SceneActorState_TestFlags((struct StateActor *)owner, 0x20000)) {
        count->animation.position.x +=
            SceneActor_ChargeComponent(gSineTable[(count->shakeAngle + 64) & 255] *
                                       (count->shakeStrength << 2));
        count->animation.position.z += SceneActor_ChargeComponent(
            gSineTable[count->shakeAngle] * (count->shakeStrength << 2));
    }
    if (count->reactionDelay) {
        u32 angle;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        angle = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        count->animation.position.x += SceneActor_ChargeComponent(
            gSineTable[(angle + 64) & 255] * (count->reactionDelay << 2));
        count->animation.position.z += SceneActor_ChargeComponent(
            gSineTable[angle & 255] * (count->reactionDelay << 2));
        count->reactionDelay--;
    }
    SceneActors_UpdateTargetMetrics((struct StateActor *)owner);
    for (i = 0; i < count->playerCount; i++) {
        struct SceneActorBody *base = &owner->base.body;
        if (owner->base.playerPositions[i]) {
            s32 x = owner->base.playerPositions[i]->x - base->position.x;
            s32 z = owner->base.playerPositions[i]->z - base->position.z;
            owner->base.playerBearings[i] = Math_Atan2(x, z);
            owner->base.playerDistances[i] = x * x + z * z;
        }
    }
}
