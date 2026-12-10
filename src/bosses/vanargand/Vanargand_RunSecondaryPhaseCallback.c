#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_UpdateTimedAlternateTransition(void *object);
void Vanargand_UpdateQueuedActionTransition(void *object);
void Vanargand_UpdateMode23Transition(struct VanargandPairAttack *p);
void Vanargand_UpdateMode20(struct VanargandPairAttack *p);
void Vanargand_UpdateMode24Transition(struct VanargandPairAttack *panel);
void Vanargand_UpdateMode25Transition(struct VanargandPairAttack *p);
void Vanargand_BeginDefeatAnimation(struct VanargandPairAttack *p);
static void *sVanargandSecondaryPhaseHandlers[] = {
    Vanargand_UpdateTimedAlternateTransition,
    Vanargand_UpdateQueuedActionTransition,
    Vanargand_UpdateMode23Transition,
    Vanargand_UpdateMode20,
    Vanargand_UpdateMode24Transition,
    Vanargand_UpdateMode25Transition,
    Vanargand_BeginDefeatAnimation,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_RunSecondaryPhaseCallback(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryPhaseHandlers[boss->actionPhase]);
}
