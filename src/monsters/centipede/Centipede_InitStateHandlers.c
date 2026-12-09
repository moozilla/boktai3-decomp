#include "global.h"
#include "link/session/room_actor.h"
extern void *gCentipedeBehaviorHandlers[];
void Centipede_InitStateHandlers(struct RoomActor *actor)
{
    actor->behaviorCallbacks = gCentipedeBehaviorHandlers;
}
