#include "engine/ram.h"
#include "player/target_registry/target_registration.h"

s32 TargetRegistry_RegisterActor(struct MotionTarget *entry, struct SceneActorBody *target,
                                 MotionActorCallback onTarget)
{
    struct MotionTargetList *list = gMotionTargetRegistry.active;

    if (!list)
        return 0;
    entry->target.actor = target;
    entry->onTarget.actor = onTarget;
    if (!MotionTargetList_Contains(list, entry)) {
        TargetRegistry_Prepend(&gMotionTargetRegistry, entry);
        MotionTarget_ClearFlag(entry, MOTION_TARGET_COLLIDER);
    }
    return 1;
}
