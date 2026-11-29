#include "engine/math/math_shift.h"
#include "scene/actor/scene_actor_behavior.h"
static inline s32 Magnitude(s32 value)
{
    if (value < 0)
        value = -value;
    return value;
}
u8 SceneActorBehavior_RequestDescriptorTurn(struct RoomActor *actor,
                                            struct SceneActorBehaviorDestination *descriptor,
                                            u32 rangeX, u32 rangeZ)
{
    s16 dx = descriptor->destination.x - actor->body.position.x;
    s16 dz = descriptor->destination.z - actor->body.position.z;
    u32 targetQuadrant;
    u32 currentQuadrant;
    if ((Magnitude(dx) > rangeX || Magnitude(dz) > rangeZ) && (dx || dz)) {
        targetQuadrant = ((u32)(Math_Atan2(dx, dz) + 32) & 255) >> 6;
        currentQuadrant = ((actor->body.direction + 32) & 255) >> 6;
        if (Magnitude(targetQuadrant - currentQuadrant)) {
            targetQuadrant = (u8)(targetQuadrant << 6);
            actor->nextDirection = (Math_ShiftTowardZero(targetQuadrant, 5) + 3) & 7;
            return 1;
        }
    }
    return 0;
}
