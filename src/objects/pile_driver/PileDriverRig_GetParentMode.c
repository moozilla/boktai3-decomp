#include "objects/pile_driver/pile_driver_rig.h"
u32 PileDriverRig_GetParentMode(struct PileDriverRig *rig)
{
    return rig->parent->paletteMode;
}
