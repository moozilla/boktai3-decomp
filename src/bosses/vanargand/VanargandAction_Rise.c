#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Rise(struct VanargandPairAttack *object)
{
    struct VanargandPairAttack *boss = object;
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_RISE);
    if (boss->base.actionFinished) {
        object->lowered = 0;
        VanargandAttack_UpdateRow(object);
        VanargandAttack_Start(object);
    }
}
