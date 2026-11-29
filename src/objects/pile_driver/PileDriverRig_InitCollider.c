#include "objects/pile_driver/pile_driver_rig_setup.h"
#include "scene/collision/packed_contact_vector.h"
void PileDriverRig_InitCollider(struct PileDriverRig *rig, u32 power)
{
    struct PackedContactVector size, offset;
    struct ContactCollider *collider = &rig->collider;
    size.x = 128;
    size.y = 128;
    size.z = 128;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(collider, 0, 0x4001, 0, 0x10, &size, &offset);
    Collider_SetBodyProperties(collider, power, 0, 0);
    Collider_SetPosition(collider, &rig->position, 0);
    Collider_SetCallback(collider, PileDriverRig_ApplyContact, rig);
    Collider_Refresh(collider);
}
