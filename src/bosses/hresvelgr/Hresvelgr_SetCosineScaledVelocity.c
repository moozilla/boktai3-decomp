#include "bosses/hresvelgr/hresvelgr_motion.h"

void Hresvelgr_SetCosineScaledVelocity(struct HresvelgrTravelActor *actor, s32 radius, s32 angle)
{
    u32 direction = ((actor->side << 6) + 128) & 255;
    Hresvelgr_SetWaveVelocity(&actor->base.body.motion, direction,
                              SceneActor_ChargeComponent(gSineTable[(angle + 64) & 255] * radius));
}
