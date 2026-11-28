#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/screen_orbit_effect.h"

void ScreenOrbitEffect_DestroySlot(struct ScreenOrbitEffect *effect, struct ScreenOrbitSlot *slot)
{
    Effect_Remove(&slot->sprite);
}
