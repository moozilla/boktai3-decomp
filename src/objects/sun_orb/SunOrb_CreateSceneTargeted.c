#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
void SunOrb_SetMotionParams(struct OrbitEffectParams *, u32, u32, u32, u32);
u32 SunOrb_CreateSceneTargeted(struct OrbitEffectPosition *position)
{
    struct OrbitEffectParams params;
    RisingActorConfig_Initialize(&params);
    SunOrb_SetMotionParams(&params, 0, 0, 0, 0);
    SunOrb_SetTargetSource(&params, 1);
    params.homing = 1;
    return SunOrb_CreateAtPosition(&params, position);
}
