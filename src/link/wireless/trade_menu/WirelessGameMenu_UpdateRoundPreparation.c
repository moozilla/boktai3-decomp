#include "link/wireless/wireless_trade_menu.h"
#include "global.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "engine/engine_pause_flags.h"
void WirelessGameMenu_SetStatusPanelState(struct WirelessGameExchange *, int);
void WirelessGameMenu_SignalStatusPanel(struct WirelessGameExchange *);
void Player_EnterStateTen(void);
void Player_EnterStateEleven(void);
s32 WirelessGame_GetSelectedEquipmentEffect(int);
void Player_SetTransitionMode(s32);
void WirelessGameMenu_UpdateRoundPreparation(struct WirelessGameExchange *p)
{
    if (p->entered) {
        p->entered = 0;
        p->roundCount++;
        if (p->roundCount >= WIRELESS_MAX_ROUNDS)
            p->roundCount = WIRELESS_MAX_ROUNDS;
        WirelessGameMenu_SetStatusPanelState(p, WIRELESS_PANEL_PREPARING);
    }
    if (p->timer >= WIRELESS_PREPARATION_FRAMES) {
        WirelessGameMenu_EnterState(p, WIRELESS_MENU_ACTIVE_ROUND);
        Engine_ClearPauseFlags(4);
        WirelessGameMenu_SignalStatusPanel(p);
        switch (p->equipmentMode) {
            case WIRELESS_FORM_NONE:
                if (*(gGameState->slots88 + gGameState->selected) == WIRELESS_ITEM_FIRST_FORM) {
                    p->equipmentMode = WIRELESS_FORM_FIRST;
                    Player_EnterStateEleven();
                } else if (*(gGameState->slots88 + gGameState->selected) ==
                           WIRELESS_ITEM_SECOND_FORM) {
                    p->equipmentMode = WIRELESS_FORM_SECOND;
                    Player_EnterStateTen();
                }
                break;
            case WIRELESS_FORM_FIRST:
                if (*(gGameState->slots88 + gGameState->selected) == WIRELESS_ITEM_SECOND_FORM) {
                    p->equipmentMode = WIRELESS_FORM_SECOND;
                    Player_EnterStateTen();
                } else {
                    p->equipmentMode = WIRELESS_FORM_NONE;
                    Player_EnterStateEleven();
                }
                break;
            case WIRELESS_FORM_SECOND:
                if (*(gGameState->slots88 + gGameState->selected) == WIRELESS_ITEM_FIRST_FORM) {
                    p->equipmentMode = WIRELESS_FORM_FIRST;
                    Player_EnterStateEleven();
                } else {
                    p->equipmentMode = WIRELESS_FORM_NONE;
                    Player_EnterStateTen();
                }
                break;
        }
        Player_SetTransitionMode(
            WirelessGame_GetSelectedEquipmentEffect(*(gGameState->slots88 + gGameState->selected)));
    } else
        p->timer++;
}
