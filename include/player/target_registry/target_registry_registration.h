#ifndef GUARD_TARGET_REGISTRY_REGISTRATION_H
#define GUARD_TARGET_REGISTRY_REGISTRATION_H

#include "engine/ram.h"
#include "engine/word_flags.h"
#include "player/target_registry/target_registry.h"

enum MotionTargetKind {
    MOTION_TARGET_KIND_ACTOR = 0,
    MOTION_TARGET_KIND_COLLIDER = MOTION_TARGET_COLLIDER,
};

static inline struct MotionTarget *TargetRegistry_RegisterEntry(
    struct MotionTargets *list, struct MotionTarget *entry, union MotionTargetObject target,
    s32 (*onTarget)(void *, s32, s32), enum MotionTargetKind kind)
{
    struct MotionTarget *cursor;
    struct MotionTarget *registeredEntry;
    struct MotionTarget **nextLink;

    registeredEntry = entry;
    registeredEntry->target = target;
    registeredEntry->onTarget = onTarget;
    for (cursor = list->first; cursor != NULL; cursor = cursor->next) {
        if (cursor == registeredEntry) {
            registeredEntry = cursor;
            goto registered;
        }
    }
    nextLink = &registeredEntry->next;
    *nextLink = gSceneLinkList->first;
    gSceneLinkList->first = registeredEntry;
    if (kind == MOTION_TARGET_KIND_COLLIDER)
        WordFlags_Set(MOTION_TARGET_COLLIDER, &registeredEntry->flags);
    WordFlags_And(~MOTION_TARGET_COLLIDER | kind, &registeredEntry->flags);
registered:
    return registeredEntry;
}

#endif
