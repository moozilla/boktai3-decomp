#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandModeHandlers[] = {0x81A8C39, 0x81A8C65, 0x81A8C81};
void Callback_InvokeActor(void *, u32);

void Vanargand_RunModeCallback(struct VanargandPairAttack *boss)
{
    boss->modeInterrupted = 0;
    Callback_InvokeActor(boss, sVanargandModeHandlers[boss->actionMode]);
}
