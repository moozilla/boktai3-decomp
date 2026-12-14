#include "monsters/sword/phase_object.h"
void Sword_TickCountdown(struct PhaseObject *);

/* Every fourth frame, grow value by step until it reaches limit, then
   hand over to Sword_TickCountdown. */
void Sword_GrowCountdown(struct PhaseObject *p)
{
    if (!(p->frame & 3)) {
        if (p->countdown >= p->countdownLimit)
            p->secondaryTransition = Sword_TickCountdown;
        else
            p->countdown += p->countdownStep;
    }
}
