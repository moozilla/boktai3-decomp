#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

struct HresvelgrFallingHandlers {
    void (*states[3])(struct HresvelgrFallingActor *);
};
extern const struct HresvelgrFallingHandlers gHresvelgrFallingHandlers;

void Hresvelgr_UpdateMovingProjectile(struct HresvelgrFallingActor *actor)
{
    struct HresvelgrFallingHandlers handlers = gHresvelgrFallingHandlers;

    handlers.states[actor->state](actor);
}
