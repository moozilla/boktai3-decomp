#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandSecondaryModeHandlers[] = {0x81A8C1D, 0};
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSecondaryModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryModeHandlers[boss->actionIndex]);
}
