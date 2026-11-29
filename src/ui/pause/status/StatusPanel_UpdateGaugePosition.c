#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

s32 Div(s32, s32);

void StatusPanel_UpdateGaugePosition(struct SceneHudState *p)
{
    struct Player *player = p->actionOwner;
    s32 amount = player->currentStatB + p->valueRate;
    s32 maximum = player->maximumStatB;
    s32 position;

    if (amount == 0)
        position = 0;
    else
        position = Div((amount - 1) * 79, maximum - 1) + 1;
    p->statMarkers[0][0].flags &= ~1;
    p->statMarkers[0][0].position.x = position - 152;
    p->statMarkers[0][0].position.y = -40;
}
