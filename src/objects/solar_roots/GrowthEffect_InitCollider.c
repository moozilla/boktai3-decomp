#include "objects/solar_roots/solar_root.h"
#include "scene/collision/packed_collider_extents.h"

// confidence=low: RepeatedEffect_InitCollider for an effect with its collider at 0x48 and its
// position at 0xE4: a 0x80 by 0x100 attack box calling SolarRoot_ApplyAnimationEvent.
void GrowthEffect_InitCollider(struct SolarRootEntry *entry)
{
    struct PackedColliderExtents size, offset;
    struct ContactCollider *collider = &entry->collider;
    size.xy.lo = 0x80;
    size.xy.hi = 0x100;
    size.zAndPad.lo = 0x80;
    offset.xy.lo = 0;
    offset.xy.hi = 0;
    offset.zAndPad.lo = 0;
    Collider_Init(collider, entry->collisionId, 0x4001, 0, 0x20, &size, &offset);
    Collider_SetCallback(collider, SolarRoot_ApplyAnimationEvent, entry);
    Collider_SetPosition(collider, &entry->position, 0);
    Collider_Refresh(collider);
}
