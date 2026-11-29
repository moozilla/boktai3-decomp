#include "link/wireless/wireless_trade_menu.h"
#include "global.h"
#include "engine/word_flags.h"
#include "player/player.h"
#include "player/player_slot_status.h"
void PaletteLevels_Reset(void);
void WirelessExchange_CaptureLocalResult(struct WirelessGameExchange *);
int WirelessExchange_SendPacket(struct WirelessGameExchange *, int, const u32 *, int);
void WirelessGameMenu_SetStatusPanelState(struct WirelessGameExchange *, int);
void Sound_FadeOutChannel10(int);
void PlayerCue_Stand(struct Player *, s32);
void WirelessGameMenu_UpdateRoundResultExchange(struct WirelessGameExchange *p)
{
    if (p->entered) {
        struct WirelessGamePeerStats *local;
        u32 data;
        p->entered = 0;
        PaletteLevels_Reset();
        WirelessExchange_CaptureLocalResult(p);
        local = &p->local;
        data = (u16)local->elapsed | ((local->result & 3) << 16);
        WirelessExchange_SendPacket(p, WIRELESS_PACKET_ROUND_RESULT, &data, 1);
        WirelessGameMenu_SetStatusPanelState(p, WIRELESS_PANEL_ROUND_RESULT);
        Sound_FadeOutChannel10(4);
        if (!PlayerSlot_ReadStatus(0, 4))
            PlayerCue_Stand(gPlayers[0], -1);
    }
    if (p->timer > 29 && WordFlags_Test(&p->exchangeFlags, WIRELESS_EXCHANGE_ROUND_RESULT) ==
                             WIRELESS_EXCHANGE_ROUND_RESULT) {
        p->exchangeFlags &= ~WIRELESS_EXCHANGE_ROUND_RESULT;
        WirelessGameMenu_EnterState(p, WIRELESS_MENU_OUTCOME_EXCHANGE);
    } else
        p->timer++;
}
