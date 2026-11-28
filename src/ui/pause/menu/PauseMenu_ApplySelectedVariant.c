#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void Player_SetWeaponMode(struct Player *, s32);

void PauseMenu_ApplySelectedVariant(struct SceneHudState *p)
{
    Player_SetWeaponMode(p->actionOwner, p->tertiaryOptions[p->tertiarySelection].icon);
}
