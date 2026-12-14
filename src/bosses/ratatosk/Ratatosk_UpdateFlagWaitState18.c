#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateFlagWaitState18(struct Ratatosk *actor)
{
    struct Ratatosk *self = actor;
    if (Ratatosk_ConsumeActionEntry(actor))
        Ratatosk_SetAnimation(actor, 0x12);
    if (!Ratatosk_TestFlags(actor, 1)) {
        self->interval = 1;
        Ratatosk_StartAction(actor, 0, 0, 1);
    } else
        actor->actionTimer++;
}
