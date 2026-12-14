#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Stagger(void *object);
void VanargandAction_StaggerExposed(void *object);
void VanargandAction_Recover(struct VanargandPairAttack *p);
void VanargandAction_PartLeap(struct VanargandPairAttack *p);
void VanargandAction_Flinch(struct VanargandPairAttack *panel);
void VanargandAction_Knockback(struct VanargandPairAttack *p);
void VanargandAction_Defeat(struct VanargandPairAttack *p);
static void *sVanargandSecondaryPhaseHandlers[] = {
    VanargandAction_Stagger,
    VanargandAction_StaggerExposed,
    VanargandAction_Recover,
    VanargandAction_PartLeap,
    VanargandAction_Flinch,
    VanargandAction_Knockback,
    VanargandAction_Defeat,
};
s32 Callback_InvokeActor(void *, void *);

void VanargandAction_DispatchReactionPhase(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryPhaseHandlers[boss->actionPhase]);
}
