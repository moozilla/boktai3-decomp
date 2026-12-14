#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
// Tentative family name: actor animation/state handlers; specific actor identity unknown.
void Ratatosk_GetPlayerOffsetFarthestFromSelf(struct Ratatosk *, struct ContactPosition *);
void Ratatosk_UpdateChakramAttack(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
        Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
        p->sequence = 0;
        p->repeat = 0;
        p->waitTimer = 0;
    }
    switch (p->sequence) {
        case 0:
            if (q->base.actionFinished) {
                p->sequence = 1;
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_CHAKRAM);
                Sound_PlaySong(0x55d);
            }
            break;
        case 1:
            if (q->base.actionFinished) {
                if (++p->waitTimer > 2) {
                    p->sequence++;
                    q->base.actionAnimation = RATATOSK_MOVE_IDLE;
                } else
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_CHAKRAM);
            }
            break;
        case 2:
            p->sequenceDone = 1;
            p->repeat++;
            break;
    }
}
