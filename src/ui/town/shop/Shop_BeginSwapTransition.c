#include "ui/town/shop_states.h"
void Shop_BeginSwapTransition(struct Shop *panel)
{
    panel->interactionFlags = 0x80;
    switch (panel->category) {
        case 0:
            Shop_BeginEquipmentSwapPair((void *)panel);
            break;
        case 1:
            Shop_BeginItemSwapPair((void *)panel);
            break;
        case 2:
            Shop_BeginAccessorySwapPair((void *)panel);
            break;
    }
    Shop_SetControllerCallback(panel, Shop_TickSwapTransition);
}
