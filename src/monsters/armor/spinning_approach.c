#include "monsters/armor/spinning_approach.h"

void SpinningApproach_InitMotion(struct ArmorLaunchPart *motion)
{
    struct ArmorLaunchGroup *owner = motion->parent;
    motion->direction = Math_Atan2(gGameState->positionX - motion->position.x,
                                   gGameState->positionZ - motion->position.z);
    motion->spinStep = 0;
    motion->update = SpinningApproach_UpdateSpinRamp;
    motion->scratch.x = 0;
    motion->scratch.y = 0;
    motion->scratch.z = 0;
    motion->offset.x = owner->position.x - motion->position.x;
    motion->offset.y = owner->position.y - motion->position.y;
    motion->offset.z = owner->position.z - motion->position.z;
    motion->start.x = motion->position.x;
    motion->start.y = motion->position.y;
    motion->start.z = motion->position.z;
    motion->target.x =
        motion->position.x + Div(800 * gSineTable[(motion->direction + 64) & 255], 4096);
    motion->target.y = (u16)gGameState->positionY + 220;
    motion->target.z = motion->position.z + Div(800 * gSineTable[motion->direction], 4096);
    motion->delta.x = motion->target.x - motion->start.x;
    motion->delta.y = motion->target.y - motion->start.y;
    motion->delta.z = motion->target.z - motion->start.z;
    motion->timer = 0;
}

static inline s32 SpinningApproach_Absolute(s32 x)
{
    if (x < 0)
        x = -x;
    return x;
}

void SpinningApproach_UpdateSpinRamp(struct ArmorLaunchPart *motion)
{
    if ((motion->parent->tick & 3) == 0) {
        motion->spinStep--;
        if (SpinningApproach_Absolute(motion->spinStep) > 15)
            motion->spinStep = -15;
    }
    motion->rotation += motion->spinStep;
    motion->timer--;
    if (motion->timer < 0) {
        motion->timer = 0;
        if (SpinningApproach_Absolute(motion->spinStep) == 15)
            motion->update = SpinningApproach_UpdateApproach;
    }
}

void SpinningApproach_UpdateApproach(struct ArmorLaunchPart *motion)
{
    struct ArmorLaunchGroup *owner = motion->parent;
    motion->rotation += motion->spinStep;
    motion->position.x = motion->start.x + Div(motion->delta.x * motion->timer, 100);
    motion->position.y = motion->start.y + Div(motion->delta.y * motion->timer, 100);
    motion->position.z = motion->start.z + Div(motion->delta.z * motion->timer, 100);
    motion->timer++;
    if (motion->timer > 100) {
        motion->update = SpinningApproach_UpdateOwnerRelativeSegment;
        motion->timer = 0;
        motion->scratch.x = owner->position.x - motion->offset.x - motion->start.x;
        motion->scratch.y = owner->position.y - motion->offset.y - motion->start.y;
        motion->scratch.z = owner->position.z - motion->offset.z - motion->start.z;
        motion->target.x = motion->start.x + motion->scratch.x;
        motion->target.y = motion->start.y + motion->scratch.y;
        motion->target.z = motion->start.z + motion->scratch.z;
        motion->start.x = motion->position.x;
        motion->start.y = motion->position.y;
        motion->start.z = motion->position.z;
        motion->delta.x = motion->target.x - motion->start.x;
        motion->delta.y = motion->target.y - motion->start.y;
        motion->delta.z = motion->target.z - motion->start.z;
        motion->scratch.x = owner->position.x;
        motion->scratch.y = owner->position.y;
        motion->scratch.z = owner->position.z;
    }
}

void SpinningApproach_UpdateOwnerRelativeSegment(struct ArmorLaunchPart *motion)
{
    struct Motion0818Displacement displacement;
    struct ArmorLaunchGroup *owner = motion->parent;
    displacement.x = owner->position.x - motion->scratch.x;
    displacement.y = owner->position.y - motion->scratch.y;
    displacement.z = owner->position.z - motion->scratch.z;
    motion->rotation += motion->spinStep;
    motion->position.x =
        displacement.x + motion->start.x + Div(motion->delta.x * motion->timer, 100);
    motion->position.y =
        displacement.y + motion->start.y + Div(motion->delta.y * motion->timer, 100);
    motion->position.z =
        displacement.z + motion->start.z + Div(motion->delta.z * motion->timer, 100);
    motion->timer++;
    if (motion->timer > 100) {
        u8 finished;
        finished = motion->done = 1;
        motion->rotation = 128;
        motion->active = finished;
        motion->action = finished;
        motion->flags |= finished;
    }
}
