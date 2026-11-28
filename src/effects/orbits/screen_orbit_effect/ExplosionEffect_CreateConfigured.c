#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

struct ExplosionEffect *ExplosionEffect_CreateConfigured(struct ContactPosition *position,
                                                         u32 collisionId, s32 attack, s32 arg3,
                                                         s32 arg4, s32 arg5, s32 arg6, u32 delay)
{
    struct ExplosionEffect *effect = (void *)Task_Create(10, sizeof(*effect));

    if (effect) {
        Task_SetCallbacks(&effect->task, ExplosionEffect_Update, ExplosionEffect_Destroy);
        if (ExplosionEffect_Init(effect, position, collisionId, attack, arg3, arg4, arg5, arg6,
                                 delay) < 0) {
            Task_Kill(&effect->task);
            return NULL;
        }
    }
    return effect;
}
