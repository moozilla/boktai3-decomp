#include "global.h"
#include "engine/math/scene_vec_polar.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/motion/scene_actor_route.h"

s32 Math_Atan2(s32, s32);

static inline s32 Abs(s32 x)
{
    return x < 0 ? -x : x;
}

u32 MovingPlatform_StepTowardTarget(struct SceneActorBody *body,
                                    struct SceneActorRouteCursor *route,
                                    struct ContactPosition *step, u32 nearX, u32 nearZ, s32 speed)
{
    s32 dx, dz;

    Memory_Clear(step, sizeof(*step));
    dx = (u16)route->point->x - body->position.x;
    dz = (u16)route->point->z - body->position.z;
    if ((u32)Abs(dx) <= nearX && (u32)Abs(dz) <= nearZ) {
        body->position.x += dx;
        body->position.z += dz;
        step->x = dx;
        step->z = dz;
        return 1;
    }
    if (dx || dz) {
        u8 angle = ((((u8)Math_Atan2(dx, dz) + 0x60) >> 6) << 6) - 0x40;
        s32 x, z;

        body->direction = angle;
        x = SceneVec_TruncateComponent(gUnk_086149C4[(angle + 64) & 255] * speed);
        z = SceneVec_TruncateComponent(gUnk_086149C4[angle] * speed);
        body->position.x += x;
        body->position.z += z;
        step->x = x;
        step->z = z;
    }
    return 0;
}
