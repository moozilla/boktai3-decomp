#include "bosses/vanargand/vanargand_head_transition.h"

void VanargandHead_UpdateSecondaryTransitionWait(struct VanargandHeadTransition *actor)
{
    VanargandHead_TakeActionEntry(actor);
    actor->actionTimer++;
}
