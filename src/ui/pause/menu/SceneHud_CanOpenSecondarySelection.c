#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
s32 SceneHud_CanOpenSecondarySelection(struct SceneHudState *p)
{
    struct Player *owner = p->actionOwner;
    if (owner->actionMode == PLAYER_MODE_SABATA)
        return 0;
    if (!(gPadState[0].held & SELECT_BUTTON))
        return 0;
    if (!owner)
        return 0;
    if (owner->kind != 1)
        return 0;
    if (owner->historyDirectionMode == 1)
        return 0;
    if (owner->statusFlags & 1)
        return 0;
    if (!p->secondaryInputEnabled)
        return 0;
    if (p->controlMode > 2)
        return 0;
    if (Engine_PauseBits(0x201))
        return 0;
    return 1;
}
