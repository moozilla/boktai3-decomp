#include "global.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "scene/actor/scene_actor_control_phase.h"

s32 Math_Atan2(s32, s32);

void ScreenOrbitEffect_UpdateFixedSlot(struct ScreenOrbitEffect *effect,
                                       struct ScreenOrbitSlot *slot)
{

    if (SceneActorControl_TakeFlag(&slot->entered)) {
        struct ContactPosition projected;
        struct ContactPosition *center;
        struct ContactPosition *screen;

        Project(&projected, &slot->world);
        center = &effect->center;
        screen = &projected;
        slot->angle = Math_Atan2(projected.x - effect->center.x, screen->z - center->z);
        if (DistanceSquared(&projected, &effect->center) <= 4095 || (slot->age & 31) > 16)
            slot->sprite.flags |= 1;
        else
            PlaceOnRing(slot);
    } else {
        struct ContactPosition projected;

        Project(&projected, &slot->world);
        if (DistanceSquared(&projected, &effect->center) <= 4095 || (slot->age & 31) > 16)
            slot->sprite.flags |= 1;
        else
            PlaceOnRing(slot);
    }
    if (slot->age > 59) {
        slot->state = 0;
        slot->age = 0;
        slot->entered = 1;
    }
    slot->age++;
}
