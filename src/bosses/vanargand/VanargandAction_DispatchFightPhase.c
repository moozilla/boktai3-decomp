#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_IdleWait(void *object);
void VanargandAction_RegrowHalves(struct VanargandPairAttack *p);
void VanargandAction_ChargeBeam(void *object);
void VanargandAction_Volley(struct VanargandPairAttack *p);
void VanargandAction_SideStrike(struct VanargandPairAttack *p);
void VanargandAction_AlternateSlam(struct VanargandPairAttack *p);
void VanargandAction_Combo(struct VanargandPairAttack *p);
void VanargandAction_Pincer(struct VanargandPairAttack *p);
void VanargandAction_RepeatedPincer(void *object);
void VanargandAction_Shockwave(struct VanargandPairAttack *p);
void VanargandAction_Grab(void *object);
void VanargandAction_Descend(struct VanargandPairAttack *p);
void VanargandAction_ReturnThenVolley(struct VanargandPairAttack *panel);
void VanargandAction_Reposition(struct VanargandPairAttack *p);
void VanargandAction_Rise(struct VanargandPairAttack *object);
void VanargandAction_LongHold(struct VanargandPairAttack *p);
void VanargandAction_Drain(struct VanargandPairAttack *p);
void VanargandAction_Release(struct VanargandPairAttack *p);
void VanargandAction_Dash(void *object);
static void *sVanargandSecondaryStateHandlers[] = {
    VanargandAction_IdleWait,
    VanargandAction_RegrowHalves,
    VanargandAction_ChargeBeam,
    VanargandAction_Volley,
    VanargandAction_SideStrike,
    VanargandAction_AlternateSlam,
    VanargandAction_Combo,
    VanargandAction_Pincer,
    VanargandAction_RepeatedPincer,
    VanargandAction_Shockwave,
    VanargandAction_Grab,
    VanargandAction_Descend,
    VanargandAction_ReturnThenVolley,
    VanargandAction_Reposition,
    VanargandAction_Rise,
    VanargandAction_LongHold,
    VanargandAction_Drain,
    VanargandAction_Release,
    VanargandAction_Dash,
};
s32 Callback_InvokeActor(void *, void *);

void VanargandAction_DispatchFightPhase(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryStateHandlers[boss->actionPhase]);
}
