#include "octopus.h"

/* Count frames; after 60, restart the phase (the count still advances).
   The empty test of the taken flag is what the sibling sub_080F0108 needs
   too: without it cse carries values across and reload picks other
   registers. */

void sub_080EB8CC(struct SceneActorRegistryResetView *p)
{
    if (SceneActorControl_TakeFlag(&p->field2B1)) {
        DEBUG_PRINT();
    }
    if ((*(s32 *)&p->counter2AC) > 60)
        Octopus_ResetPhase(p);
    ((*(s32 *)&p->counter2AC))++;
}
