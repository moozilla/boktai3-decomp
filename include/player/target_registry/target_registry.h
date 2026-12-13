#ifndef GUARD_TARGET_REGISTRY_H
#define GUARD_TARGET_REGISTRY_H

#include "engine/task.h"

struct ContactCollider;
struct SceneActorBody;

union MotionTargetObject {
    struct SceneActorBody *actor;
    struct ContactCollider *collider;
};

/* Bit 0 excludes a target from dash, grab and ID searches. The cone
 * query selects only entries with this bit set. Bit 4 determines both
 * the position source and the receiver of the Dark Fang callback. */
enum MotionTargetFlag { MOTION_TARGET_UNAVAILABLE = 1, MOTION_TARGET_COLLIDER = 0x10 };

typedef s32 (*MotionActorCallback)(struct SceneActorBody *, s32, s32);
typedef s32 (*MotionColliderCallback)(struct ContactCollider *, s32, s32);

union MotionTargetCallback {
    MotionActorCallback actor;
    MotionColliderCallback collider;
};

/* The head and each successor use the same link, so removing a target
 * always replaces the incoming link with the outgoing one. */
struct MotionTargetLink {
    struct MotionTarget *next;
};

struct MotionTarget {
    union MotionTargetObject target;
    u32 flags;
    union MotionTargetCallback onTarget;
    struct MotionTargetLink link;
};

static inline void MotionTarget_SetFlag(struct MotionTarget *target, enum MotionTargetFlag flag)
{
    target->flags |= flag;
}

static inline void MotionTarget_ClearFlag(struct MotionTarget *target, enum MotionTargetFlag flag)
{
    target->flags &= ~flag;
}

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
