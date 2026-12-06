#include "effects/healing/healing_effect.h"
#include "engine/engine.h"

struct HealthBurstEffect *HealthBurstEffect_Create(struct Player *owner, u32 mode)
{
    struct HealthBurstEffect *effect = Task_Create(11, sizeof(*effect));

    if (effect != NULL) {
        Task_SetCallbacks(effect, (void (*)(void *))HealthBurstEffect_OnUpdate,
                          (void (*)(void *))SceneEffectGroup_Remove);
        if (HealthBurstEffect_Init(effect, owner, mode) < 0) {
            Task_Kill(effect);
            return NULL;
        }
    }
    return effect;
}
