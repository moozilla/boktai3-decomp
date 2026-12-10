#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

void SpriteTrail_IgnorePassiveContact(void *, struct SpatialEntry *);
void SpriteTrail_InitPassiveCollider(struct SpriteTrail *p)
{
    struct ContactPosition position, size, offset;
    struct SpatialEntry *collider = (void *)p->passiveCollider;
    u32 mask = 5;
    position.x = p->position.x >> 12;
    position.y = p->position.x >> 12;
    position.z = p->position.x >> 12;
    size.x = 4;
    size.y = 4;
    size.z = 4;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    SpatialIndex_InitEntry(collider, &position, &size, &offset, 20, mask, 1, 0, 0,
                           SpriteTrail_IgnorePassiveContact, p);
    SpatialIndex_InsertEntry(collider);
}
