#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "engine/input.h"
#include "engine/ram.h"
#include "link/wireless/random.h"
// Tentative family name: actor animation/state handlers; specific actor identity unknown.
s32 Mod(s32, s32);
u32 HomingProjectile_GetActiveCount(void);
void Ratatosk_UpdateHomingRingAttack(struct Ratatosk *p)
{
    struct Ratatosk *q = p;
    s32 *sequence;
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(q, RATATOSK_MOVE_SUMMON_LASH);
        p->sequence = 0;
    }
    sequence = &p->sequence;
    switch (*sequence) {
        case 0:
            if (q->base.actionFinished) {
                if (p->healthPhase > 0) {
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_CHAKRAM);
                    p->sequence = 1;
                } else {
                    *sequence = 2;
                    Ratatosk_SetAnimation(q, RATATOSK_MOVE_RAISE_RING_FLASH);
                }
            }
            break;
        case 1:
            if (q->base.actionFinished) {
                *sequence = 2;
                Ratatosk_SetAnimation(q, RATATOSK_MOVE_RAISE_RING_FLASH);
            }
            break;
        case 2:
            if (q->base.actionFinished) {
                p->duration = 128;
                p->destination = *(Mod(RANDOM_NEXT(), 9) + p->points);
            }
            if (HomingProjectile_GetActiveCount() == 0)
                p->sequenceDone = 1;
            break;
    }
}
