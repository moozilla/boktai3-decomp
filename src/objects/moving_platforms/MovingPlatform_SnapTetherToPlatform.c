#include "global.h"
#include "objects/moving_platforms/named_object.h"
#include "scene/motion/scene_actor_terrain.h"
extern const struct ContactPosition gMovingPlatformContactBounds;
u32 TetherActor_CopyPosition(struct ContactPosition *);
void TetherActor_SetPosition(struct ContactPosition *);
void TetherActor_AddStatusFlags(u32, u32);
void MovingPlatform_ClearAttachmentFlag(u32, s32);
void MovingPlatform_SnapTetherToPlatform(struct NamedObjectManager *manager,
                                         struct NamedObject *object)
{
    struct ContactPosition target, delta;
    if (object->kind == 2) {
        TetherActor_CopyPosition(&target);
        SceneActorTerrain_Subtract(&delta, &target, &object->body.position);
        if (delta.x <= gMovingPlatformContactBounds.x && delta.x >= -gMovingPlatformContactBounds.x &&
            delta.z <= gMovingPlatformContactBounds.z && delta.z >= -gMovingPlatformContactBounds.z) {
            TetherActor_SetPosition(&object->body.position);
            MovingPlatform_ClearAttachmentFlag(manager->tetherName, 1);
            manager->tetherName = object->name;
            TetherActor_AddStatusFlags(3, object->name);
            MovingPlatform_EnableFlags(16, object);
        }
    }
}
