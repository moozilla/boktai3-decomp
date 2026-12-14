#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Script_Call(u32, void *);

void VanargandScript_RunStageEvent(struct VanargandPairAttack *boss)
{
    struct VanargandPairAttack *self = boss;

    if (Vanargand_ConsumeActionEntry(self)) {
        u8 animation = 30;

        self->base.actionAnimation = animation;
    }
    if (self->base.actionFinished) {
        Script_Call(boss->phaseScripts[boss->stage], 0);
        if (boss->stage <= 2)
            boss->stage++;
    }
}
