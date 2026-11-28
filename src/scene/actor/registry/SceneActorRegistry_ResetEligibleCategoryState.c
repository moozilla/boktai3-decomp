#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_registry.h"
struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
void SceneActorControl_OnIdle(u8 *);
static inline u8 IsUnavailable(struct ChaseActor *actor, u16 **saved, u32 excluded)
{
    u16 *flags = &actor->base.motionFlags;
    u32 value = *flags;
    u32 mask = 0x40;
    value &= mask;
    *saved = flags;
    if (value)
        goto one;
    {
        u32 value = actor->base.statusFlags;
        mask = excluded;
        value &= mask;
        if (value)
            goto one;
    }
    if (actor->base.health > 0)
        goto zero;
one:
    mask = 1;
    return mask;
zero:
    mask = 0;
    return mask;
}

void SceneActorRegistry_ResetEligibleCategoryState(void)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    SceneActorRegistry_GetManager();
    node = gSceneActorRegistryNode;
    actor = node->actor;
    if (actor) {
        u32 excluded = 0x20000;
        u32 reject = 0xa007;

        do {
            u16 *flags;
            if (!IsUnavailable(actor, &flags, excluded)) {
                u32 category = actor->base.category;
                if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
                    category == MONSTER_CATEGORY_GOLEM) {
                    if (!(*flags & reject)) {
                        SceneActorTerrain_InstallControl(actor, (void *)SceneActorControl_OnIdle,
                                                         16);
                        SceneActorTerrain_EnterState(actor, 0, 1, 0);
                    }
                }
            }
            node = node->next;
            actor = node->actor;
        } while (actor);
    }
}
