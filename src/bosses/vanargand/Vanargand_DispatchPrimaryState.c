#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandPrimaryStateHandlers[] = {0x81A7761, 0x81A7455, 0x81A74A5, 0x81A74F5,
                                               0x81A75C5, 0x81A7615, 0x81A7575, 0x81A770D,
                                               0x81A7665, 0x81A76C9, 0x81A77B1};
void Callback_InvokeActor(void *, u32);

void Vanargand_DispatchPrimaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandPrimaryStateHandlers[boss->actionPhase]);
}
