#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern const u32 gVanargandSecondaryModeHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSecondaryModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, gVanargandSecondaryModeHandlers[boss->actionIndex]);
}
