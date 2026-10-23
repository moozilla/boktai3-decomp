#include "global.h"
#include "scene_actor_reset.h"
void SceneActorReaction_BeginContactResponse(struct SceneActorRegistryResetView *);
static inline u8 SceneActor_IsDetached(struct SceneActorRegistryResetView *actor)
{
    if (!actor->object)
        return 1;
    return 0;
}
void SceneActor_RunControlAndFallback(struct SceneActorRegistryResetView *actor)
{
    if (!(u8)Callback_InvokeActor(actor, actor->update270)) {
        if (!SceneActor_IsDetached(actor))
            SceneActorReaction_BeginContactResponse(actor);
    }
}
