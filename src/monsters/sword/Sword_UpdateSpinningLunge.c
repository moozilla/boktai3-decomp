#include "global.h"
#include "monsters/sword/sword_task.h"
s32 Div(s32, s32);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *);
void Sword_UpdateSpinningLunge(struct SwordComponent *p)
{
    p->sprite.attribute += p->motion.rotationStep;
    p->sprite.position.x = p->motion.origin.x + Div(p->motion.delta.x * p->motion.timer, 100);
    p->sprite.position.y = p->motion.origin.y + Div(p->motion.delta.y * p->motion.timer, 100);
    p->sprite.position.z = p->motion.origin.z + Div(p->motion.delta.z * p->motion.timer, 100);
    p->motion.timer++;
    if (p->motion.timer > 100) {
        p->motion.lungeUpdate = TargetMotion_AdvanceFollowSegment;
        p->motion.timer = 0;
        p->motion.targetSnapshot.x =
            p->motion.target->x - p->motion.homeOffset.x - p->motion.origin.x;
        p->motion.targetSnapshot.y =
            p->motion.target->y - p->motion.homeOffset.y - p->motion.origin.y;
        p->motion.targetSnapshot.z =
            p->motion.target->z - p->motion.homeOffset.z - p->motion.origin.z;
        p->motion.destination.x = p->motion.origin.x + p->motion.targetSnapshot.x;
        p->motion.destination.y = p->motion.origin.y + p->motion.targetSnapshot.y;
        p->motion.destination.z = p->motion.origin.z + p->motion.targetSnapshot.z;
        p->motion.origin.x = p->sprite.position.x;
        p->motion.origin.y = p->sprite.position.y;
        p->motion.origin.z = p->sprite.position.z;
        p->motion.delta.x = p->motion.destination.x - p->motion.origin.x;
        p->motion.delta.y = p->motion.destination.y - p->motion.origin.y;
        p->motion.delta.z = p->motion.destination.z - p->motion.origin.z;
        p->motion.targetSnapshot.x = p->motion.target->x;
        p->motion.targetSnapshot.y = p->motion.target->y;
        p->motion.targetSnapshot.z = p->motion.target->z;
    }
}
