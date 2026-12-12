#include "engine/math/fixed8_interpolation.h"
#include "npc/otenko/otenko_projection.h"
#include "scene/motion/scene_facing.h"

s32 Player_GetHorizontalVelocity(s32);

void Otenko_UpdateProjectedMove(void *ctx, struct OtenkoActor *npc, s32 tick)
{
    struct OtenkoEffectState *effect = &npc->effect;

    if (npc->animationEntered) {
        npc->animationEntered = 0;
        npc->done = 0;
        GroundEffect_EnableProjection(&npc->groundEffect);
        Actor_PlayAnimationEntry(npc, 3, 1, 0, 4);
        npc->animationPhase = 0;
    }

    if ((u8)npc->animationCallback(npc) != 1) {
        switch (npc->animationPhase) {
            case 0:
                if (tick >= effect->dashDuration) {
                    OtenkoProjection_SetPosition(OtenkoActor_BeginProjection(npc, 0), &npc->target);
                    npc->animationPhase++;
                } else {
                    struct ContactPosition position;
                    u8 angle;

                    position.x = Fixed8_Interpolate(npc->savedPosition.x, npc->target.x,
                                                    effect->dashDuration, tick);
                    position.y = Fixed8_Interpolate(npc->savedPosition.y, npc->target.y,
                                                    effect->dashDuration, tick);
                    position.z = Fixed8_Interpolate(npc->savedPosition.z, npc->target.z,
                                                    effect->dashDuration, tick);
                    angle = npc->targetAngle;
                    npc->body.direction = angle;
                    npc->facing8 = SceneFacing_EightWay(angle);
                    npc->facing4 = SceneFacing_FourWay(angle);
                    Actor_PlayAnimationEntry(npc, 3, 1, 0, 4);
                    OtenkoProjection_SetPosition(OtenkoActor_BeginProjection(npc, 0), &position);
                }
                break;
            case 1:
                npc->projection.position.x += Player_GetHorizontalVelocity(0);
                npc->done = 1;
                break;
        }
    }
}
