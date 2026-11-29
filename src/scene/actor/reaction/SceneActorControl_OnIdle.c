#include "link/session/room_actor.h"

void SceneActorControl_OnIdle(struct RoomActor *actor)
{
    if (actor->field2B2)
        actor->field2B2 = 0;
}
