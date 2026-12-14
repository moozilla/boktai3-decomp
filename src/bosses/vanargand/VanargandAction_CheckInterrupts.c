#include "bosses/vanargand/vanargand_pair_attack.h"
u32 VanargandPair_AnyHalfRequestsBeam(void *);
s32 VanargandAction_CheckInterrupts(struct VanargandPairAttack *panel)
{
    u32 two = 2;
    if (panel->flags & two) {
        Vanargand_StartAction(panel, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_DEFEAT);
        return 1;
    }
    if (panel->flags & 0x10000) {
        Vanargand_StartAction(panel, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_PART_LEAP);
        return 1;
    }
    if (panel->flags & 1) {
        if (ScenePair_CountPositiveCounters(panel->pair) == 0)
            Vanargand_StartAction(panel, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_STAGGER_EXPOSED);
        else
            Vanargand_StartAction(panel, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_STAGGER);
        return 1;
    }
    if (VanargandPair_AnyHalfRequestsBeam(panel->pair)) {
        Vanargand_StartAction(panel, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_CHARGE_BEAM);
        return 1;
    }
    if (ScenePair_CountPositiveCounters(panel->pair) == 0 && panel->mode != 1 &&
        panel->actionPhase != 11 && panel->actionPhase != 14 && panel->actionPhase != 1) {
        Vanargand_StartAction(panel, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_DESCEND);
        return 1;
    }
    return 0;
}
