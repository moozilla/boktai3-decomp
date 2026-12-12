#ifndef GUARD_ENEMY_DEFEATS_H
#define GUARD_ENEMY_DEFEATS_H

#include "system/game_state/game_state.h"

typedef char EnemyDefeatCountsSizeCheck[sizeof(struct EnemyDefeatCounts) == 0x48 ? 1 : -1];
typedef char EnemyDefeatCategoryOffsetCheck[(u32) & ((struct GameState *)0)->defeats.ghoul == 0x53A
                                                ? 1
                                                : -1];
typedef char
    EnemyDefeatArmorOffsetCheck[(u32) & ((struct GameState *)0)->defeats.armor == 0x57E ? 1 : -1];
typedef char EnemyDefeatBonusOffsetCheck[(u32) & ((struct GameState *)0)->targetFlagBonuses == 0x58A
                                             ? 1
                                             : -1];
typedef char EnemyDefeatPlayerOffsetCheck[(u32) & ((struct GameState *)0)->defeatsByPlayer == 0x87C
                                              ? 1
                                              : -1];

static inline void EnemyDefeats_Increment(s16 *count)
{
    if (*count < 9999)
        *count = *count + 1;
    else
        *count = 9999;
}

static inline void EnemyDefeats_RecordTotals(void)
{
    EnemyDefeats_Increment(&gGameState->defeatsByPlayer[0]);
    EnemyDefeats_Increment(&gGameState->defeats.total);
}

static inline void EnemyDefeats_IncrementBonus(u32 index)
{
    s32 next = *(gGameState->targetFlagBonuses + index) + 1;
    if (next > 9999)
        next = 9999;
    else if (next < 0)
        next = 0;
    *(gGameState->targetFlagBonuses + index) = next;
}

/* The totals also cover categories without an individual counter.
 * For an enemy type, award one bonus to the lowest matching reaction bit. */
static inline void EnemyDefeats_RecordType(u32 reactionFlags, s16 *count)
{
    EnemyDefeats_Increment(count);
    if (reactionFlags & 0x80)
        EnemyDefeats_IncrementBonus(0);
    else if (reactionFlags & 0x100)
        EnemyDefeats_IncrementBonus(1);
    else if (reactionFlags & 0x200)
        EnemyDefeats_IncrementBonus(2);
    else if (reactionFlags & 0x400)
        EnemyDefeats_IncrementBonus(3);
    else if (reactionFlags & 0x800)
        EnemyDefeats_IncrementBonus(4);
}

#endif
