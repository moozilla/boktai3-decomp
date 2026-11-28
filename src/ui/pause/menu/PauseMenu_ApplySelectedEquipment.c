#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void Player_SetActionRequest(struct Player *, s32);

void PauseMenu_ApplySelectedEquipment(struct SceneHudState *p)
{
    if (p->primarySelection >= 0 && p->primaryVisible)
        Player_SetActionRequest(p->actionOwner, p->primaryOptions[p->primarySelection].icon);
    else
        Player_SetActionRequest(p->actionOwner, -1);
}
