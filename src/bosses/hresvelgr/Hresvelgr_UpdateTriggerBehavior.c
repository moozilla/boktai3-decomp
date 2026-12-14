#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "npc/story_character/state_actor.h"

void Hresvelgr_CommandHoldStill(struct StateActor *);
void Hresvelgr_CommandRest(struct StateActor *);
void Hresvelgr_CommandRandomAnimation(struct StateActor *);
void Hresvelgr_CommandRisingProjectile(struct StateActor *);
static void (*sHresvelgrTriggerBehaviorHandlers[])() = {
    Hresvelgr_CommandHoldStill,
    Hresvelgr_CommandRest,
    Hresvelgr_CommandRandomAnimation,
    Hresvelgr_CommandRisingProjectile,
};

void Hresvelgr_UpdateTriggerBehavior(struct HresvelgrTravelActor *actor)
{
    sHresvelgrTriggerBehaviorHandlers[actor->base.actionPhase](actor);
}
