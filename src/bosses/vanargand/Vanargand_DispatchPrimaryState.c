#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern const u32 gVanargandPrimaryStateHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_DispatchPrimaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, gVanargandPrimaryStateHandlers[boss->actionPhase]);
}
