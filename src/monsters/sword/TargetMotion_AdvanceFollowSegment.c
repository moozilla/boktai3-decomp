#include "monsters/sword/sword_task.h"
#include "monsters/sword/sword_wave_component.h"

struct TargetMotionCorrection {
    u32 x : 16;
    s32 y : 16;
    u32 z : 16;
    u32 pad : 16;
};
s32 Div(s32, s32);
void IvyChild_UpdateAfterBob(struct SwordComponent *);
void TargetMotion_AdvanceFollowSegment(struct SwordComponent *p)
{
    struct TargetMotionCorrection correction;
    correction.x = p->target->x - p->targetSnapshot.x;
    correction.y = p->target->y - p->targetSnapshot.y;
    correction.z = p->target->z - p->targetSnapshot.z;
    p->sprite.attribute += p->rotationStep;
    p->sprite.position.x = correction.x + p->origin.x + Div(p->delta.x * p->timer, 100);
    p->sprite.position.y = correction.y + p->origin.y + Div(p->delta.y * p->timer, 100);
    p->sprite.position.z = correction.z + p->origin.z + Div(p->delta.z * p->timer, 100);
    p->timer++;
    if (p->timer > 100) {
        p->turnSteps = 1;
        p->sprite.attribute = 128;
        SwordWaveComponent_SetAction(p, 1, 1);
        p->update = IvyChild_UpdateAfterBob;
    }
}
