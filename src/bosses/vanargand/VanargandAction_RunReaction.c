#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_DispatchReactionPhase(struct VanargandPairAttack *boss);
static void *sVanargandReactionActions[] = {
    VanargandAction_DispatchReactionPhase,
    NULL,
};
s32 Callback_InvokeActor(void *, void *);

void VanargandAction_RunReaction(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandReactionActions[boss->base.actionIndex]);
}
