#ifndef GUARD_TARGET_SELECTION_H
#define GUARD_TARGET_SELECTION_H

#include "player/target_registry/target_registry.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_collider.h"

struct Player;

struct MotionTarget *Player_FindNearestVisibleTarget(struct Player *);

/* Both calls in the dash pass zero as the unused third argument. */
struct MotionTarget *Player_SelectNearestMotionTarget(struct Player *, u32, u32);

static inline const struct ContactPosition *
MotionTarget_GetPosition(const struct MotionTarget *entry)
{
    if (entry->flags & MOTION_TARGET_COLLIDER)
        return &entry->target.collider->position;
    return &entry->target.actor->position;
}

#endif
