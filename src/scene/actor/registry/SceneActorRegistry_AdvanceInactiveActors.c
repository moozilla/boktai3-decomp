#include "scene/actor/scene_actor_registry.h"
#include "engine/word_flags.h"
static u8 sSceneActorRegistryWakeBounds[] = {0x40, 0x6, 0x0, 0x0, 0x40, 0x6, 0x0, 0x0};
u8 SceneActorRegistry_TestNearestPlayerBounds(struct ChaseActor *, const void *);
static inline u8 SceneActorRegistry_IsPaused(void)
{
    if (gEngineFlags & 0x4800)
        return 1;
    return 0;
}
void SceneActorRegistry_AdvanceInactiveActors(struct SceneActorRegistryManager *unusedManager)
{
    if (SceneActorRegistry_IsPaused()) {
        struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
        if (node) {
            struct ChaseActor *actor = node->actor;
            if (actor) {
                do {
                    node = node->next;
                    if (actor->base.health <= 0 && Flags_MaskedWord(1, &actor->base.behaviorFlags) &&
                        !SceneActorRegistry_TestNearestPlayerBounds(actor,
                                                                    sSceneActorRegistryWakeBounds))
                        SceneActorRegistry_RestoreActorDefaults(actor);
                    actor = node->actor;
                } while (actor);
            }
        }
    }
}
