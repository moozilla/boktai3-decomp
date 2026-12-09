#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

struct HresvelgrFallingHandlers {
    void (*states[3])(struct HresvelgrFallingActor *);
};
extern const struct HresvelgrFallingHandlers Hresvelgr_FallingHandlers;

void Hresvelgr_UpdateMovingProjectile(struct HresvelgrFallingActor *actor)
{
    struct HresvelgrFallingHandlers handlers = Hresvelgr_FallingHandlers;

    handlers.states[actor->state](actor);
}
