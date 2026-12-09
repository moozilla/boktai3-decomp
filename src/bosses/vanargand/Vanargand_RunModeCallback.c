#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_RunInterruptibleModeCallback(struct VanargandPairAttack *boss);
void Vanargand_RunSecondaryModeCallback(struct VanargandPairAttack *boss);
void Vanargand_RunSharedModeCallback(struct VanargandPairAttack *boss);
static void *sVanargandModeHandlers[] = {
    Vanargand_RunInterruptibleModeCallback,
    Vanargand_RunSecondaryModeCallback,
    Vanargand_RunSharedModeCallback,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_RunModeCallback(struct VanargandPairAttack *boss)
{
    boss->modeInterrupted = 0;
    Callback_InvokeActor(boss, sVanargandModeHandlers[boss->actionMode]);
}
