#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern u32 gVanargandModeHandlers[];
void Callback_InvokeActor(void *, u32);

void Vanargand_RunModeCallback(struct VanargandPairAttack *boss)
{
    boss->modeInterrupted = 0;
    Callback_InvokeActor(boss, gVanargandModeHandlers[boss->actionMode]);
}
