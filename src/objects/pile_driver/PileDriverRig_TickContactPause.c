#include "objects/pile_driver/pile_driver_rig.h"
void PileDriverRig_TickContactPause(struct PileDriverRig *rig)
{
    if (++rig->stateFrame >= rig->contactEffect) {
        PileDriverRig_RandomizeMovement(rig);
        PileDriverRig_SetState(rig, 3);
    }
}
