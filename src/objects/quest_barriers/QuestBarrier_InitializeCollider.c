#include "objects/quest_barriers/quest_barrier.h"
#include "scene/collision/packed_contact_vector.h"
void QuestBarrier_InitializeCollider(struct BreakableProp *prop, u32 x, void *y)
{
    struct PackedContactVector s1, s2;
    struct ContactCollider *q = &prop->collider;
    s1.x = 128;
    s1.y = 128;
    s1.z = 128;
    s2.x = 0;
    s2.y = 128;
    s2.z = 0;
    Collider_Init(q, x, 0x4001, 0, 0x20, &s1, &s2);
    Collider_SetCallback(q, QuestBarrier_RequestBreakOnContact, prop);
    Collider_SetPosition(q, y, 0);
    Collider_Refresh(q);
}
