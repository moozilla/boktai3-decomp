#ifndef GUARD_TARGET_REGISTRY_H
#define GUARD_TARGET_REGISTRY_H

#include "engine/task.h"

struct ContactCollider;
struct SceneActorBody;

union MotionTargetObject {
    struct SceneActorBody *actor;
    struct ContactCollider *collider;
};

enum { MOTION_TARGET_COLLIDER = 0x10 };

/* The head and each successor use the same link, so removing a target
 * always replaces the incoming link with the outgoing one. */
struct MotionTargetLink {
    struct MotionTarget *next;
};

struct MotionTarget {
    union MotionTargetObject target;
    u32 flags;
    s32 (*onTarget)(void *, s32, s32);
    struct MotionTargetLink link;
};

struct MotionTargetList {
    struct Task task;
    struct MotionTargetLink head;
    u32 unknown1C;
};

struct MotionTargetRegistry {
    struct MotionTargetList *active;
};

/* The registry is inactive between task destruction and the next successful init.
 * An active task may have no entries. */
static inline s32 TargetRegistry_GetHead(const struct MotionTargetRegistry *registry,
                                         struct MotionTargetLink *head)
{
    if (!registry->active)
        return 0;
    *head = registry->active->head;
    return 1;
}

static inline s32 MotionTargetList_Contains(const struct MotionTargetList *list,
                                            const struct MotionTarget *entry)
{
    struct MotionTarget *cursor;
    for (cursor = list->head.next; cursor; cursor = cursor->link.next) {
        if (cursor == entry)
            return 1;
    }
    return 0;
}

static inline void TargetRegistry_Prepend(struct MotionTargetRegistry *registry,
                                          struct MotionTarget *entry)
{
    entry->link = registry->active->head;
    registry->active->head.next = entry;
}

#endif
