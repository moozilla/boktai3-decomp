#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandPair_UpdateDelayedPairState(void *object);
void Vanargand_UpdatePairEntry(struct VanargandPairAttack *p);
void Vanargand_UpdateMode3Transition(void *object);
void Vanargand_UpdateTimedMode4(struct VanargandPairAttack *p);
void Vanargand_UpdateTimedMode5(struct VanargandPairAttack *p);
void Vanargand_UpdateTimedMode6(struct VanargandPairAttack *p);
void Vanargand_UpdateModeCycle(struct VanargandPairAttack *p);
void Vanargand_UpdateTimedMode10(struct VanargandPairAttack *p);
void VanargandPair_UpdateActivePairState(void *object);
void Vanargand_UpdateVariantEntry(struct VanargandPairAttack *p);
void Vanargand_UpdateMode9Transition(void *object);
void Vanargand_UpdateTimedMode13(struct VanargandPairAttack *p);
void VanargandPair_UpdateActiveTransition(struct VanargandPairAttack *panel);
void ActorSoundPhase_UpdateConditionalStop(struct VanargandPairAttack *p);
void VanargandPair_ResetPairMode(struct VanargandPairAttack *object);
void ActorSoundPhase_UpdateStop(struct VanargandPairAttack *p);
void Vanargand_UpdateTargetFlagTransition(struct VanargandPairAttack *p);
void Vanargand_UpdateEntryTransition(struct VanargandPairAttack *p);
void Vanargand_UpdateProximityTransition(void *object);
static void *sVanargandSecondaryStateHandlers[] = {
    VanargandPair_UpdateDelayedPairState,
    Vanargand_UpdatePairEntry,
    Vanargand_UpdateMode3Transition,
    Vanargand_UpdateTimedMode4,
    Vanargand_UpdateTimedMode5,
    Vanargand_UpdateTimedMode6,
    Vanargand_UpdateModeCycle,
    Vanargand_UpdateTimedMode10,
    VanargandPair_UpdateActivePairState,
    Vanargand_UpdateVariantEntry,
    Vanargand_UpdateMode9Transition,
    Vanargand_UpdateTimedMode13,
    VanargandPair_UpdateActiveTransition,
    ActorSoundPhase_UpdateConditionalStop,
    VanargandPair_ResetPairMode,
    ActorSoundPhase_UpdateStop,
    Vanargand_UpdateTargetFlagTransition,
    Vanargand_UpdateEntryTransition,
    Vanargand_UpdateProximityTransition,
};
s32 Callback_InvokeActor(void *, void *);

void Vanargand_DispatchSecondaryState(struct VanargandPairAttack *boss)
{
    Callback_InvokeActor(boss, sVanargandSecondaryStateHandlers[boss->actionPhase]);
}
