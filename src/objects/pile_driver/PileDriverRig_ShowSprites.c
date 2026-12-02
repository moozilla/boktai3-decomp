#include "objects/pile_driver/pile_driver_rig.h"
void PileDriverRig_ShowSprites(struct PileDriverRig *rig)
{
    s32 i;
    rig->main.render.flags &= ~1;
    for (i = 0; i < 8; i++)
        rig->primary[i].flags &= ~1;
    for (i = 0; i < 6; i++)
        rig->secondary[i].flags &= ~1;
}
