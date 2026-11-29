#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

struct ExplosionEffect *ExplosionEffect_Create(struct ContactPosition *position, u32 collisionId,
                                               s32 attack, s32 arg3, s32 palette)
{
    struct ExplosionEffect *effect = (void *)Task_Create(10, sizeof(*effect));

    if (effect) {
        Task_SetCallbacks(&effect->task, ExplosionEffect_Update, ExplosionEffect_Destroy);
        if (ExplosionEffect_Init(effect, position, collisionId, attack, arg3,
                                 EXPLOSION_EFFECT_REACTION_FLAGS, EXPLOSION_EFFECT_HIT_DURATION,
                                 palette, 0) < 0) {
            Task_Kill(&effect->task);
            return NULL;
        }
    }
    return effect;
}
