#include "objects/pile_driver/pile_driver_rig.h"
#include "engine/math/scene_vec_polar.h"
void PileDriverRig_TickKnockback(struct PileDriverRig *rig)
{
    s32 dx, dz;
    rig->colliderHold = 6;
    rig->position.x += SceneVec_TruncateComponent(
        rig->contactForce * gUnk_086149C4[(rig->contactDirection + 64) & 255]);
    rig->position.z +=
        SceneVec_TruncateComponent(rig->contactForce * gUnk_086149C4[rig->contactDirection]);
    dx = rig->position.x - rig->origin.x;
    dz = rig->position.z - rig->origin.z;
    if (dx * dx + dz * dz >= 490000) {
        if (rig->contactForce < 30)
            rig->contactForce = 30;
        rig->contactDirection += 128;
    } else {
        rig->contactForce = rig->contactForce * 3 >> 2;
    }
    if (rig->contactForce == 0)
        PileDriverRig_SetState(rig, 8);
}
