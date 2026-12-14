#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Same as Ratatosk_CommandDash, but marks the sequence done instead of consuming a
 * trigger (provisional name). */
void Ratatosk_UpdateRelocate(struct Ratatosk *p)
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
            q->sequenceDone = 1;
            return;
        }
        Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
    }
    p->base.actionTimer++;
}
