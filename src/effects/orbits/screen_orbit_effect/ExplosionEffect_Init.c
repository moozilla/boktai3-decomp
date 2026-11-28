#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

s32 ExplosionEffect_Init(struct ExplosionEffect *effect, struct ContactPosition *position,
                         u32 collisionId, s32 attack, s32 arg4, s32 arg5, s32 arg6, s32 palette,
                         u32 delay)
{
    ExplosionEffect_InitSprite(&effect->sprite, effect->graphics, position, palette);
    ExplosionEffect_InitCollider(effect, &effect->collider, collisionId, attack, arg4, arg5, arg6);
    Collider_SetPosition(&effect->collider, position, 0);
    effect->delay = delay;
    effect->age = 0;
    return 0;
}
