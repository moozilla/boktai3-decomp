#include "global.h"
#include "effects/sprites/timed_character_effect.h"
void SpritePulseEffect_OnAnimationEvent(u32 a, u32 b, struct TimedSpriteEffect *effect)
{
    effect->phase = 1;
    effect->timer = 0;
}
