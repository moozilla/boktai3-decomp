#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern const u32 gVanargandSharedModeHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSharedModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, gVanargandSharedModeHandlers[boss->actionIndex]);
}
