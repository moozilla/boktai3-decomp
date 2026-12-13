#include "engine/ram.h"
#include "player/target_registry/target_registration.h"

s32 TargetRegistry_RegisterSceneActor(struct MotionTarget *entry, struct ContactCollider *target,
                                      MotionColliderCallback onTarget)
{
    struct MotionTargetList *list = gMotionTargetRegistry.active;

    if (!list)
        return 0;
    entry->target.collider = target;
    entry->onTarget.collider = onTarget;
    if (!MotionTargetList_Contains(list, entry)) {
        TargetRegistry_Prepend(&gMotionTargetRegistry, entry);
        MotionTarget_SetFlag(entry, MOTION_TARGET_COLLIDER);
    }
    return 1;
}
