#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_registry.h"
struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
/* Reset the observed control/state fields for eligible categories4,1,3.
 * Behavior3 and substate5 remain numeric: their game roles are unconfirmed. */
void SceneActorRegistry_ResetCategoryControl(void)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    SceneActorRegistry_GetManager();
    node = gSceneActorRegistryNode;
    actor = node->actor;
    while (actor) {
        if (!SceneActor_ActionsBlocked(actor)) {
            u32 category = actor->base.category;
            if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
                category == MONSTER_CATEGORY_GOLEM) {
                SceneActorChase_SetControl(actor, actor->group.routePhaseCallback, 5);
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 3);
                SceneActorChase_SetStatusFlags(actor, 0x1000);
            }
        }
        node = node->next;
        actor = node->actor;
    }
}
