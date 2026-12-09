#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_RunSecondaryPhaseCallback(struct VanargandPairAttack *boss);
static void *sVanargandSecondaryModeHandlers[] = {
    Vanargand_RunSecondaryPhaseCallback,
    NULL,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_RunSecondaryModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryModeHandlers[boss->actionIndex]);
}
