#include "objects/pile_driver/pile_driver_rig.h"
/* plain: the loop removed */
void PileDriverRig_TickRise(struct PileDriverRig *rig)
{
    struct PileDriver *parent = rig->parent;
    u16 *counter;
    u32 frame;
    rig->colliderHold = 16;
    rig->position = rig->origin;
    counter = &rig->stateFrame;
    frame = *counter + 1;
    *counter = frame;
    switch ((u16)frame > 15) {
    case 1:
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0) {
            PileDriverRig_SetState(rig, 2);
            break;
        }
        PileDriverRig_RandomizeMovement(rig);
            rig->speed = 448;
            rig->verticalStep = 96;
            PileDriverRig_SetState(rig, 3);
        break;
    default:
        if ((u16)frame > 7)
            rig->position.y += 256 - ((*counter - 8) << 4);
        else
            rig->position.y += (*counter + 1) << 5;
    }
}
