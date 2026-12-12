#include "scene/actor/scene_actor_components.h"
#include "player/target_registry/target_registry.h"
#include "objects/scene_object.h"
#include "scene/collision/contact_collider.h"
#include "engine/ram.h"

struct MotionTarget *TargetRegistry_FindById(u32 id)
{
    struct MotionTargetLink head;
    struct MotionTarget *entry;

    if (!TargetRegistry_GetHead(&gMotionTargetRegistry, &head))
        return NULL;
    entry = head.next;
    /* The original lookup repeats this entry when its ID differs. */
    while (entry) {
        u32 flags = entry->flags;
        if (flags & MOTION_TARGET_COLLIDER) {
            if (entry->target.collider->collisionId == id) {
                if (flags & MOTION_TARGET_UNAVAILABLE)
                    return NULL;
                return entry;
            }
        } else if (entry->target.actor->id == id) {
            if (flags & MOTION_TARGET_UNAVAILABLE)
                return NULL;
            return entry;
        }
    }
    return NULL;
}
