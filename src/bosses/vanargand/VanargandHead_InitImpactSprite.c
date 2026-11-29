#include "bosses/vanargand/timed_sprite.h"

s32 AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void AnimData_SelectPaletteBank(void *, s32);

void VanargandHead_InitImpactSprite(struct DisplaySequenceSprite *sprite,
                                    struct SpriteRenderResource *resource,
                                    struct ContactPosition *position, s32 frame)
{
    AnimData_Load(resource, 0x8639);
    Sprite_Init(sprite, resource, 0x210);
    sprite->frame = 0;
    AnimData_SelectPaletteBank(resource, frame + 0x116);
    sprite->position = *position;
    sprite->priority = 1;
    sprite->flags |= 1;
}
