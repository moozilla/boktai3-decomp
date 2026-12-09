#include "link/wireless/wireless_trade_menu.h"

int Wireless_GetStatus(void);
int Wireless_QueueNiPacket(u8 *);

void WirelessGameMenu_UpdateIdle(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateStartupDelay(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateRoundHandshake(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateSelection(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateSelectionExchange(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateReadyExchange(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateRoundPreparation(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateActiveRound(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateRoundResultExchange(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateOutcomeExchange(struct WirelessGameExchange *);
void WirelessGameMenu_UpdateResultsDelay(struct WirelessGameExchange *);
void WirelessTradeMenu_UpdateResultsPanel(struct WirelessGameExchange *);
void WirelessTradeMenu_UpdateSaveResult(struct WirelessGameExchange *);
void WirelessTradeMenu_UpdateExit(struct WirelessGameExchange *);
static void (*sWirelessTradeMenuStateHandlers[])(struct WirelessGameExchange *) = {
    WirelessGameMenu_UpdateIdle,
    WirelessGameMenu_UpdateStartupDelay,
    WirelessGameMenu_UpdateRoundHandshake,
    WirelessGameMenu_UpdateSelection,
    WirelessGameMenu_UpdateSelectionExchange,
    WirelessGameMenu_UpdateReadyExchange,
    WirelessGameMenu_UpdateRoundPreparation,
    WirelessGameMenu_UpdateActiveRound,
    WirelessGameMenu_UpdateRoundResultExchange,
    WirelessGameMenu_UpdateOutcomeExchange,
    WirelessGameMenu_UpdateResultsDelay,
    WirelessGameMenu_UpdateIdle,
    WirelessTradeMenu_UpdateResultsPanel,
    WirelessTradeMenu_UpdateSaveResult,
    WirelessTradeMenu_UpdateExit,
};

int WirelessTradeMenu_Update(struct WirelessGameExchange *menu)
{
    int busy = Wireless_GetStatus();
    if (!busy) {
        sWirelessTradeMenuStateHandlers[menu->state](menu);
        if (menu->pendingPacket) {
            if (Wireless_QueueNiPacket((u8 *)&menu->sendPacket) >= 0)
                menu->pendingPacket = 0;
        }
    }
    return 0;
}
