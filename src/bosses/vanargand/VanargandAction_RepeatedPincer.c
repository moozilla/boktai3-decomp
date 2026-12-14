#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_RepeatedPincer(void *object)
{
    struct VanargandPairAttack *panel = object;
    if (Vanargand_ConsumeActionEntry(panel)) {
        Vanargand_RequestState(panel, VANARGAND_STATE_REPEATED_PINCER);
        panel->actionTimer = 0;
    }
    if (panel->finished) {
        VanargandAttack_UpdateRow(object);
        VanargandAttack_Start(object);
    }
}
