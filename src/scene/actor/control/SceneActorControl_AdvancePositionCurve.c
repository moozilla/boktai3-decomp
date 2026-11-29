#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/math/movement_curve.h"

s32 SceneActorControl_AdvancePositionCurve(struct ChaseActor *actor)
{
    struct SceneActorControlMotionState *ctx = SceneActorControl_GetMotionState(actor);
    struct ContactPosition start, end;
    start = ctx->vectors[0];
    end = ctx->vectors[1];
    start.y = 0;
    end.y = 0;
    MovementCurve_InterpolatePosition(&ctx->curve.position, &start, &end, 1, ctx->field3E0, 0,
                                      ctx->sway);
    if (ctx->field3E0 > 1023) {
        ctx->field3E0 = 0;
        return 1;
    }
    ctx->field3E0 += (s16)MovementCurve_RandomByte() + 256;
    if (ctx->field3E0 > 1024)
        ctx->field3E0 = 1024;
    return 0;
}
