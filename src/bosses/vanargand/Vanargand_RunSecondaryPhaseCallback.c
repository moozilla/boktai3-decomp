#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern const u32 gVanargandSecondaryPhaseHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSecondaryPhaseCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, gVanargandSecondaryPhaseHandlers[boss->actionPhase]);
}
