#include "link/wireless/wireless_trade_menu.h"
#include "npc/story_character/state_actor.h"
#include "global.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_pause_flags.h"
#include "engine/word_flags.h"
void Hud_RegisterTimer(u16 *);
void WirelessGameMenu_SetStatusPanelState(struct WirelessGameExchange *, int);
void Sound_PlayTrackedSong(int);
void WirelessGameMenu_UpdateHealthIndicators(struct WirelessGameExchange *);
void WirelessGameMenu_SignalStatusPanel(struct WirelessGameExchange *);
int Mod(int, int);
int Div(int, int);
struct StateActor *SceneActors_GetBySlot(u32);
int WirelessExchange_SendPacket(struct WirelessGameExchange *, int, const u32 *, int);
void Hud_ClearTimer(void);
void Sound_PlaySong(int);
void WirelessGameMenu_UpdateActiveRound(struct WirelessGameExchange *p)
{
    u32 data;
    u8 *entered = &p->entered;
    if (*entered) {
        *entered = 0;
        p->roundTimeLeft = WIRELESS_ROUND_FRAMES;
        Hud_RegisterTimer(&p->roundTimeLeft);
        WirelessGameMenu_SetStatusPanelState(p, WIRELESS_PANEL_ACTIVE_ROUND);
        Sound_PlayTrackedSong(22);
        p->roundActive = 1;
    }
    WirelessGameMenu_UpdateHealthIndicators(p);
    if (p->timer == 30) {
        WirelessGameMenu_SignalStatusPanel(p);
    }
    if (Mod(p->timer, 60) == 0) {
        struct Player *actor = gPlayers[0];
        struct StateActor *target = SceneActors_GetBySlot(0);
        int a, b;
        if (actor && actor->maximumStatA) {
            a = Div(100 * actor->currentStatA, actor->maximumStatA);
        } else {
            a = 0;
        }
        if ((a == 0) && actor->currentStatA) {
            a = 1;
        }
        if (target && (target->maxHealth > 0)) {
            b = Div(100 * target->health, target->maxHealth);
        } else {
            b = 0;
        }
        if (b == 0 && target->health > 0)
            b = 1;
        data = a | (b << 8);
        data |= WirelessGameExchange_PackCounts(p) << 16;
        WirelessExchange_SendPacket(p, WIRELESS_PACKET_ROUND_STATUS, &data, 1);
    }
    if (p->playerDefeated || p->opponentDefeated ||
        WordFlags_Test(&p->exchangeFlags, WIRELESS_EXCHANGE_PEER_RESULT)) {
        Hud_ClearTimer();
        WirelessGameMenu_EnterState(p, WIRELESS_MENU_ROUND_RESULT_EXCHANGE);
        return;
    }
    if (!--p->roundTimeLeft) {
        Hud_ClearTimer();
        Sound_PlaySong(0x372);
        WirelessGameMenu_EnterState(p, WIRELESS_MENU_ROUND_HANDSHAKE);
        Engine_SetPauseFlags(4);
        p->roundActive = 0;
    } else {
        p->timer++;
    }
}
