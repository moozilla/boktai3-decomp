#include "monsters/ivy/phase_object.h"
// Runs the phase update callback and counts completions; after three it switches the secondary transition to PhaseObject_ApproachTarget
u8 Callback_InvokeActor(void *, void *);
void PhaseObject_ApproachTarget(struct PhaseObject *);

void PhaseObject_WaitForActionCompletions(struct PhaseObject *p)
{
    if (p->phaseUpdate && Callback_InvokeActor(p, p->phaseUpdate))
        p->actionCompletions++;
    if (p->actionCompletions > 2) {
        p->actionCompletions = 0;
        p->secondaryTransition = PhaseObject_ApproachTarget;
    }
}
