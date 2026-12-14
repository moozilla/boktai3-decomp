#include "ui/town/shop_actions.h"
void Shop_BeginEquipmentSwapPair(struct Shop *panel)
{
    struct ContactPosition starts[2], targets[2];
    u32 enabled[2], frames[2], attributes[2];
    s32 i;
    for (i = 0; i < 2; i++) {
        u32 slot;
        s32 id, equipped;
        if (i == 0)
            slot = panel->grid.savedSelection;
        else
            slot = panel->grid.selection;
        panel->display.sprites[SCENE_PANEL_INVENTORY + slot].flags |= 1;
        equipped = Shop_FindEquippedSlot(slot);
        if (equipped >= 0)
            panel->display.sprites[SCENE_PANEL_EQUIPPED_MARKS + equipped].flags |= 1;
        id = Inventory_GetEquipmentId(slot);
        if (id != 0xFF) {
            enabled[i] = 1;
            frames[i] = id + 0xF0;
        } else {
            enabled[i] = 0;
            frames[i] = 0xF0;
        }
        attributes[i] = 0x373;
        SceneInput_GetGridPosition(&starts[i], slot);
    }
    for (i = 0; i < 2; i++)
        targets[i] = starts[1 - i];
    SceneInput_BeginPairTransition(&panel->transition, enabled, starts, targets, frames, attributes,
                                   12);
    Sound_PlaySong(0x38A);
}
