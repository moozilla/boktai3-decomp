#ifndef GUARD_PLAYER_GRAB_H
#define GUARD_PLAYER_GRAB_H

#include "engine/ram.h"
#include "player/target_registry/target_selection.h"

enum { PLAYER_GRAB_BITE, PLAYER_GRAB_RELEASE };

/* Dark Fang uses a zero-amount bite for the initial hold. */
static inline s32 PlayerGrab_Hit(const struct MotionTarget *entry, s32 mode, s32 amount)
{
    if (entry->flags & MOTION_TARGET_COLLIDER)
        return entry->onTarget.collider(entry->target.collider, mode, amount);
    return entry->onTarget.actor(entry->target.actor, mode, amount);
}

static inline void PlayerGrab_ReleasePending(void)
{
    if (gPlayerGrabTarget && gPlayerGrabReleasePending) {
        if (!(gPlayerGrabTarget->flags & MOTION_TARGET_UNAVAILABLE))
            PlayerGrab_Hit(gPlayerGrabTarget, PLAYER_GRAB_RELEASE, 60);
        gPlayerGrabTarget = NULL;
        gPlayerGrabReleasePending = 0;
    }
}

#endif
