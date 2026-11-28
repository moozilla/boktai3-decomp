#include "global.h"
#include "monsters/sword/sword_task.h"

s32 Mod(s32, s32);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *);
void Sword_DampTargetReturn(struct SwordComponent *p)
{
    s32 value, half;
    p->sprite.attribute += 20;
    p->sprite.position.x += p->velocityX;
    p->sprite.position.z += p->velocityZ;
    if (Mod(++p->field126, 5) == 0) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->body.contactFlags = 16;
            p->attack.contactFlags = 16;
            p->timer = 0;
            p->targetSnapshot.x = p->target->x - p->homeOffset.x - p->origin.x;
            p->targetSnapshot.y = p->target->y - p->homeOffset.y - p->origin.y;
            p->targetSnapshot.z = p->target->z - p->homeOffset.z - p->origin.z;
            p->destination.x = p->origin.x + p->targetSnapshot.x;
            p->destination.y = p->origin.y + p->targetSnapshot.y;
            p->destination.z = p->origin.z + p->targetSnapshot.z;
            p->origin.x = p->sprite.position.x;
            p->origin.y = p->sprite.position.y;
            p->origin.z = p->sprite.position.z;
            p->delta.x = p->destination.x - p->origin.x;
            p->delta.y = p->destination.y - p->origin.y;
            p->delta.z = p->destination.z - p->origin.z;
            p->targetSnapshot.x = p->target->x;
            p->targetSnapshot.y = p->target->y;
            p->targetSnapshot.z = p->target->z;
            p->orbitDirection = -p->orbitDirection;
            p->rotationStep = -15;
            p->lungeUpdate = TargetMotion_AdvanceFollowSegment;
        }
        value = p->velocityX;
        if (value >= 0)
            half = value >> 1;
        else
            half = -(-value >> 1);
        p->velocityX = half;
        value = p->velocityZ;
        if (value >= 0)
            half = value >> 1;
        else
            half = -(-value >> 1);
        p->velocityZ = half;
    }
}
