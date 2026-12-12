#include "scene/actor/scene_actor_placement.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
void SceneActorControl_OnIdle(u8 *);

static inline u8 IsUnavailable(struct ChaseActor *actor, u16 **saved)
{
    u32 motion = SceneActorChase_QueryMotionFlagComponent(actor, 0x40);
    *saved = &actor->base.motionFlags;
    if (motion) {
        return 1;
    } else {
        u32 excluded = ROOM_ACTOR_STATUS_INACTIVE;
        if (SceneActorChase_StatusFlags(actor, excluded) || actor->base.health <= 0)
            return 1;
        return 0;
    }
}

/* Halt actors marked by placement flag 0x100. Keyword 'm' preserves their control. */
void SceneActorRegistry_HaltPlacementFlaggedActors(void)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    s32 preserveControl;

    if (!SceneActorRegistry_GetManager())
        return;
    node = gSceneActorRegistryNode;
    actor = node->actor;
    preserveControl = Script_GetKeywordValue('m', 0);
    while (actor) {
        u16 *flags;
        u16 bits;

        if (!IsUnavailable(actor, &flags)) {
            u32 movementMask = 0x100;
            if (SceneActorPlacement_TestFlags(&actor->base.placementFlags, movementMask)) {
                SceneActorTerrain_EnterState(actor, 2, 0, 0);
                if (!preserveControl) {
                    SceneActorTerrain_InstallControl(actor, (void *)SceneActorControl_OnIdle,
                                                     16);
                }
                {
                    u32 mask = 0x4000;
                    bits = *flags;
                    mask |= bits;
                    *flags = mask;
                }
                {
                    bits = 8;
                    actor->base.statusFlags = actor->base.statusFlags | bits;
                }
            }
        }
        node = node->next;
        actor = node->actor;
    }
}
