#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

void SpriteTrail_OnImpactContact(void *owner, struct SpatialEntry *other)
{
    SpriteTrail_SetState(owner, 1);
}
