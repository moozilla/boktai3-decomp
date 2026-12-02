#include "objects/pile_driver/pile_driver_rig_setup.h"
void PileDriverRig_RemoveSprites(struct PileDriverRig *rig)
{
    s32 i;
    Sprite_Remove(&rig->main.render);
    for (i = 0; i < 8; i++)
        Sprite_Remove(&rig->primary[i]);
    for (i = 0; i < 6; i++)
        Sprite_Remove(&rig->secondary[i]);
}
