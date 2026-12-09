#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_DispatchPrimaryState(struct VanargandPairAttack *boss);
static void *sVanargandSharedModeHandlers[] = {
    Vanargand_DispatchPrimaryState,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_RunSharedModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSharedModeHandlers[boss->actionIndex]);
}
