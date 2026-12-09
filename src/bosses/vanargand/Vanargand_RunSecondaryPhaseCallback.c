#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandSecondaryPhaseHandlers[] = {0x81A8889, 0x81A8939, 0x81A8A0D, 0x81A8A75,
                                                 0x81A8AE5, 0x81A8B29, 0x81A8BA5};
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSecondaryPhaseCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryPhaseHandlers[boss->actionPhase]);
}
