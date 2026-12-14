#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_StaggerExposed(void *object)
{
    struct VanargandPairAttack *p = object;
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p) && p->base.actionState != 22)
        Vanargand_RequestState(p, VANARGAND_STATE_STAGGER_LEAP);
    if (p->base.actionFinished) {
        if (q->stage <= 2 && q->phaseScripts[q->stage] && !q->part.breaks) {
            Vanargand_StartAction(p, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_STAGE_EVENT);
        } else {
            Vanargand_StartAction(p, VANARGAND_MODE_REACTION, 0, VANARGAND_REACT_RECOVER);
            Vanargand_RequestState(p, VANARGAND_STATE_RECOVER);
        }
    } else {
        p->base.actionTimer++;
    }
}
