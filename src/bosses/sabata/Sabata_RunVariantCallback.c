#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void Sabata_UpdateFlaggedRecovery(void *);
void SceneActorState_WaitForFlagClear(void *);
void Sabata_WaitForVariantTrigger(struct Sabata *actor);
void SabataState_HoldAnimation13(void *);
static void *sSabataVariantHandlers[] = {
    Sabata_UpdateFlaggedRecovery,
    SceneActorState_WaitForFlagClear,
    Sabata_WaitForVariantTrigger,
    SabataState_HoldAnimation13,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunVariantCallback(struct Sabata *p)
{
    Callback_InvokeActor(p, sSabataVariantHandlers[p->base.actionPhase]);
}
