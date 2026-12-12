#include "engine/ram.h"
#include "engine/word_flags.h"
#include "player/target_registry/target_registry.h"

s32 TargetRegistry_RegisterSceneActor(struct MotionTarget *entry, struct ContactCollider *target,
                                      s32 (*onTarget)(void *, s32, s32))
{
    struct MotionTargetList *list = gMotionTargetRegistry.active;

    if (!list)
        return 0;
    entry->target.collider = target;
    entry->onTarget = onTarget;
    if (!MotionTargetList_Contains(list, entry)) {
        TargetRegistry_Prepend(&gMotionTargetRegistry, entry);
        WordFlags_Set(MOTION_TARGET_COLLIDER, &entry->flags);
    }
    return 1;
}
