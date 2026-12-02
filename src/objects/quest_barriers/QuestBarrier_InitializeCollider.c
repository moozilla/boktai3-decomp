#include "objects/quest_barriers/quest_barrier.h"
#include "scene/collision/packed_contact_vector.h"
void QuestBarrier_InitializeCollider(struct BreakableProp *prop, u32 id, void *position)
{
    struct PackedContactVector bounds, offset;
    struct ContactCollider *collider = &prop->collider;
    bounds.x = 128;
    bounds.y = 128;
    bounds.z = 128;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, id, 0x4001, 0, 0x20, &bounds, &offset);
    Collider_SetCallback(collider, QuestBarrier_RequestBreakOnContact, prop);
    Collider_SetPosition(collider, position, 0);
    Collider_Refresh(collider);
}
