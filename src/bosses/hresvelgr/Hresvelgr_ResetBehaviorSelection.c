#include "bosses/hresvelgr/hresvelgr_travel.h"

extern u32 gHresvelgrHealthyBehaviors[6];

/* Start over at the head of the healthy behavior table (Hresvelgr_InitFromScript). */
void Hresvelgr_ResetBehaviorSelection(struct HresvelgrTravelActor *actor)
{
    actor->behaviorTable = HRESVELGR_TABLE_HEALTHY;
    actor->behaviorIndex = 0;
    Hresvelgr_StartAction(actor, 0, 0, gHresvelgrHealthyBehaviors[actor->behaviorIndex]);
    actor->savedPhase = 0;
}
