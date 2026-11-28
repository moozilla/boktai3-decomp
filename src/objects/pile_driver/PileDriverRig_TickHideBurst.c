#include "objects/pile_driver/pile_driver_rig.h"
void PileDriverRig_TickHideBurst(struct PileDriverRig *rig)
{
    struct ContactPackedVector extent;
    rig->colliderHold = 16;
    if (rig->stateFrame <= 63) {
        if (rig->stateFrame == 0) {
            PileDriverRig_HideSprites(rig);
            gPileDriver->activated = 1;
        }
        {
            u32 frame = rig->stateFrame;
            if (frame <= 31 || (frame & 1) == 0) {
                extent.x = (64 - frame) * 2;
                extent.y = extent.x;
                extent.z = extent.x;
                SparkParticle_Spawn(&rig->position, 1, &extent, 0, 0, 0, 2, 2);
                if (rig->stateFrame <= 31) {
                    PileDriver_SetPresentationMode(rig->parent);
                    SparkParticle_Spawn(&rig->secondary[Mod(rig->stateFrame, 5)].position, 1,
                                        &extent, 0, 0, 0, 2, 2);
                }
            }
        }
        rig->stateFrame++;
    } else
        PileDriverRig_SetState(rig, 0);
}
