#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "scene/actor/scene_actor_reaction.h"
#include "player/player.h"
#include "engine/math/math_shift.h"
#include "monsters/bat.h"
extern s16 gSineTable[];
void SceneActorControl_ResetCollisionPhase(struct ChaseActor *);
void SceneActorControl_StartPositionCurve(struct ChaseActor *, const struct ContactPosition *);

void SceneActorControl_TickRandomMotion(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    struct ContactPosition *motion;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        ZeroFill8(&bat->clearedPosition);
        gRandomIndex = (gRandomIndex + 1) & 0x3FF;
        bat->driftAngle = ((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
        actor->base.secondaryMotion.x =
            Math_ShiftTowardZero(gSineTable[bat->driftAngle], 7);
        actor->base.secondaryMotion.z =
            Math_ShiftTowardZero(gSineTable[(bat->driftAngle + 64) & 255], 7);
    }
    if ((s32)actor->base.stateTimer <= 5) {
        actor->base.secondaryMotion.x =
            Math_ShiftTowardZero(gSineTable[bat->driftAngle], 7);
        actor->base.secondaryMotion.z =
            Math_ShiftTowardZero(gSineTable[(bat->driftAngle + 64) & 255], 7);
    }
    motion = &actor->base.secondaryMotion;
    if (!(motion->x * motion->x + motion->z * motion->z)) {
        SceneActorControl_ResetCollisionPhase(actor);
        ZeroFill8(motion);
        SceneActorControl_StartPositionCurve(
            actor, (const struct ContactPosition *)&gPlayers[0]->position);
        SceneActorTerrain_EnterState(actor, 0, 2, 0);
    }
    ++actor->base.stateTimer;
}
