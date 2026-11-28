#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_registry.h"
static inline s16 IsUnavailable(struct ChaseActor *actor, u32 disabled, u32 excluded)
{
    if (!actor)
        return 0;
    if (actor->base.motionFlags & disabled || actor->base.statusFlags & excluded ||
        actor->base.health <= 0)
        return 1;
    return 0;
}
struct ChaseActor *
SceneActorRegistry_FindNearestCategoryActor(const struct ContactPosition *position)
{
    struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
    struct ChaseActor *actor = node->actor;
    s32 bestDistance = 10000000;
    struct ChaseActor *best = NULL;
    if (actor) {
        u32 disabled = 0x40;
        u32 excluded = 0x20000;
        struct ContactPosition difference;
        struct ContactPosition *delta = &difference;
        do {
            u32 category = actor->base.category;
            if (!IsUnavailable(actor, disabled, excluded) &&
                (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
                 category == MONSTER_CATEGORY_GOLEM) &&
                actor->base.controlKind != 21) {
                const struct ContactPosition *right = &actor->base.body.position;
                s32 distance;
                delta->x = position->x - right->x;
                delta->y = position->y - right->y;
                delta->z = position->z - right->z;
                distance = delta->x * delta->x + delta->z * delta->z;
                if (bestDistance > distance) {
                    bestDistance = distance;
                    best = actor;
                }
            }
            node = node->next;
            actor = node->actor;
        } while (actor);
    }
    return best;
}
