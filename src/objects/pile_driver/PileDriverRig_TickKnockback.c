#include "objects/pile_driver/pile_driver_rig.h"
static inline s32 scale(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}
void PileDriverRig_TickKnockback(struct PileDriverRig *rig)
{
    s32 dx, dz;
    rig->colliderHold = 6;
    {
        u32 force = rig->contactForce;
        rig->position.x += scale(gUnk_086149C4[(rig->contactDirection + 64) & 255] * force);
    }
    {
        u32 force = rig->contactForce;
        rig->position.z += scale(gUnk_086149C4[rig->contactDirection] * force);
    }
    dx = rig->position.x - rig->origin.x;
    dz = rig->position.z - rig->origin.z;
    if (dx * dx + dz * dz > 490000 - 1) {
        if (rig->contactForce < 30)
            rig->contactForce = 30;
        rig->contactDirection += 128;
    } else {
        rig->contactForce = rig->contactForce * 3 >> 2;
    }
    if (rig->contactForce == 0)
        PileDriverRig_SetState(rig, 8);
}
