#include "global.h"
#include "player/equipment_flags.h"

s32 Player_CalculateBaseAttackPower(struct Player *, s32);
s32 Div(s32, s32);

s32 Player_CalculateTotalAttackPower(struct Player *player, s32 adjustment)
{
    s32 i;
    s32 power = Player_CalculateBaseAttackPower(player, adjustment);
    for (i = 0; i < 3; i++) {
        if (player->statModifierContext.statModifierCallbacks[i])
            power += player->statModifierContext.statModifierCallbacks[i](
                &player->statModifierContext, power);
    }
    /* The drain uses the same flag in PlayerContact_ApplyTerrainDamage. */
    if (Player_TestEquipmentFlag(player, EQUIPMENT_LIFE_POWER))
        power += Div(player->life * 20, player->maxLife);
    return power;
}
