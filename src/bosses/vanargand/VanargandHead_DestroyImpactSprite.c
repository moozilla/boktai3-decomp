#include "bosses/vanargand/timed_sprite.h"

void Sprite_Remove(void *);

u32 VanargandHead_DestroyImpactSprite(struct TimedSprite *effect)
{
    Sprite_Remove(&effect->sprite);
    return 0;
}
