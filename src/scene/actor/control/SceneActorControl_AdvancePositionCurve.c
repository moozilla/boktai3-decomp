#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/math/movement_curve.h"
#include "monsters/bat.h"

s32 SceneActorControl_AdvancePositionCurve(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    struct ContactPosition start, end;
    start = bat->curveStart;
    end = bat->curveEnd;
    start.y = 0;
    end.y = 0;
    MovementCurve_InterpolatePosition(&bat->curve.position, &start, &end, 1, bat->curveProgress, 0,
                                      bat->sway);
    if (bat->curveProgress > 1023) {
        bat->curveProgress = 0;
        return 1;
    }
    bat->curveProgress += (s16)MovementCurve_RandomByte() + 256;
    if (bat->curveProgress > 1024)
        bat->curveProgress = 1024;
    return 0;
}
