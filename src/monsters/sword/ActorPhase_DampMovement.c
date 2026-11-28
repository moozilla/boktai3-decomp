#include "monsters/sword/sword_task.h"
#include "global.h"
void Sword_UpdateThrustRetraction(struct SwordComponent *);
static inline s32 HalveTowardZero(s32 value)
{
    if (value >= 0)
        return value >> 1;
    return -(-value >> 1);
}
void ActorPhase_DampMovement(struct SwordComponent *p)
{
    struct SwordTask *parent = p->parent;
    p->sprite.attribute += 20;
    p->sprite.position.x += p->velocityX;
    p->sprite.position.z += p->velocityZ;
    if (!(parent->ticks & 7)) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->body.contactFlags = 16;
            p->attack.contactFlags = 16;
            p->destination.x = p->sprite.position.x;
            p->destination.y = p->sprite.position.y;
            p->destination.z = p->sprite.position.z;
            p->delta.x = p->destination.x - p->origin.x;
            p->delta.y = p->destination.y - p->origin.y;
            p->delta.z = p->destination.z - p->origin.z;
            p->thrustUpdate = Sword_UpdateThrustRetraction;
        }
        p->velocityX = HalveTowardZero(p->velocityX);
        p->velocityZ = HalveTowardZero(p->velocityZ);
    }
}
