#include "scene/actor/scene_actor_registry.h"
/* SceneActorRegistry_FindAvailableFilteredAfterId: Finds the next actor after an ID with flag 2CC bit 0 clear and category in a fixed whitelist; zero starts at the head */
/* The observed category whitelist is preserved without guessing game roles. */
struct ChaseActor *SceneActorRegistry_FindAvailableFilteredAfterId(u32 id)
{
    struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
    struct ChaseActor *actor = node->actor;
    if (actor) {
        u32 mask = 1;
        do {
            if (!(actor->base.behaviorFlags & mask) && !id) {
                u32 category = actor->base.category;
                if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
                    category == MONSTER_CATEGORY_GOLEM || category == MONSTER_CATEGORY_SKELETON ||
                    category == MONSTER_CATEGORY_SKELETON_ARMED ||
                    category == MONSTER_CATEGORY_SKELETON_GUARD ||
                    category == MONSTER_CATEGORY_SKELETON_SCRIPTED ||
                    category == MONSTER_CATEGORY_VORN || category == MONSTER_CATEGORY_DOG)
                    return actor;
            }
            if (actor->base.body.id == id)
                id = 0;
            node = node->next;
            actor = node->actor;
        } while (actor);
    }
    return NULL;
}
