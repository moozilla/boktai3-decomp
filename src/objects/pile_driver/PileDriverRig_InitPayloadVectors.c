#include "objects/pile_driver/pile_driver_rig_setup.h"
void PileDriverRig_InitPayloadVectors(struct PileDriverRig *rig)
{
    rig->payloadA.x = 160;
    rig->payloadA.y = 160;
    rig->payloadA.z = 160;
    rig->payloadB.x = 64;
    rig->payloadB.y = 32;
    rig->payloadB.z = 64;
}
