#include "monsters/centipede/centipede_body.h"

u32 Centipede_UpdatePendingVelocity(struct TentacleBody *);
void SceneActorControl_DispatchControl(struct RoomActor *);
s32 Centipede_UpdateComponents(struct TentacleBody *);

u32 Centipede_OnUpdate(void *object)
{
    struct TentacleBody *body = object;
    Centipede_UpdatePendingVelocity(body);
    Callback_InvokeActor(body, body->base.stateCallbacks[body->base.state2A8]);
    SceneActorControl_DispatchControl(&body->base);
    Centipede_UpdateComponents(body);
    return 1;
}
