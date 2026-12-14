#include "engine/engine_pause.h"
#include "global.h"
#include "player/player.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/engine.h"
#include "engine/ram.h"
u32 SceneHud_CanOpenFromStart(struct SceneHudState *p)
{
    struct Player *player;
    if (gPadState[0].pressed & START_BUTTON) {
        player = p->actionOwner;
        if (player && player->kind == 1 && player->actionMode != PLAYER_MODE_SABATA && !(player->statusFlags & 1) &&
            p->controlMode <= 2) {
            if (Engine_PauseBits(0x201))
                return 0;
            if (player->historyDirectionMode != 1)
                return 1;
        }
    }
    return 0;
}
