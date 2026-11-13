#include "octopus.h"

void SceneActorControl_DispatchControl(void *);

void Octopus_SetAnimationRefreshFlag(void *);

void Octopus_UpdateBodyColliderPosition(void *);

s32 Octopus_Update(struct SceneActorRegistryResetView *actor)
{
    Octopus_SetAnimationRefreshFlag(actor);
    Callback_InvokeActor(actor, actor->callbacks27C[actor->state2A8]);
    SceneActorControl_DispatchControl(actor);
    Octopus_UpdateBodyColliderPosition(actor);
    return 1;
}
