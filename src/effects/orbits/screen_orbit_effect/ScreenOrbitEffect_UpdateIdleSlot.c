#include "global.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "scene/actor/scene_actor_control_phase.h"

void ScreenOrbitEffect_UpdateIdleSlot(struct ScreenOrbitEffect *effect,
                                      struct ScreenOrbitSlot *slot)
{
    if (SceneActorControl_TakeFlag(&slot->entered))
        slot->sprite.flags |= 1;
    slot->age++;
}
