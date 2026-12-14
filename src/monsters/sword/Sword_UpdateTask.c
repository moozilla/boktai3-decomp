#include "monsters/sword/sword_task.h"
#include "global.h"
#include "player/player.h"
void Sword_UpdateDamage(struct SwordTask *);
void Sword_UpdateComponents(struct SwordTask *);
s32 Sword_UpdateTask(struct SwordTask *sword)
{
    if (sword->target->kind & 4)
        return 1;
    Sword_UpdateDamage(sword);
    if (sword->health <= 0 || (sword->attack.flags & CONTACT_COLLIDER_DISABLED))
        MotionTarget_SetFlag(&sword->motionTarget, MOTION_TARGET_UNAVAILABLE);
    else
        MotionTarget_ClearFlag(&sword->motionTarget, MOTION_TARGET_UNAVAILABLE);
    Sword_DispatchState(sword);
    Sword_UpdateComponents(sword);
    sword->ticks++;
    return 0;
}
