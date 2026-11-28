#include "global.h"
#include "monsters/sword/sword_task.h"
s32 Div(s32, s32);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *);
void Sword_UpdateSpinningLunge(struct SwordComponent *p)
{
    p->sprite.attribute += p->rotationStep;
    p->sprite.position.x = p->origin.x + Div(p->delta.x * p->timer, 100);
    p->sprite.position.y = p->origin.y + Div(p->delta.y * p->timer, 100);
    p->sprite.position.z = p->origin.z + Div(p->delta.z * p->timer, 100);
    p->timer++;
    if (p->timer > 100) {
        p->lungeUpdate = TargetMotion_AdvanceFollowSegment;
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
    }
}
