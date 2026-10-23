#include "global.h"
#include "scene_actor_control_phase.h"
u8 SceneActorReaction_BeginContactResponse(struct SceneActorRegistryResetView *);
// confidence=low: advances the phase counter after actor/contact callbacks allow it.
void SceneActorControl_UpdateContactWait(struct SceneActorRegistryResetView *actor)
{
    SceneActorControl_TakeFlag(&actor->field2B1);
    if (!(u8)Callback_InvokeActor(actor, actor->update270)) {
        if (!SceneActorReaction_BeginContactResponse(actor))
            actor->counter2AC++;
    }
}
