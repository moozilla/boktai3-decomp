#include "global.h"
#include "link/session/room_actor.h"
#include "monsters/chase_actor.h"
void Centipede_UpdateRetraction(struct ChaseActor *);
static void *sCentipedeBehaviorHandlers[] = {
    Centipede_UpdateRetraction,
};
void Centipede_InitStateHandlers(struct RoomActor *actor)
{
    actor->behaviorCallbacks = sCentipedeBehaviorHandlers;
}
