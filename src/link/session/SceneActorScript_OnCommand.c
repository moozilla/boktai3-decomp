#include "global.h"
#include "link/session/room_actor.h"
/* The shared onMessage: a script command's first halfword picks the handler in the actor's
 * command table. */
void SceneActorScript_OnCommand(void *object, const u16 *command)
{
    struct RoomActor *actor = object;
    if (command != 0)
        actor->commandTable.handlers[command[0]](actor, command);
}
