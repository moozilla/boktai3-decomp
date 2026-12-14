#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void Ratatosk_UpdateFacePlayer(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    Ratatosk_SetFacing(p, p->base.playerBearings[0]);
    if (Ratatosk_ConsumeActionEntry(p) == 1) {
        if (q->scaleMode == 0)
            p->base.actionAnimation = RATATOSK_MOVE_IDLE;
        else
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_IDLE_EIGHT_WAY);
    }
    if (p->base.actionFinished)
        q->sequenceDone = 1;
    p->base.actionTimer++;
}
