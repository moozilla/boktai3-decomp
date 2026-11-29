#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_chase_shared.h"
struct ChaseActor *SceneActorRegistry_FindById(u32);
void SceneActorControl_OnIdle(u8 *);
void SceneActorRegistry_RequestScriptState(void)
{
    u32 id = Script_GetKeywordValue('n', 0);
    u32 preserveControl = Script_GetKeywordValue('m', 0);
    if (id) {
        struct ChaseActor *actor = SceneActorRegistry_FindById(id);
        if (actor && SceneActorChase_HasPlacementFlags(actor, 0x100)) {
            SceneActorTerrain_EnterState((void *)actor, 2, 0, 0);
            if (!preserveControl) {
                SceneActorTerrain_InstallControl((void *)actor, (void *)SceneActorControl_OnIdle,
                                                 16);
            }
            {
                u32 mask = 0x4000;
                u16 *flags = &actor->base.motionFlags;
                mask |= *flags;
                *flags = mask;
            }
            SceneActorChase_SetStatusFlags(actor, 8);
        }
    }
}
