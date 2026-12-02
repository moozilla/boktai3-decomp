#include "monsters/sword/sword_task.h"

s32 Div(s32, s32);
void IvyChild_UpdateAfterBob(struct SwordComponent *);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *component)
{
    struct ContactPosition correction;
    correction.x = component->target->x - component->targetSnapshot.x;
    correction.y = component->target->y - component->targetSnapshot.y;
    correction.z = component->target->z - component->targetSnapshot.z;
    component->sprite.attribute += component->rotationStep;
    component->sprite.position.x =
        correction.x + component->origin.x + Div(component->delta.x * component->timer, 100);
    component->sprite.position.y =
        correction.y + component->origin.y + Div(component->delta.y * component->timer, 100);
    component->sprite.position.z =
        correction.z + component->origin.z + Div(component->delta.z * component->timer, 100);
    component->timer++;
    if (component->timer > 100) {
        component->turnSteps = 1;
        component->sprite.attribute = 128;
        SwordComponent_SetAction(component, 1, 1);
        component->update = IvyChild_UpdateAfterBob;
    }
}
