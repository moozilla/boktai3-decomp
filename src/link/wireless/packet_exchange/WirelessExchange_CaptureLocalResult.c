#include "link/wireless/wireless_trade_menu.h"

void WirelessExchange_CaptureLocalResult(struct WirelessGameExchange *p)
{
    struct WirelessGamePeerStats *local = &p->local;
    u32 result = p->playerDefeated;
    if (result)
        result = 2;
    else {
        result = p->opponentDefeated;
        if (result)
            result = 1;
    }
    local->result = result;
    local->elapsed = WIRELESS_ROUND_FRAMES - p->roundTimeLeft;
}
