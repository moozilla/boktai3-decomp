#include "scene/actor/scene_actor_health.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_registry.h"
#include "engine/runtime.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_drawable_flags.h"
struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
void SceneActorControl_OnIdle(u8 *);
void SceneActorTerrain_DisableCollision(struct ChaseActor *);
void SceneActorRegistry_DefeatActorsFromScript(void)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    u32 special;
    u32 category;
    SceneActorRegistry_GetManager();
    node = gSceneActorRegistryNode;
    actor = node->actor;
    special = Script_GetKeywordValue('s', 0);
    category = Script_GetKeywordValue('k', 0);
    if (actor) {
        do {
            u32 *flags;
            u32 primary;
            u32 mask = 2;
            u32 *field;
            u32 value;
            field = &actor->base.behaviorFlags;
            value = *field;
            value &= mask;
            flags = field;
            primary = value;
            if (primary && actor->base.health > 0) {
                if (!category || category == actor->base.category) {
                    SceneActorHealth_Set(actor, 0);
                    actor->base.attachmentTimer = 0;
                    actor->base.body.position.x = 0;
                    actor->base.body.position.y = 30000;
                    actor->base.body.position.z = 0;
                    ActorStatus_SetDrawableFlags(actor, 1);

                    {
                        void (*defaultControl)(u8 *) = SceneActorControl_OnIdle;
                        u32 controlKind = 16;
                        actor->base.controlEntered = 1;
                        actor->base.stepDone = 0;
                        actor->base.controlKind = controlKind;
                        actor->base.target = defaultControl;
                        actor->base.controlFrame = 0;
                        {
                            u32 *pendingFlags = &actor->base.pendingControlFlags;
                            u32 mask = ~1;
                            u32 value = *pendingFlags;
                            value &= mask;
                            *pendingFlags = value;
                        }
                        actor->base.pendingControl = 0;
                        {
                            u32 state = 3;
                            u8 *field = &actor->base.state;
                            *field = state;
                        }
                        actor->base.phase = 0;
                        actor->base.behavior = 0;
                        actor->base.stateTimer = 0;
                        actor->base.stateEntered = 1;
                    }
                    SceneActorTerrain_DisableCollision(actor);
                    SceneActorRecord_RecordDefeat(actor);
                }
            } else if (!SceneActor_ActionsBlocked(actor) &&
                       (!category || category == actor->base.category)) {
                SceneActorHealth_Set(actor, 0);
                actor->base.attachmentTimer = 0;
                {
                    u32 mask = 0x1000;
                    *flags |= mask;
                }
                if (special) {
                    u32 mask = 0x400000;
                    actor->base.statusFlags |= mask;
                }
            }
            node = node->next;
            actor = node->actor;
        } while (actor);
    }
}
