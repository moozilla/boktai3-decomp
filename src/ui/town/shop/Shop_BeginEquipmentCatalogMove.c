#include "ui/town/shop_actions.h"
void Shop_BeginEquipmentCatalogMove(struct Shop *panel)
{
    struct ContactPosition starts[2], targets[2];
    u32 enabled[2], frames[2], attributes[2];
    enabled[0] = 1;
    frames[0] = panel->catalog[panel->grid.savedSelection - 16 + panel->page * 8] + 0xF0;
    attributes[0] = 0x373;
    SceneInput_GetGridPosition(&starts[0], panel->grid.savedSelection);
    SceneInput_GetGridPosition(&targets[0], panel->grid.selection);
    enabled[1] = 0;
    frames[1] = 0x189;
    attributes[1] = 0x373;
    starts[1].x = 0;
    starts[1].y = 0;
    starts[1].z = 0;
    targets[1].x = 0;
    targets[1].y = 0;
    targets[1].z = 0;
    SceneInput_BeginPairTransition(&panel->transition, enabled, starts, targets, frames, attributes,
                                   12);
    Sound_PlaySong(0x38A);
}
