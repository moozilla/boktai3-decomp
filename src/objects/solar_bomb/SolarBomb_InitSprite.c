#include "objects/solar_bomb.h"

s32 Terrain_HasHigherCorner(void *, u32);

void SolarBomb_InitSprite(struct SolarBomb *bomb)
{
    struct SceneAnimation *graphics = &bomb->graphics;
    struct DisplaySequenceSprite *sprite;
    AnimData_Load(graphics, 0xe74b);
    sprite = &bomb->sprite;
    Sprite_Init(sprite, graphics, 1);
    sprite->frame = 12;
    bomb->sprite.position = bomb->source;
    if (Terrain_HasHigherCorner(&bomb->sprite.position, 128)) {
        AnimData_SelectPaletteBank(graphics, 402);
        bomb->sprite.priority = 1;
    } else
        bomb->sprite.priority = 2;
}
