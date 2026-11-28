#include "global.h"
#include "player/player.h"

s32 Player_GetSpecialAttackPower(s32, s32);

s32 Player_GetEquipmentLevelBonus(const struct PlayerActionEntry *entry)
{
    return Player_GetSpecialAttackPower(0, entry->kind - 1);
}
