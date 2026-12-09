#include "global.h"
#include "link/session/room_actor.h"
extern void *gCentipedeBodyActionHandlers[];
void CentipedeBody_InitBehaviorTable(struct RoomActor *actor)
{
    actor->callbacks284 = gCentipedeBodyActionHandlers;
}
