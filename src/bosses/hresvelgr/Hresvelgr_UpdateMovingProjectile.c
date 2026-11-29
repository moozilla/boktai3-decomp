#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

struct HresvelgrFallingHandlers {
    void (*states[3])(struct HresvelgrFallingActor *);
};
extern const struct HresvelgrFallingHandlers gUnk_0824F77C;

void Hresvelgr_UpdateMovingProjectile(struct HresvelgrFallingActor *actor)
{
    struct HresvelgrFallingHandlers handlers = gUnk_0824F77C;

    handlers.states[actor->state](actor);
}
