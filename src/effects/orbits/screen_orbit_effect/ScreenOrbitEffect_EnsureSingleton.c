#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "engine/ram.h"

/* ScreenOrbitEffect_EnsureSingleton: Returns the existing effect manager or creates and
 * initializes its task */
struct ScreenOrbitEffect *ScreenOrbitEffect_EnsureSingleton(void)
{
    struct ScreenOrbitEffect *effect;

    if (gEffectQuad)
        return (struct ScreenOrbitEffect *)gEffectQuad;
    effect = (void *)Task_Create(11, sizeof(*effect));
    if (effect) {
        Task_SetCallbacks(&effect->task, EffectQuad_UpdateEntries, ScreenOrbitEffect_Destroy);
        if (ScreenOrbitEffect_Init(effect) < 0) {
            Task_Kill(&effect->task);
            return NULL;
        }
    }
    return effect;
}
