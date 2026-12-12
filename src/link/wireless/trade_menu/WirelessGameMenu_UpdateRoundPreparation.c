#include "link/wireless/wireless_trade_menu.h"
#include "link/wireless/wireless_equipment.h"
#include "global.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "engine/engine_pause_flags.h"
void WirelessGameMenu_SetStatusPanelState(struct WirelessGameExchange *, int);
void WirelessGameMenu_SignalStatusPanel(struct WirelessGameExchange *);
void Player_EnterStateTen(void);
void Player_EnterStateEleven(void);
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
                if (GameState_SelectedEquipmentId(gGameState) == WIRELESS_ITEM_FIRST_FORM) {
                    p->equipmentMode = WIRELESS_FORM_FIRST;
                    Player_EnterStateEleven();
                } else if (GameState_SelectedEquipmentId(gGameState) == WIRELESS_ITEM_SECOND_FORM) {
                    p->equipmentMode = WIRELESS_FORM_SECOND;
                    Player_EnterStateTen();
                }
                break;
            case WIRELESS_FORM_FIRST:
                if (GameState_SelectedEquipmentId(gGameState) == WIRELESS_ITEM_SECOND_FORM) {
                    p->equipmentMode = WIRELESS_FORM_SECOND;
                    Player_EnterStateTen();
                } else {
                    p->equipmentMode = WIRELESS_FORM_NONE;
                    Player_EnterStateEleven();
                }
                break;
            case WIRELESS_FORM_SECOND:
                if (GameState_SelectedEquipmentId(gGameState) == WIRELESS_ITEM_FIRST_FORM) {
                    p->equipmentMode = WIRELESS_FORM_FIRST;
                    Player_EnterStateEleven();
                } else {
                    p->equipmentMode = WIRELESS_FORM_NONE;
                    Player_EnterStateTen();
                }
                break;
        }
        Player_SetTransitionMode(
            WirelessGame_GetSelectedEquipmentEffect(GameState_SelectedEquipmentId(gGameState)));
    } else
        p->timer++;
}
