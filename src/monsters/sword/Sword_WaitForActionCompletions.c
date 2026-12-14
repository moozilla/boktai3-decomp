#include "monsters/sword/phase_object.h"
// Runs the phase update callback and counts completions; after three it switches the secondary transition to Sword_ApproachTarget
u8 Callback_InvokeActor(void *, void *);
void Sword_ApproachTarget(struct PhaseObject *);

void Sword_WaitForActionCompletions(struct PhaseObject *p)
{
    if (p->phaseUpdate && Callback_InvokeActor(p, p->phaseUpdate))
        p->actionCompletions++;
    if (p->actionCompletions > 2) {
        p->actionCompletions = 0;
        p->secondaryTransition = Sword_ApproachTarget;
    }
}
