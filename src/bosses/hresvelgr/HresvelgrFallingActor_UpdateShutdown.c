#include "global.h"
#include "bosses/hresvelgr/hresvelgr_falling_actor.h"

void HresvelgrFallingActor_UpdateShutdown(struct HresvelgrFallingActor *actor)
{
    if (actor->stateFrame == 0) {
        actor->sprite.frame = 6;
        ContactCollider_ClearFlags(&actor->collider, 4);
        ZeroFill8(&actor->velocity);
        actor->stateFrame++;
    }
    if (actor->stateFrame > 0x7f)
        Task_Kill(&actor->task);
    else if (actor->stateFrame == 0x60)
        actor->sprite.flags |= 0x200;
    actor->stateFrame++;
}
