#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_DispatchScriptPhase(struct VanargandPairAttack *boss);
static void *sVanargandSharedModeHandlers[] = {
    VanargandAction_DispatchScriptPhase,
};
s32 Callback_InvokeActor(void *, void *);

void VanargandAction_RunScripted(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSharedModeHandlers[boss->actionIndex]);
}
