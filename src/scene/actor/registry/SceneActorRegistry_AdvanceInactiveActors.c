#include "scene/actor/scene_actor_registry.h"
extern const u8 gSceneActorRegistryWakeBounds[];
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
                u32 one = 1;
                do {
                    node = node->next;
                    if (actor->base.health <= 0 && (actor->base.behaviorFlags & one) &&
                        !SceneActorRegistry_TestNearestPlayerBounds(actor, gSceneActorRegistryWakeBounds))
                        SceneActorRegistry_RestoreActorDefaults(actor);
                    actor = node->actor;
                } while (actor);
            }
        }
    }
}
