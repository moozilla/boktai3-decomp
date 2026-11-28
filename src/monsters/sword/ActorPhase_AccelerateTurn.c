#include "monsters/sword/sword_task.h"
#include "global.h"
void Sword_UpdateThrustDelay(struct SwordComponent *);
void ActorPhase_AccelerateTurn(struct SwordComponent *p)
{
    struct SwordTask *parent = p->parent;
    s32 i;
    for (i = 0; i < p->turnSteps; i++) {
        p->sprite.attribute += (u8)p->orbitDirection;
        if (p->sprite.attribute == p->targetAngle) {
            p->timer = 30;
            p->thrustUpdate = Sword_UpdateThrustDelay;
            return;
        }
    }
    if (!(parent->ticks & 7)) {
        if (++p->turnSteps > 6)
            p->turnSteps = 7;
    }
}
