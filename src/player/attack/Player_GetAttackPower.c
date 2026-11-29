#include "global.h"

s32 Player_CalculateTotalAttackPower(struct Player *, s32);

s32 Player_GetAttackPower(struct Player *p)
{
    return Player_CalculateTotalAttackPower(p, 0);
}
