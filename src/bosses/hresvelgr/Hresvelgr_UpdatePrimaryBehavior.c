#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_UpdateHoverUntilFacing(void *);
void Hresvelgr_UpdateAlternatingHover(void *);
void Hresvelgr_UpdateTravelVolley(void *);
void Hresvelgr_UpdateTravelBurstSequence(void *);
void Hresvelgr_UpdateTerrainManeuver(void *);
void Hresvelgr_UpdateRepeatedTravelVolley(void *);
void Hresvelgr_UpdateAscentBarrage(void *);
void Hresvelgr_UpdateTetherSequence(void *);
void Hresvelgr_UpdateRepeatedCharge(void *);
void Hresvelgr_UpdateOpeningAttackCycle(void *);
void Hresvelgr_UpdateAttackCycle(void *);
void Hresvelgr_UpdateHazardVisitBehavior(void *);
static void *sHresvelgrPrimaryBehaviorHandlers[] = {
    Hresvelgr_UpdateHoverUntilFacing, Hresvelgr_UpdateAlternatingHover,
    Hresvelgr_UpdateTravelVolley,     Hresvelgr_UpdateTravelBurstSequence,
    Hresvelgr_UpdateTerrainManeuver,  Hresvelgr_UpdateRepeatedTravelVolley,
    Hresvelgr_UpdateAscentBarrage,    Hresvelgr_UpdateTetherSequence,
    Hresvelgr_UpdateRepeatedCharge,   Hresvelgr_UpdateOpeningAttackCycle,
    Hresvelgr_UpdateAttackCycle,      Hresvelgr_UpdateHazardVisitBehavior,
};
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *);
void Hresvelgr_UpdatePrimaryBehavior(struct HresvelgrTravelActor *p)
{
    p->behaviorFinished = 0;
    Callback_InvokeActor(p, sHresvelgrPrimaryBehaviorHandlers[p->base.actionPhase]);
    Hresvelgr_SelectNextBehavior(p);
}
