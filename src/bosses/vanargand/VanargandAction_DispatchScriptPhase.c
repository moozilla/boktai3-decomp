#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandScript_Idle(struct VanargandPairAttack *panel);
void VanargandScript_PoseA(struct VanargandPairAttack *p);
void VanargandScript_PoseB(struct VanargandPairAttack *p);
void VanargandScript_Regrow(struct VanargandPairAttack *boss);
void VanargandScript_Rise(struct VanargandPairAttack *p);
void VanargandScript_Descend(struct VanargandPairAttack *p);
void VanargandScript_Roar(struct VanargandPairAttack *p);
void VanargandScript_Beam(struct VanargandPairAttack *panel);
void VanargandScript_RunStageEvent(struct VanargandPairAttack *boss);
void VanargandScript_PoseC(struct VanargandPairAttack *panel);
void VanargandScript_PartReveal(struct VanargandPairAttack *panel);
static void *sVanargandPrimaryStateHandlers[] = {
    VanargandScript_Idle,
    VanargandScript_PoseA,
    VanargandScript_PoseB,
    VanargandScript_Regrow,
    VanargandScript_Rise,
    VanargandScript_Descend,
    VanargandScript_Roar,
    VanargandScript_Beam,
    VanargandScript_RunStageEvent,
    VanargandScript_PoseC,
    VanargandScript_PartReveal,
};
s32 Callback_InvokeActor(void *, void *);

void VanargandAction_DispatchScriptPhase(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandPrimaryStateHandlers[boss->actionPhase]);
}
