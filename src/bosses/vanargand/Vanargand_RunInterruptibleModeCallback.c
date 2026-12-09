#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_DispatchSecondaryState(struct VanargandPairAttack *boss);
static void *sVanargandInterruptibleModeHandlers[] = {
    Vanargand_DispatchSecondaryState,
};
s32 Callback_InvokeActor(void *, void *);
s32 VanargandPair_RequestPairReaction(struct VanargandPairAttack *);

void Vanargand_RunInterruptibleModeCallback(struct VanargandPairAttack *boss)
{
    if (VanargandPair_RequestPairReaction(boss) == 0)
        Callback_InvokeActor(boss, sVanargandInterruptibleModeHandlers[boss->actionIndex]);
}
