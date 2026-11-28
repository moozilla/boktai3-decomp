#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

void ExplosionEffect_InitSprite(struct DisplaySequenceSprite *sprite, void *graphics,
                                const struct ContactPosition *position, s32 palette)
{
    AnimData_Load(graphics, 0x8639);
    Sprite_Init(sprite, graphics, 0);
    sprite->frame = 0;
    AnimData_SelectPaletteBank(graphics, palette + 0x153);
    sprite->position = *position;
    sprite->priority = 1;
    sprite->flags |= 1;
}
