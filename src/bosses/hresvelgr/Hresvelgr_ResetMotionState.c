#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

static inline void SetState(struct HresvelgrFallingActor *actor, u32 state)
{
    actor->state = state;
    actor->stateFrame = 0;
}

void Hresvelgr_ResetMotionState(struct HresvelgrFallingActor *actor)
{
    struct ContactPosition *position, *origin, *offset;

    if (actor->stateFrame == 0) {
        ContactCollider_SetFlags(&actor->collider, 4);
        actor->sprite.flags &= ~1;
        actor->stateFrame++;
    }
    position = &actor->sprite.position;
    origin = &actor->origin;
    offset = &actor->offset;
    position->x = origin->x + offset->x;
    position->y = origin->y + offset->y;
    position->z = origin->z + offset->z;
    SetState(actor, 1);
}
