#include "monsters/sword/sword_task.h"
#include "global.h"
void Sword_UpdateThrustDelay(struct SwordComponent *);
void ActorPhase_AccelerateTurn(struct SwordComponent *p)
{
    struct SwordTask *parent = p->motion.parent;
    s32 i;
    for (i = 0; i < p->motion.turnSteps; i++) {
        p->sprite.attribute += (u8)p->motion.orbitDirection;
        if (p->sprite.attribute == p->motion.targetAngle) {
            p->motion.timer = 30;
            p->motion.thrustUpdate = Sword_UpdateThrustDelay;
            return;
        }
    }
    if (!(parent->ticks & 7)) {
        if (++p->motion.turnSteps > 6)
            p->motion.turnSteps = 7;
    }
}
