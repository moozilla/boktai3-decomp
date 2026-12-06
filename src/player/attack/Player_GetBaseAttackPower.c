#include "global.h"
// wrapper returning Player_CalculateBaseAttackPower(p 0)
s32 Player_CalculateBaseAttackPower(void *, s32);

s32 Player_GetBaseAttackPower(void *p)
{
    return Player_CalculateBaseAttackPower(p, 0);
}
