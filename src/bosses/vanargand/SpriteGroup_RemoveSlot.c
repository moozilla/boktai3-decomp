#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

void Sprite_Remove(void *);

u32 SpriteGroup_RemoveSlot(struct SpriteTrailPool *pool, struct SpriteTrail *trail, s32 index)
{
    s32 i;
    struct DisplaySequenceSprite *sprite = trail->head;
    u32 mask;
    for (i = 0; i < 4; i++, sprite++)
        Sprite_Remove(sprite);
    sprite = trail->tail;
    for (i = 0; i < 3; i++, sprite++) {
        sprite->flags |= 1;
        Sprite_Remove(sprite);
    }
    mask = 1;
    ((struct SpatialEntry *)trail->passiveCollider)->flags |= 1;
    pool->activeMask &= ~(mask << index);
}
