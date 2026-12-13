#include "link/session/room_actor.h"

void SceneActorControl_OnIdle(struct RoomActor *actor)
{
    if (actor->controlEntered)
        actor->controlEntered = 0;
}
