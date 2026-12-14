#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_IdleWait(void *object)
{
    struct VanargandPairAttack *boss = object;
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestMove(boss, VANARGAND_MOVE_IDLE);
    if (boss->base.actionTimer > 128) {
        VanargandAttack_UpdateRow(object);
        VanargandAttack_Start(object);
    }
    boss->base.actionTimer++;
}
