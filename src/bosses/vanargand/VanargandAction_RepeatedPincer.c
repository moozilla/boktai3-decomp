#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_RepeatedPincer(void *object)
{
    struct VanargandPairAttack *boss = object;
    if (Vanargand_ConsumeActionEntry(boss)) {
        Vanargand_RequestState(boss, VANARGAND_STATE_REPEATED_PINCER);
        boss->actionTimer = 0;
    }
    if (boss->finished) {
        VanargandAttack_UpdateRow(object);
        VanargandAttack_Start(object);
    }
}
