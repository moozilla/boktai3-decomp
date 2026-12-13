#include "link/session/room_actor.h"

void SceneActorControl_DispatchControl(struct RoomActor *actor)
{
    s32 frame;
    actor->stepDone = 0;
    frame = actor->controlFrame++;
    if (actor->target)
        actor->target(actor, frame);
}
