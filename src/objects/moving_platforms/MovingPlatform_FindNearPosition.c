#include "objects/moving_platforms/named_object.h"
#include "scene/motion/scene_actor_terrain.h"

extern const struct ContactPosition gMovingPlatformContactBounds;

static inline u8 IsActive(u32 *mask, s32 i)
{
    if (*mask & (1 << i))
        return TRUE;
    return FALSE;
}

struct NamedObject *MovingPlatform_FindNearPosition(const struct ContactPosition *position)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    struct ContactPosition delta;
    s32 i;

    if (!manager)
        return NULL;
    if (!manager->used)
        return NULL;
    for (i = 0; i < 12; i++) {
        if (IsActive(&manager->used, i)) {
            SceneActorTerrain_Subtract(&delta, position, &manager->slots[i].body.position);
            if (delta.x <= gMovingPlatformContactBounds.x && delta.x >= -gMovingPlatformContactBounds.x &&
                delta.y <= gMovingPlatformContactBounds.y && delta.y >= -gMovingPlatformContactBounds.y &&
                delta.z <= gMovingPlatformContactBounds.z && delta.z >= -gMovingPlatformContactBounds.z)
                return &manager->slots[i];
        }
    }
    return NULL;
}
