#include "global.h"
#include "engine/engine.h"
#include "link/wireless/wireless_game_items_and_display.h"
void WirelessGameDisplay_UpdateStatusIcons(struct WirelessGameDisplay *p)
{
    int value = WirelessGame_GetRemotePlayerHealthPercent();
    int category = 0;
    int opponentValue;
    int opponentCategory;
    if (value <= WIRELESS_HEALTH_HIGH_PERCENT) {
        category = 2;
        if (value > WIRELESS_HEALTH_LOW_PERCENT)
            category = 1;
    }
    Anim_LoadKeyframe(&p->extra[0], &p->extraResource,
                      (u16)(category + WIRELESS_PLAYER_HEALTH_KEYFRAME), 0);
    opponentValue = WirelessGame_GetRemoteOpponentHealthPercent();
    opponentCategory = 0;
    if (opponentValue <= WIRELESS_HEALTH_HIGH_PERCENT) {
        opponentCategory = 2;
        if (opponentValue > WIRELESS_HEALTH_LOW_PERCENT)
            opponentCategory = 1;
    }
    Anim_LoadKeyframe(&p->extra[1], &p->extraResource,
                      (u16)(opponentCategory | WIRELESS_OPPONENT_HEALTH_KEYFRAME), 0);
}
