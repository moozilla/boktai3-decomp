#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

u32 ExplosionEffect_Destroy(struct ExplosionEffect *effect)
{
    Sprite_Remove(&effect->sprite);
    return 0;
}
