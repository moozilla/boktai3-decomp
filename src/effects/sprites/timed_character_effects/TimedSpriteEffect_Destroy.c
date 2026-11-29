#include "global.h"
#include "effects/sprites/timed_character_effect.h"

void Sprite_Remove(u8 *);

u32 TimedSpriteEffect_Destroy(struct TimedSpriteEffect *effect)
{
    Sprite_Remove(effect->sprite);
    return 0;
}
