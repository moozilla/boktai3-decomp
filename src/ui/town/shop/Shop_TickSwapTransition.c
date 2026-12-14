#include "ui/town/shop_tail.h"
s32 SceneInput_TickPairTransition(struct SceneInputPair *);
void Inventory_SwapEquipmentEntries(u32, u32);
void Inventory_SwapConsumableSlots(u32, u32);
void Inventory_SwapAccessorySlots(u32, u32);
s32 Shop_TickSwapTransition(struct Shop *p)
{
    SceneInputPanel_ResetHighlights(&p->display, &p->highlight);
    if (SceneInput_TickPairTransition(&p->transition)) {
        switch (p->category) {
            case 0:
                Inventory_SwapEquipmentEntries(p->grid.savedSelection, p->grid.selection);
                break;
            case 1:
                Inventory_SwapConsumableSlots(p->grid.savedSelection, p->grid.selection);
                break;
            case 2:
                Inventory_SwapAccessorySlots(p->grid.savedSelection, p->grid.selection);
                break;
        }
        Shop_ResumeRearrangeAfterSwap(p);
    }
    return 0;
}
