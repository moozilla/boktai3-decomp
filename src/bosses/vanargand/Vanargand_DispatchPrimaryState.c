#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_UpdateIdleTransition(struct VanargandPairAttack *panel);
void Vanargand_UpdateMode26(struct VanargandPairAttack *p);
void Vanargand_UpdateMode27(struct VanargandPairAttack *p);
void Vanargand_UpdateMode2(struct VanargandPairAttack *boss);
void Vanargand_UpdateMode16(struct VanargandPairAttack *p);
void Vanargand_UpdateMode13(struct VanargandPairAttack *p);
void Vanargand_UpdateMode28(struct VanargandPairAttack *p);
void VanargandPair_UpdateTimedExit(struct VanargandPairAttack *panel);
void VanargandPair_RunSelectionScript(struct VanargandPairAttack *boss);
void Vanargand_BeginExitTransition(struct VanargandPairAttack *panel);
void Vanargand_UpdateActiveExitTransition(struct VanargandPairAttack *panel);
static void *sVanargandPrimaryStateHandlers[] = {
    Vanargand_UpdateIdleTransition,
    Vanargand_UpdateMode26,
    Vanargand_UpdateMode27,
    Vanargand_UpdateMode2,
    Vanargand_UpdateMode16,
    Vanargand_UpdateMode13,
    Vanargand_UpdateMode28,
    VanargandPair_UpdateTimedExit,
    VanargandPair_RunSelectionScript,
    Vanargand_BeginExitTransition,
    Vanargand_UpdateActiveExitTransition,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_DispatchPrimaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandPrimaryStateHandlers[boss->actionPhase]);
}
