#include "link/wireless/wireless_trade_menu.h"

int Wireless_GetStatus(void);
int Wireless_QueueNiPacket(u8 *);

extern void (*const gWirelessTradeMenuStateHandlers[])(struct WirelessGameExchange *);

int WirelessTradeMenu_Update(struct WirelessGameExchange *menu)
{
    int busy = Wireless_GetStatus();
    if (!busy) {
        gWirelessTradeMenuStateHandlers[menu->state](menu);
        if (menu->pendingPacket) {
            if (Wireless_QueueNiPacket((u8 *)&menu->sendPacket) >= 0)
                menu->pendingPacket = 0;
        }
    }
    return 0;
}
