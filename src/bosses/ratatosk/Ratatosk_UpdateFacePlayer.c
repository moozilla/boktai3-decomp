#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void Ratatosk_UpdateFacePlayer(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    Ratatosk_SetFacing(p, p->requestedAngle);
    if (Ratatosk_ConsumeActionEntry(p) == 1) {
        if (q->scaleMode == 0)
            p->actionAnimation = RATATOSK_MOVE_IDLE;
        else
            Ratatosk_SetAnimation(p, RATATOSK_MOVE_IDLE_EIGHT_WAY);
    }
    if (p->actionFinished)
        q->sequenceDone = 1;
    p->actionTimer++;
}
