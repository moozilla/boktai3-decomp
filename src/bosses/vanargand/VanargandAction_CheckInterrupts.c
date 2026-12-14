#include "bosses/vanargand/vanargand_pair_attack.h"
u32 VanargandPair_AnyHalfRequestsBeam(void *);
s32 VanargandAction_CheckInterrupts(struct VanargandPairAttack *boss)
{
    u32 two = 2;
    if (boss->base.actionFlags & two) {
        Vanargand_StartAction(boss, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_DEFEAT);
        return 1;
    }
    if (boss->base.actionFlags & VANARGAND_FLAG_PART_LEAP) {
        Vanargand_StartAction(boss, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_PART_LEAP);
        return 1;
    }
    if (boss->base.actionFlags & VANARGAND_FLAG_STAGGER) {
        if (ScenePair_CountPositiveCounters(boss->pair) == 0)
            Vanargand_StartAction(boss, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_STAGGER_EXPOSED);
        else
            Vanargand_StartAction(boss, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_STAGGER);
        return 1;
    }
    if (VanargandPair_AnyHalfRequestsBeam(boss->pair)) {
        Vanargand_StartAction(boss, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_CHARGE_BEAM);
        return 1;
    }
    if (ScenePair_CountPositiveCounters(boss->pair) == 0 && boss->lowered != 1 &&
        boss->base.actionPhase != VANARGAND_FIGHT_DESCEND && boss->base.actionPhase != VANARGAND_FIGHT_RISE &&
        boss->base.actionPhase != VANARGAND_FIGHT_REGROW_HALVES) {
        Vanargand_StartAction(boss, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_DESCEND);
        return 1;
    }
    return 0;
}
