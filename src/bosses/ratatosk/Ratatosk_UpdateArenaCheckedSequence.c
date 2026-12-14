#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

s32 SunOrb_GetManagerStatus(void);
void Ratatosk_GetPlayerOffsetFarthestFromSelf(struct Ratatosk *, struct ContactPosition *);
u32 Ratatosk_IsPositionOutsideArena(struct ContactPosition *);

void Ratatosk_UpdateArenaCheckedSequence(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    if (Ratatosk_ConsumeActionEntry(q)) {
        if (SunOrb_GetManagerStatus() == 0) {
            Ratatosk_GetPlayerOffsetFarthestFromSelf(p, &p->destination);
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_DASH);
            p->sequence = 0;
            p->repeat = 0;
            p->waitTimer = 0;
            p->timer = 0;
        } else {
            Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_RAISE);
            p->sequence = 2;
        }
    }
    switch (p->sequence) {
        case 0:
            if (q->base.actionFinished) {
                if (Ratatosk_IsPositionOutsideArena(&q->base.body.position)) {
                    Ratatosk_EnterPhase(q, RATATOSK_ATTACK_REPEATED_RETREAT);
                } else {
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_SUMMON);
                    p->sequence = 1;
                }
            }
            break;
        case 1:
            if (q->base.actionFinished) {
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUN_ORB_RAISE);
                p->sequence = 2;
            }
            break;
        case 2:
            if (q->base.actionFinished)
                p->sequenceDone = 1;
            p->repeat++;
            break;
    }
    p->timer++;
}
