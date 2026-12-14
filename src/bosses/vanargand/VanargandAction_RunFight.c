#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_DispatchFightPhase(struct VanargandPairAttack *boss);
static void *sVanargandInterruptibleModeHandlers[] = {
    VanargandAction_DispatchFightPhase,
};
s32 Callback_InvokeActor(void *, void *);
s32 VanargandAction_CheckInterrupts(struct VanargandPairAttack *);

void VanargandAction_RunFight(struct VanargandPairAttack *boss)
{
    if (VanargandAction_CheckInterrupts(boss) == 0)
        Callback_InvokeActor(boss, sVanargandInterruptibleModeHandlers[boss->actionIndex]);
}
