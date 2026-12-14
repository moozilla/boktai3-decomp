#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Rise(struct VanargandPairAttack *object)
{
    struct VanargandPairAttack *panel = object;
    if (Vanargand_ConsumeActionEntry(panel))
        Vanargand_RequestState(panel, VANARGAND_STATE_RISE);
    if (panel->finished) {
        object->mode = 0;
        VanargandAttack_UpdateRow(object);
        VanargandAttack_Start(object);
    }
}
