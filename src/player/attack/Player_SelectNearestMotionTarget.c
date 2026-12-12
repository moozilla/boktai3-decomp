#include "scene/actor/scene_actor_components.h"
#include "global.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "player/target_registry/target_registry.h"
#include "objects/scene_object.h"
#include "scene/collision/contact_collider.h"
#include "engine/video/render.h"

// confidence=low: chooses the closest visible list entry and derives its travel duration.
struct TargetPosition {
    s16 x, y, z;
};
u16 Sqrt(u32);
s32 Div(s32, s32);
static inline s32 ProjectScale(s32 value)
{
    if (value >= 0)
        return value >> 5;
    return -((-value) >> 5);
}
static inline void ProjectPosition(struct TargetPosition *screen,
                                   const struct ContactPosition *world)
{
    s32 x = world->x;
    s32 z = world->z;
    s32 sum, vertical, y, depth;
    s32 scaledSum;
    screen->x = ProjectScale(3 * (x - z));
    scaledSum = ProjectScale(3 * (x + z));
    sum = scaledSum;
    vertical = ProjectScale(3 * world->y);
    y = sum - vertical;
    depth = sum + vertical;
    screen->x = (u16)screen->x - gCameraOrigin[0] + 120;
    screen->y = y - gCameraOrigin[1] + 80;
    screen->z = depth - gCameraOrigin[2];
}

struct MotionTarget *Player_SelectNearestMotionTarget(struct Player *p, u32 distance)
{
    struct MotionTarget *best;
    struct MotionTargetLink head;
    struct MotionTarget *entry;

    if (!TargetRegistry_GetHead(&gMotionTargetRegistry, &head))
        return NULL;
    entry = head.next;
    best = NULL;
    while (entry) {
        if (!(entry->flags & 1)) {
            s32 x;
            s32 z;
            u32 square;

            if (entry->flags & MOTION_TARGET_COLLIDER) {
                x = entry->target.collider->position.x - p->position.x;
                z = entry->target.collider->position.z - p->position.z;
            } else {
                x = entry->target.actor->position.x - p->position.x;
                z = entry->target.actor->position.z - p->position.z;
            }
            square = x * x + z * z;
            if (square < distance) {
                if (gEngineFlags & 0x1000) {
                    distance = square;
                    best = entry;
                } else {
                    struct TargetPosition screen;
                    const struct ContactPosition *world;

                    if (entry->flags & MOTION_TARGET_COLLIDER)
                        world = &entry->target.collider->position;
                    else
                        world = &entry->target.actor->position;
                    ProjectPosition(&screen, world);
                    if ((u16)(screen.x - 1) <= 238 && (u16)(screen.y - 1) <= 158) {
                        distance = square;
                        best = entry;
                    }
                }
            }
        }
        entry = entry->link.next;
    }
    p->movementDuration = Div(Sqrt(distance), p->cueSpeed);
    return best;
}
