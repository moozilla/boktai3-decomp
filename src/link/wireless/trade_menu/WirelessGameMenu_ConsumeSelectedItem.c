#include "global.h"
#include "system/game_state/game_state.h"
#include "link/wireless/wireless_trade_menu.h"

void WirelessGameMenu_ConsumeSelectedItem(struct WirelessGameExchange *p)
{
    struct GameState *save = gGameState;
    int item;

    if (save->itemSlot > 7) {
        item = *(save->equippedSlots + save->itemSlot);
        if (item >= 0) {
            p->extraItemMask &= ~(1 << item);
        }
    } else {
        item = *(save->equippedSlots + save->itemSlot);
        p->itemMask &= ~(1 << item);
    }
}
