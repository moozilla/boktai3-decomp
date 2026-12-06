#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_components.h"
// Walks registry actors after a cursor id and returns the next available live actor inside center +- radius on all three axes; updates the cursor
struct ChaseActor *SceneActorRegistry_FindAvailableAfterId(u32);
struct ChaseActor *SceneActorQuery_FindNextInBox(const struct ContactPosition *center,
                                const struct ContactPosition *radius, u32 *cursor)
{
    s32 i = 0;
    do {
    repeat: {
        struct ChaseActor *a = SceneActorRegistry_FindAvailableAfterId(*cursor);
        struct SceneActorBody *body;
        if (!a)
            return 0;
        if (ActorStatus_HasStatusFlags(a, 0x400))
            continue;
        *cursor = a->base.body.id;
        body = &a->base.body;
        if (ActorStatus_IsDown(a))
            continue;
        if (center->x - radius->x > body->position.x || center->x + radius->x < body->position.x) {
            if (++i > 19)
                return 0;
            goto repeat;
        }
        if (center->y - radius->y > body->position.y || center->y + radius->y < body->position.y)
            continue;
        if (center->z - radius->z > body->position.z || center->z + radius->z < body->position.z)
            continue;
        return a;
    }
    } while (++i <= 19);
    return 0;
}
