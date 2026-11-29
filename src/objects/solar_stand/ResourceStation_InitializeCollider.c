#include "objects/solar_stand/resource_station.h"
#include "scene/collision/packed_contact_vector.h"
void Collider_Init(void *, u32, u32, u32, u32, struct PackedContactVector *,
                   struct PackedContactVector *);
void Collider_SetBodyProperties(void *, u32, u32, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetPosition(void *, void *, u32);
s32 Collider_Refresh(void *);
s32 ResourceStation_InitializeCollider(struct ResourceStation *station)
{
    struct PackedContactVector size, offset;
    void *collider = station->collider;
    size.x = 100;
    size.y = 150;
    size.z = 100;
    offset.x = 0;
    offset.y = 150;
    offset.z = 0;
    Collider_Init(collider, station->scriptHandle, 0x4001, 0, 0, &size, &offset);
    Collider_SetBodyProperties(collider, 0, 0, 0);
    Collider_SetCallback(collider, 0, station);
    Collider_SetPosition(collider, &station->sprite.position, 0);
    return Collider_Refresh(collider);
}
