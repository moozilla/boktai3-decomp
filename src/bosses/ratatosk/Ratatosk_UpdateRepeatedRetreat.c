#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
struct ContactPosition *Player_GetEffectivePosition(u32);
struct ContactPosition *Ratatosk_FindPointFarthestFromPosition(void *, void *);
struct ContactPosition *Ratatosk_GetRandomMovementPoint(void *);
// confidence=low: repeats a retreat animation before returning to a random movement point.
void Ratatosk_UpdateRepeatedRetreat(struct Ratatosk *p)
{
    struct Ratatosk *actor = p;
    if (Ratatosk_ConsumeActionEntry(actor)) {
        Ratatosk_SetAnimation(actor, RATATOSK_MOVE_CHAKRAM);
        p->sequence = 0;
        p->waitTimer = 0;
    }
    switch (p->sequence) {
        case 0:
            if (actor->base.actionFinished) {
                if (++p->waitTimer > 1) {
                    struct ContactPosition candidate, best;
                    s32 maximum = 0;
                    s16 i;
                    for (i = -1; i <= 1; i += 2) {
                        s32 dx, dz, distance;
                        struct ContactPosition *v = &candidate;
                        struct ContactPosition *self = &p->animation.position;
                        *v = *Player_GetEffectivePosition(0);
                        v->x += i * 512;
                        dx = v->x - self->x;
                        dz = v->z - self->z;
                        distance = dx * dx + dz * dz;
                        if (distance >= maximum) {
                            maximum = distance;
                            best = candidate;
                        }
                    }
                    for (i = -1; i <= 1; i += 2) {
                        s32 dx, dz, distance;
                        struct ContactPosition *v = &candidate;
                        struct ContactPosition *self = &p->animation.position;
                        *v = *Player_GetEffectivePosition(0);
                        v->z += i * 512;
                        dx = v->x - self->x;
                        dz = v->z - self->z;
                        distance = dx * dx + dz * dz;
                        if (distance >= maximum) {
                            maximum = distance;
                            best = candidate;
                        }
                    }
                    p->destination = best;
                    p->duration = 16;
                    actor->base.actionAnimation = RATATOSK_MOVE_DASH;
                    p->sequence = 1;
                } else
                    Ratatosk_SetAnimation(actor, RATATOSK_MOVE_CHAKRAM);
            }
            break;
        case 1:
            if (actor->base.actionFinished) {
                p->interval = 20;
                Ratatosk_SetAnimation(actor, RATATOSK_MOVE_IDLE);
                p->sequence = 2;
            }
            break;
        case 2:
            if (actor->base.actionFinished) {
                Ratatosk_SetAnimation(actor, RATATOSK_MOVE_WHIP);
                p->sequence = 3;
            }
            break;
        case 3:
            if (actor->base.actionFinished) {
                p->interval = 120;
                Ratatosk_SetAnimation(actor, RATATOSK_MOVE_IDLE);
                p->sequence = 4;
            }
            break;
        case 4:
            if (actor->base.actionFinished) {
                struct ContactPosition *point = Ratatosk_GetRandomMovementPoint(p);
                if (point) {
                    p->destination = *point;
                    p->duration = 64;
                }
                Ratatosk_SetAnimation(actor, RATATOSK_MOVE_DASH);
                p->sequence = 5;
            }
            break;
        case 5:
            if (actor->base.actionFinished)
                p->sequenceDone = 1;
            break;
    }
    actor->base.actionTimer++;
}
