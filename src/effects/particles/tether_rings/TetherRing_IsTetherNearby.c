#include "global.h"
#include "effects/particles/proximity_emitter.h"

/* Returns 1 inside the ring and 0 outside the bounding box. A tether inside the box but outside
   the circle falls off the end, so the caller sees whatever is left in r0. */
u32 TetherRing_IsTetherNearby(struct ProximityEmitter *emitter)
{
    struct ContactPosition *tether = TetherActor_GetPosition();

    if (!tether)
        goto outside;
    {
        u16 dx = abs(tether->x - emitter->position.x);
        u16 dz = abs(tether->z - emitter->position.z);

        if (dx > 127 || dz > 127) {
        outside:
            return 0;
        }
        if (dx * dx + dz * dz <= 16383)
            return 1;
    }
#ifdef UBFIX
    /* Fix: return a value on this path. */
    return 0;
#endif
}
