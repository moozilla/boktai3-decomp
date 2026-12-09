#include "global.h"
#include "effects/orbits/screen_orbit_effect.h"

struct ScreenOrbitCallbacks {
    void (*update[3])(struct ScreenOrbitEffect *, struct ScreenOrbitSlot *);
};
extern const struct ScreenOrbitCallbacks ScreenOrbit_Callbacks;

s32 EffectQuad_UpdateEntries(struct ScreenOrbitEffect *effect)
{
    struct ScreenOrbitCallbacks callbacks = ScreenOrbit_Callbacks;
    struct ScreenOrbitSlot *slot = effect->slots;
    s32 i;

    for (i = 0; i < 4; i++, slot++)
        callbacks.update[slot->state](effect, slot);
    return 0;
}
