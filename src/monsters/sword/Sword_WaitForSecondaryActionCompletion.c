#include "monsters/sword/phase_object.h"
u32 Callback_InvokeActor(void *, void *);
void Sword_GrowCountdown(struct PhaseObject *);

void Sword_WaitForSecondaryActionCompletion(struct PhaseObject *p)
{
    if (p->phaseUpdate && (u8)Callback_InvokeActor(p, p->phaseUpdate))
        p->actionCompletions++;
    if (p->actionCompletions > 1) {
        p->actionCompletions = 0;
        p->secondaryTransition = Sword_GrowCountdown;
    }
}
