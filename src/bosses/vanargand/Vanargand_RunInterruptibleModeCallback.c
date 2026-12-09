#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandInterruptibleModeHandlers[] = {0x81A8C01};
void Callback_InvokeActor(void *, u32);
s32 VanargandPair_RequestPairReaction(struct VanargandPairAttack *);

void Vanargand_RunInterruptibleModeCallback(struct VanargandPairAttack *boss)
{
    if (VanargandPair_RequestPairReaction(boss) == 0)
        Callback_InvokeActor(boss, sVanargandInterruptibleModeHandlers[boss->actionIndex]);
}
