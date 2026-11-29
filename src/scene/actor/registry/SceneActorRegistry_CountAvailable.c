#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_availability.h"
s32 SceneActorRegistry_CountAvailable(void)
{
    struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
    struct ChaseActor *actor = node->actor;
    s32 count = 0;
    while (actor) {
        if (SceneActor_ActionsBlocked(actor) || Flags_MaskedWord(3, &actor->base.behaviorFlags)) {
            node = node->next;
            actor = node->actor;
        } else {
            node = node->next;
            actor = node->actor;
            count++;
        }
    }
    return count;
}
