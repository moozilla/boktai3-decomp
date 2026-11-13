#include "octopus.h"

/* Like Ivy_ResetPhase, but the phase's behaviour byte restarts at 1. */

static inline void Ivy_ResetPhaseActive(struct SceneActorRegistryResetView *p)
{
    u32 one = 1;
    u8 *state = &p->state2A8;
    u32 zero = 0;
    *state = zero;
    p->phase2A9 = zero;
    p->behavior2AA = one;
    p->counter2AC = zero;
    p->field2B1 = one;
}

/* Count frames until the limit at sub + 0x42, then restart the phase
   (see sub_080F0108 for the empty test of the taken flag). */

void sub_080EBA84(struct SceneActorRegistryResetView *p)
{
    struct SceneActorChaseGroup *sub = &p->group;
    if (SceneActorControl_TakeFlag(&p->field2B1)) {
        DEBUG_PRINT();
    }
    if (sub->common.gate.duration <= (*(s32 *)&p->counter2AC))
        Ivy_ResetPhaseActive(p);
    else
        ((*(s32 *)&p->counter2AC))++;
}
