#include "objects/moving_platforms/named_object.h"
#include "scene/motion/scene_actor_terrain.h"

extern const struct ContactPosition gMovingPlatformContactBounds;
u32 TetherActor_CopyPosition(struct ContactPosition *);
void TetherActor_RemoveStatusFlags(u32);
void MovingPlatform_ClearAttachmentFlag(u32, s32);
void MovingPlatform_UpdateTetherFollowFlags(struct NamedObject *);

void MovingPlatform_UpdateTetherAttachment(struct NamedObject *object)
{
    struct ContactPosition target, delta;
    struct NamedObjectManager *manager;
    TetherActor_CopyPosition(&target);
    target.x += object->motion.x;
    target.y += object->motion.y;
    target.z += object->motion.z;
    SceneActorTerrain_Subtract(&delta, &target, &object->body.position);
    manager = gNamedActorManager;
    if (delta.x <= gMovingPlatformContactBounds.x && delta.x >= -gMovingPlatformContactBounds.x && delta.y <= gMovingPlatformContactBounds.y &&
        delta.y >= -gMovingPlatformContactBounds.y && delta.z <= gMovingPlatformContactBounds.z && delta.z >= -gMovingPlatformContactBounds.z) {
        MovingPlatform_ClearAttachmentFlag(manager->tetherName, 1);
        manager->tetherName = object->name;
        MovingPlatform_UpdateTetherFollowFlags(object);
        MovingPlatform_EnableFlags(16, object);
    } else if (object->name == manager->tetherName) {
        manager->tetherName = 0;
        TetherActor_RemoveStatusFlags(7);
        MovingPlatform_DisableFlags(16, object);
    }
}
