#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_Start(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    switch (q->pairTransition - 1) {
        case 0:
            if (ScenePair_CountPositiveCounters(q->pair) == 2) {
                if (q->pairLevel == 3) {
                    Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_COMBO);
                    break;
                }
                if (q->pairLevel > 1) {
                    Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_ALTERNATE_SLAM);
                    break;
                }
            }
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SIDE_STRIKE);
            break;
        case 1:
            if (q->mode == 0) {
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RETURN_THEN_VOLLEY);
                return;
            }
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_VOLLEY);
            break;
        case 2:
            if (q->pairLevel > 1)
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPEATED_PINCER);
            else
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_PINCER);
            break;
        case 3:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SHOCKWAVE);
            break;
        case 4:
            if (ScenePair_CountPositiveCounters(q->pair) > 0)
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_GRAB);
            else
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DASH);
            break;
        case 6:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_CHARGE_BEAM);
            break;
        case 7:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_LONG_HOLD);
            break;
        case 5:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
            break;
        case 9:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RISE);
            break;
        case 8:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REGROW_HALVES);
            return;
        default:
            return;
    }
}
