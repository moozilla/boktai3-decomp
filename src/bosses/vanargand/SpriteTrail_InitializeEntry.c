#include "bosses/vanargand/sprite_trail.h"

void SpatialIndex_InsertEntry(void *);
void MotionEffectPool_OnRenderComplete(void *);
void VanargandHead_OnEffectMotionComplete(void *);

s32 SpriteTrail_InitializeEntry(void *pool, struct SpriteTrail *p, s32 index)
{
    struct DisplaySequenceSprite *sprite;
    s32 i;
    struct ContactPosition position, size, offset;
    void *collider;

    p->state = 0;
    p->entered = 1;
    p->frame = 0;
    AnimData_Load(&p->graphics, 0x89CB);
    AnimData_SelectPaletteBank(&p->graphics, 0x1DA);
    sprite = p->head;
    for (i = 0; i <= 3; i++, sprite++) {
        Sprite_InitUnlinked(sprite, &p->graphics, 0x11);
        sprite->frame = 0x26 - (4 - i) * 2;
        sprite->priority = 1;
        ZeroFill8(&sprite->position);
    }
    sprite = p->tail;
    for (i = 0; i <= 2; i++, sprite++) {
        Sprite_InitUnlinked(sprite, &p->graphics, 0x11);
        sprite->frame = 0x25 - (3 - i) * 2;
        sprite->priority = 1;
        ZeroFill8(&sprite->position);
    }
    collider = p->renderCollider;
    Position_GetHeightAdjustedCoordinates(&p->position, 0, &position);
    size.x = 4;
    size.y = 4;
    size.z = 4;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    SpatialIndex_InitEntry(collider, &position, &size, &offset, 20, 5, 1, 0, 0,
                           MotionEffectPool_OnRenderComplete, p);
    SpatialIndex_InsertEntry(collider);
    collider = p->collider;
    Position_GetHeightAdjustedCoordinates(&p->position, 0, &position);
    size.x = 4;
    size.y = 4;
    size.z = 4;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    SpatialIndex_InitEntry(collider, &position, &size, &offset, 12, 5, 1, p->collisionArg0,
                           p->collisionArg1, VanargandHead_OnEffectMotionComplete, p);
}
