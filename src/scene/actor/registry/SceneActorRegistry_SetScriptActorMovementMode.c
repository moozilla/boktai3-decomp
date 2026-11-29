#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_availability.h"
struct ChaseActor *SceneActorRegistry_FindById(u32);
void SceneActorRegistry_SetMovementMode(struct ChaseActor *, s32);
void SceneActorRegistry_SetScriptActorMovementMode(void)
{
    u32 id = Script_GetKeywordValue('n', 0);
    s32 mode = Script_GetKeywordValue('d', 0);
    if (id) {
        struct ChaseActor *actor = SceneActorRegistry_FindById(id);
        if (actor && SceneActorChase_HasPlacementFlags(actor, 0x100))
            SceneActorRegistry_SetMovementMode(actor, mode);
    }
}
