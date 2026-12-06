#include "global.h"
#include "player/player.h"
// calls Player_RefreshEquipment(p 0) during Player_InitializeFromScript

void Player_RefreshEquipment(struct Player *p, s32 q);

void Player_InitEquipment(struct Player *p)
{
    Player_RefreshEquipment(p, 0);
}
