#include "player/target_registry/target_registry.h"

extern volatile struct MotionTargetRegistry gMotionTargetRegistry;

static inline void orm(u32 *a, u32 m)
{
    *a |= m;
}

s32 TargetRegistry_RegisterSceneActor(struct MotionTarget *entry, struct ContactCollider *target,
                                      s32 (*onTarget)(void *, s32, s32))
{
    struct MotionTargetList *list = gMotionTargetRegistry.active;
    struct MotionTarget *cursor;

    if (list == NULL)
        return 0;
    entry->target.collider = target;
    entry->onTarget = onTarget;
    for (cursor = list->head.next; cursor != NULL; cursor = cursor->link.next) {
        if (cursor == entry)
            return 1;
    }
    entry->link = gMotionTargetRegistry.active->head;
    gMotionTargetRegistry.active->head.next = entry;
    orm(&entry->flags, MOTION_TARGET_COLLIDER);
    return 1;
}
