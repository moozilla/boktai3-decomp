#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

u32 Trigger_ConsumePending(void *latch, u32 expected);

void Ratatosk_CommandDash(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    Ratatosk_SetFacing(p, p->requestedAngle);
    if (Ratatosk_ConsumeActionEntry(p)) {
        if (q->scaleMode == 0)
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_STRETCH);
        else
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_DASH);
    }
    if (p->actionFinished) {
        if (q->actionState != RATATOSK_MOVE_STRETCH) {
            Trigger_ConsumePending(&p->receiver, 1);
            return;
        }
        Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
    }
    p->actionTimer++;
}
