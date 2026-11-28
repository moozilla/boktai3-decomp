#include "monsters/sword/sword_task.h"
#include "global.h"
#include "player/player.h"
void Sword_UpdateDamage(struct SwordTask *);
void Ivy_DispatchState(void *);
void Sword_UpdateComponents(struct SwordTask *);
s32 Sword_UpdateTask(struct SwordTask *sword)
{
    if (sword->target->kind & 4)
        return 1;
    Sword_UpdateDamage(sword);
    if (sword->health <= 0 || (sword->attack.flags & 4)) {
        struct SwordTaskStatus *status = &sword->status;
        u32 mask = 1;

        status->flags |= mask;
    } else {
        struct SwordTaskStatus *status = &sword->status;
        u32 mask = ~1;

        status->flags &= mask;
    }
    Ivy_DispatchState(sword);
    Sword_UpdateComponents(sword);
    sword->ticks++;
    return 0;
}
