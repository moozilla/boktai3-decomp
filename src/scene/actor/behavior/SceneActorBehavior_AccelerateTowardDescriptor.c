#include "scene/actor/scene_actor_behavior.h"
static inline s32 ScaleProduct(s32 product)
{
    if (product >= 0)
        product >>= 16;
    else
        product = -((s32)(0 - (u32)product) >> 16);
    return product;
}
u8 SceneActorBehavior_AccelerateTowardDescriptor(struct RoomActor *actor,
                                                 struct SceneActorBehaviorDestination *descriptor,
                                                 u32 rangeX, u32 rangeZ, s32 speed)
{
    s32 destinationX = descriptor->destination.x;
    s32 actorX = actor->body.position.x;
    s32 dx = destinationX - actorX;
    s32 destinationZ = descriptor->destination.z;
    s32 actorZ = actor->body.position.z;
    s32 dz = destinationZ - actorZ;
    s32 x, z;
    if (SceneActorBehavior_MotionBits(0x1000, (void *)actor)) {
        if (!(descriptor->flags & 1) && dx * dx + dz * dz <= 0x4000)
            return 1;
    } else if ((u32)abs(descriptor->position.x - actorX) <= rangeX &&
               (u32)abs(descriptor->position.z - actorZ) <= rangeZ)
        return 1;
    if (dx || dz) {
        actor->body.direction = Math_Atan2(dx, dz);
        x = ScaleProduct(gUnk_086149C4[(actor->body.direction + 64) & 255] * speed);
        z = ScaleProduct(gUnk_086149C4[actor->body.direction] * speed);
        actor->body.motion.x += abs(x) > 10 ? x : 0;
        actor->body.motion.z += abs(z) > 10 ? z : 0;
    }
    return 0;
}
