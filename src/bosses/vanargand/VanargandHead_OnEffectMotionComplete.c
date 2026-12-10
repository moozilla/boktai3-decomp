#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

void SpriteTrail_OnImpactContact(void *owner, struct SpatialEntry *other)
{
    struct SpriteTrail *trail = owner;
    u8 one = 1;
    trail->state = 1;
    trail->entered = one;
    trail->frame = 0;
}
