#include "link/wireless/wireless_trade_menu.h"
#include "global.h"
#include "engine/word_flags.h"

int WirelessExchange_SendPacket(struct WirelessGameExchange *, int, const u32 *, int);
void WirelessGameMenu_SetStatusPanelState(struct WirelessGameExchange *, int);
void WirelessGameMenu_ConsumeSelectedItem(struct WirelessGameExchange *);
void WirelessGameMenu_ConsumeSelectedEquipment(struct WirelessGameExchange *);
void WirelessExchange_ApplyReceivedCounts(struct WirelessGameExchange *);
void WirelessGameMenu_SignalStatusPanel(struct WirelessGameExchange *);

void WirelessGameMenu_UpdateSelectionExchange(struct WirelessGameExchange *p)
{
    u32 data;
    if (p->entered) {
        p->entered = 0;
        data = 0;
        data |= WirelessGameExchange_PackCounts(p);
        WirelessExchange_SendPacket(p, WIRELESS_PACKET_SELECTION, &data, 1);
        WirelessGameMenu_SetStatusPanelState(p, WIRELESS_PANEL_WAITING);
        WirelessGameMenu_ConsumeSelectedItem(p);
        WirelessGameMenu_ConsumeSelectedEquipment(p);
    }
    if (WordFlags_Test(&p->exchangeFlags, WIRELESS_EXCHANGE_SELECTION) ==
        WIRELESS_EXCHANGE_SELECTION) {
        WirelessExchange_ApplyReceivedCounts(p);
        {
            u32 mask = ~12;
            p->exchangeFlags &= mask;
        }
        WirelessGameMenu_EnterState(p, WIRELESS_MENU_READY_EXCHANGE);
        WirelessGameMenu_SignalStatusPanel(p);
    } else {
        p->timer++;
    }
}
