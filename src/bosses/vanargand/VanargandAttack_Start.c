#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_Start(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    switch (q->attackChoice) {
        case VANARGAND_ATTACK_STRIKE:
            if (ScenePair_CountPositiveCounters(q->pair) == 2) {
                if (q->healthLevel == 3) {
                    Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_COMBO);
                    break;
                }
                if (q->healthLevel > 1) {
                    Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_ALTERNATE_SLAM);
                    break;
                }
            }
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SIDE_STRIKE);
            break;
        case VANARGAND_ATTACK_VOLLEY:
            if (q->lowered == 0) {
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RETURN_THEN_VOLLEY);
                return;
            }
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_VOLLEY);
            break;
        case VANARGAND_ATTACK_PINCER:
            if (q->healthLevel > 1)
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPEATED_PINCER);
            else
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_PINCER);
            break;
        case VANARGAND_ATTACK_SHOCKWAVE:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_SHOCKWAVE);
            break;
        case VANARGAND_ATTACK_GRAB:
            if (ScenePair_CountPositiveCounters(q->pair) > 0)
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_GRAB);
            else
                Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DASH);
            break;
        case VANARGAND_ATTACK_BEAM:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_CHARGE_BEAM);
            break;
        case VANARGAND_ATTACK_LONG_HOLD:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_LONG_HOLD);
            break;
        case VANARGAND_ATTACK_REPOSITION:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
            break;
        case VANARGAND_ATTACK_RISE:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_RISE);
            break;
        case VANARGAND_ATTACK_REGROW:
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REGROW_HALVES);
            return;
        default:
            return;
    }
}
