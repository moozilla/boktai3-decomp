#include "monsters/sword/sword_task.h"

s32 Div(s32, s32);
void IvyChild_UpdateAfterBob(struct SwordComponent *);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *component)
{
    struct ContactPosition correction;
    correction.x = component->motion.target->x - component->motion.targetSnapshot.x;
    correction.y = component->motion.target->y - component->motion.targetSnapshot.y;
    correction.z = component->motion.target->z - component->motion.targetSnapshot.z;
    component->sprite.attribute += component->motion.rotationStep;
    component->sprite.position.x = correction.x + component->motion.origin.x +
                                   Div(component->motion.delta.x * component->motion.timer, 100);
    component->sprite.position.y = correction.y + component->motion.origin.y +
                                   Div(component->motion.delta.y * component->motion.timer, 100);
    component->sprite.position.z = correction.z + component->motion.origin.z +
                                   Div(component->motion.delta.z * component->motion.timer, 100);
    component->motion.timer++;
    if (component->motion.timer > 100) {
        component->motion.turnSteps = 1;
        component->sprite.attribute = 128;
        SwordComponent_SetAction(component, 1, 1);
        component->motion.update = IvyChild_UpdateAfterBob;
    }
}
