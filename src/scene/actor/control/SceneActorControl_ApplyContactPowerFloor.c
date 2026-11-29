#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/collision/contact_collider.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_control_motion.h"
void SceneActorBehavior_ApplyContactReaction(struct ContactCollider *, struct ContactCollider *,
                                             struct RoomActor *);

void SceneActorControl_ApplyContactPowerFloor(struct ContactCollider *source,
                                              struct ContactCollider *destination,
                                              struct ChaseActor *actor)
{
    s32 power;
    u32 sample;
    if (SceneActor_ActionsBlocked((struct RoomActor *)actor))
        return;
    if (ContactCollider_TestFlags(source, 0x800))
        return;
    SceneActorBehavior_ApplyContactReaction(source, destination, (struct RoomActor *)actor);
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    sample = ((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    power = destination->responseParameter - (sample & 15);
    destination->responseParameter = power < 20 ? 20 : power;
    SceneActorChase_ClearWordFlags(&SceneActorControl_GetMotionState(actor)->flags3D4, 8);
}
