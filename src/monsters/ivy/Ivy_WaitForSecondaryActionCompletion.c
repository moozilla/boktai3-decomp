#include "monsters/ivy/phase_object.h"
u32 Callback_InvokeActor(void *, void *);
void PhaseObject_GrowCountdown(struct PhaseObject *);

void Ivy_WaitForSecondaryActionCompletion(struct PhaseObject *p)
{
    if (p->phaseUpdate && (u8)Callback_InvokeActor(p, p->phaseUpdate))
        p->actionCompletions++;
    if (p->actionCompletions > 1) {
        p->actionCompletions = 0;
        p->secondaryTransition = PhaseObject_GrowCountdown;
    }
}
