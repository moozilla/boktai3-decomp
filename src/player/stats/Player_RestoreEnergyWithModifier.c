#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"
void Player_AddEnergy(struct Player *, u32);
void Player_RestoreEnergyWithModifier(struct Player *p, u32 amount)
{
    if (p != 0 && Player_ReadStatusBits(&p->statBonusFlags, 0x1000))
        Player_AddEnergy(p, amount << 1);
    else
        Player_AddEnergy(p, amount);
}
