#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "npc/story_character/state_actor.h"

void Hresvelgr_UpdateActionTwentyEightRequest(struct StateActor *);
void Hresvelgr_UpdateActionTwentyNineRequest(struct StateActor *);
void Hresvelgr_UpdateActionThirtyRequest(struct StateActor *);
void Hresvelgr_UpdateActionThirtyOneRequest(struct StateActor *);
static void (*sHresvelgrTriggerBehaviorHandlers[])() = {
    Hresvelgr_UpdateActionTwentyEightRequest,
    Hresvelgr_UpdateActionTwentyNineRequest,
    Hresvelgr_UpdateActionThirtyRequest,
    Hresvelgr_UpdateActionThirtyOneRequest,
};

void Hresvelgr_UpdateTriggerBehavior(struct HresvelgrTravelActor *actor)
{
    sHresvelgrTriggerBehaviorHandlers[actor->actionPhase](actor);
}
