#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
void SunOrb_SetEffectTimings(struct OrbitEffectParams *params, u16 x, u16 y, u16 z)
{
    params->collisionX = x;
    params->collisionY = y;
    params->collisionZ = z;
}
