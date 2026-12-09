#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

static const u32 sVanargandSecondaryStateHandlers[] = {
    0x81A8045, 0x81A7FC1, 0x81A84B1, 0x81A8101, 0x81A815D, 0x81A81B9, 0x81A8215,
    0x81A82C5, 0x81A8321, 0x81A8379, 0x81A8409, 0x81A8719, 0x81A809D, 0x81A8821,
    0x81A8775, 0x81A87D1, 0x81A85AD, 0x81A8551, 0x81A8639};
void Callback_InvokeActor(void *, u32);

void Vanargand_DispatchSecondaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryStateHandlers[boss->actionPhase]);
}
