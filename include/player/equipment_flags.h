#ifndef GUARD_PLAYER_EQUIPMENT_FLAGS_H
#define GUARD_PLAYER_EQUIPMENT_FLAGS_H

#include "player/player.h"

/* Equipment flags occupy three consecutive words. These numbers are bit
 * indices across all three, as used by PlayerAction_RefreshFlagState.
 * Each accessory can grant two effects, and a single effect can set
 * multiple flags. The effect codes in the item table are a separate set.
 * Flags named for an item identify its source when the effect is uncertain. */
enum PlayerEquipmentFlag {
    EQUIPMENT_HALVE_CHARGE_COST = 0,
    EQUIPMENT_REGEN_LIFE = 2,
    EQUIPMENT_LOSE_LIFE = 3,
    EQUIPMENT_REGEN_ENERGY = 4,
    EQUIPMENT_LOSE_ENERGY = 5,

    EQUIPMENT_RESIST_WIND = 7,
    EQUIPMENT_PREVENT_POISON = 8,
    EQUIPMENT_BUCKLER = 9,
    EQUIPMENT_POWER_WRIST = 10,
    EQUIPMENT_RAINCOAT = 11,
    EQUIPMENT_SPIRIT_BUG_BOOST = 12,
    EQUIPMENT_EXTRA_EXPERIENCE = 15,
    EQUIPMENT_HALF_EXPERIENCE = 16,
    EQUIPMENT_SOLAR_FRUIT_BOOST = 17,
    EQUIPMENT_SOLAR_GAUGE_BOOST = 18,
    EQUIPMENT_FASTER_SPOILAGE = 20,
    EQUIPMENT_SPIKE_MAIL = 26,
    EQUIPMENT_LIFE_POWER = 27,
    EQUIPMENT_CROSSOVER_SET = 28,
    EQUIPMENT_GUARD_STATUS = 29,
    EQUIPMENT_HALVE_DAMAGE = 30,
    EQUIPMENT_BLUES_PALETTE = 31,

    EQUIPMENT_TOMAHAWK_PALETTE = 32,
    EQUIPMENT_LAVA_GUARD = 33,
    EQUIPMENT_SILENT_STEPS = 34,
    EQUIPMENT_INVISIBLE = 35,
    EQUIPMENT_REVEAL_HIDDEN = 36,
    EQUIPMENT_BLUES_DASH = 37,
    EQUIPMENT_WINGED_BOOTS = 38,
    EQUIPMENT_SLOW_WALK = 39,
    EQUIPMENT_HEAL_WHILE_MOVING = 40,
    EQUIPMENT_DRAIN_WHILE_MOVING = 42,
    EQUIPMENT_EXTRA_ENERGY_COST = 43,
    EQUIPMENT_FASTER_TRANCE = 45,
    EQUIPMENT_SLOWER_TRANCE = 46,
    EQUIPMENT_WORN_SET = 48,
    EQUIPMENT_FUNNY_SHOES = 49,

    EQUIPMENT_REDUCE_DAMAGE = 50,
    EQUIPMENT_SPR_DEFENSE = 51,
    EQUIPMENT_DAY_DEFENSE = 52,
    EQUIPMENT_NIGHT_DEFENSE = 53,
    EQUIPMENT_SOLAR_DEFENSE = 54,
    EQUIPMENT_SOLAR_WEAKNESS = 56,
    EQUIPMENT_DAY_WEAKNESS = 57,
    EQUIPMENT_NIGHT_WEAKNESS = 58,
    EQUIPMENT_SPR_ATTACK = 59,
    EQUIPMENT_VERTICAL_CUT = 60,
    EQUIPMENT_THRUST = 61,
    EQUIPMENT_TOMAHAWK_ATTACK = 62,
    EQUIPMENT_DAY_ATTACK = 63,

    EQUIPMENT_NIGHT_ATTACK = 64,
    EQUIPMENT_SOLAR_ATTACK = 65,
    EQUIPMENT_WEAK_DAY_ATTACK = 66,
    EQUIPMENT_WEAK_NIGHT_ATTACK = 67,
};

static inline u32 Player_ReadEquipmentBit(const u32 *field, u32 index)
{
    u32 mask = 1u << (index & 31);
    return *field & mask;
}

static inline u32 Player_TestEquipmentFlag(const struct Player *player, u32 index)
{
    if (!player || index >= 96)
        return 0;
    if (index > 63)
        return Player_ReadEquipmentBit(&player->actionStateFlags, index);
    if (index > 31)
        return Player_ReadEquipmentBit(&player->actionFlags, index);
    return Player_ReadEquipmentBit(&player->statBonusFlags, index);
}

#endif
