#include "player/target_registry/target_registry.h"
#include "engine/ram.h"
#include "engine/word_flags.h"

static inline void TargetRegistry_SetLink(struct MotionTarget **link, struct MotionTarget *node)
{
    *link = node;
}

s32 TargetRegistry_RegisterActor(struct MotionTarget *pending, struct SceneActorBody *target,
                                 s32 (*onTarget)(void *, s32, s32))
{
    struct MotionTarget *cursor;

    if (gSceneLinkList == NULL)
        return 0;

    pending->target.actor = target;
    pending->onTarget = onTarget;

    /* Refreshing an existing target leaves its list position and target kind intact. */
    cursor = gSceneLinkList->first;
    if (cursor) {
        do {
            if (cursor == pending) {
                pending = NULL;
                break;
            }
            cursor = cursor->next;
        } while (cursor);
    }

    if (pending) {
        TargetRegistry_SetLink(&pending->next, gSceneLinkList->first);
        TargetRegistry_SetLink(&gSceneLinkList->first, pending);
        WordFlags_And(~MOTION_TARGET_COLLIDER, &pending->flags);
    }
    return 1;
}
