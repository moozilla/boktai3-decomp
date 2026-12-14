#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

struct HresvelgrFallingHandlers {
    void (*states[3])(struct HresvelgrFallingActor *);
};
void Hresvelgr_ResetMotionState(struct HresvelgrFallingActor *);
void Hresvelgr_UpdateFallingMotion(struct HresvelgrFallingActor *);
void HresvelgrFallingActor_UpdateShutdown(struct HresvelgrFallingActor *);
static const struct HresvelgrFallingHandlers sHresvelgrFallingHandlers = {
    {Hresvelgr_ResetMotionState, Hresvelgr_UpdateFallingMotion,
     HresvelgrFallingActor_UpdateShutdown}};

void Hresvelgr_UpdateMovingProjectile(struct HresvelgrFallingActor *actor)
{
    struct HresvelgrFallingHandlers handlers = sHresvelgrFallingHandlers;

    handlers.states[actor->state](actor);
}
