#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

void SpriteGroup_RemoveSlot(struct SpriteTrailPool *, struct SpriteTrail *, s32);
void SpriteTrail_UpdatePositions(struct SpriteTrail *);
void SpriteGroup_UpdateExpiringSlot(struct SpriteTrailPool *group, struct SpriteTrail *slot,
                                    s32 index)
{
    struct SpatialEntry *collider;
    u32 one;
    if (slot->entered) {
        slot->entered = 0;
        collider = (void *)slot->passiveCollider;
        one = 1;
        collider->flags |= one;
    }
    SpriteTrail_UpdatePositions(slot);
    if (slot->frame > 0)
        SpriteGroup_RemoveSlot(group, slot, index);
    else
        slot->frame++;
}
