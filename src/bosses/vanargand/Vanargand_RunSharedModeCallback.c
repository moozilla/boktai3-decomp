#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static u32 sVanargandSharedModeHandlers[] = {0x81A780D};
void Callback_InvokeActor(void *, u32);

void Vanargand_RunSharedModeCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSharedModeHandlers[boss->actionIndex]);
}
