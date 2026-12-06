#include "global.h"
#include "link/wireless/scene_pool.h"

void WirelessObj_ApplyKnockback();
void WirelessObj_OnHitVolumeContact();
void ScenePool_OnProximityContact();
void SpatialIndex_InitEntry(void *, void *, void *, void *, s32, s32, s32, s32, s32, void (*)(),
                            void *);
void SpatialIndex_InsertEntry(void *);
void WirelessObj_InitCollisionVolumes(struct ScenePoolActor *actor)
{
    struct ContactPosition pos, size, offset;

    pos.x = 0;
    pos.y = -96;
    pos.z = -96;
    size.x = 22;
    size.y = 10;
    size.z = 4;
    offset.x = 0;
    offset.y = -size.y;
    offset.z = 2;
    SpatialIndex_InitEntry(&actor->motionCollider, &pos, &size, &offset, 21, 5, 1, 0, 12,
                           WirelessObj_ApplyKnockback, actor);
    SpatialIndex_InsertEntry(&actor->motionCollider);
    size.x = 16;
    size.y = 8;
    size.z = 6;
    offset.x = 0;
    offset.y = -size.y;
    offset.z = 4;
    SpatialIndex_InitEntry(&actor->hitCollider, &pos, &size, &offset, 12, 5, 1, 1, 12,
                           WirelessObj_OnHitVolumeContact, actor);
    pos.x = 0;
    pos.y = -96;
    pos.z = -96;
    size.x = 44;
    size.y = 10;
    size.z = 8;
    offset.x = 0;
    offset.y = -size.y;
    offset.z = 2;
    SpatialIndex_InitEntry(&actor->proximityCollider, &pos, &size, &offset, 85, 5, 1, 0, 12,
                           ScenePool_OnProximityContact, actor);
    SpatialIndex_InsertEntry(&actor->proximityCollider);
}
