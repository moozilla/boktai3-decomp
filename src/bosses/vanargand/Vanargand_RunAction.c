#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_RunFight(struct VanargandPairAttack *boss);
void VanargandAction_RunReaction(struct VanargandPairAttack *boss);
void VanargandAction_RunScripted(struct VanargandPairAttack *boss);
static void *sVanargandActionModes[] = {
    VanargandAction_RunFight,
    VanargandAction_RunReaction,
    VanargandAction_RunScripted,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_RunAction(struct VanargandPairAttack *boss)
{
    boss->base.stepFlags = 0;
    Callback_InvokeActor(boss, sVanargandActionModes[boss->base.actionMode]);
}
