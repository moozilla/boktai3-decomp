#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern const u32 gVanargandSecondaryStateHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_DispatchSecondaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, gVanargandSecondaryStateHandlers[boss->actionPhase]);
}
