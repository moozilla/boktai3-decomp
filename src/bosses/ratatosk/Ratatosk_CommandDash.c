#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

u32 Trigger_ConsumePending(void *latch, u32 expected);

void Ratatosk_CommandDash(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    Ratatosk_SetFacing(p, p->base.playerBearings[0]);
    if (Ratatosk_ConsumeActionEntry(p)) {
        if (q->scaleMode == 0)
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_STRETCH);
        else
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_DASH);
    }
    if (p->base.actionFinished) {
        if (q->base.actionState != RATATOSK_MOVE_STRETCH) {
            Trigger_ConsumePending(&p->base.messages, 1);
            return;
        }
        Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
    }
    p->base.actionTimer++;
}
