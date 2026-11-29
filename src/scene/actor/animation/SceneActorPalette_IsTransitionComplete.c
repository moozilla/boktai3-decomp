#include "link/session/room_actor.h"
#include "scene/actor/scene_actor_palette.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/word_flags.h"
/* SceneActorPalette_IsTransitionComplete: Reports completion when transitions are disabled or no relevant living actors remain; does not inspect frame counters */

u32 SceneActorPalette_IsTransitionComplete(void)
{
    u32 id;
    struct SceneActorRegistryManager *manager = gSceneActorRegistryManager;
    if (manager == NULL || !WordFlags_Has(REGISTRY_PALETTE_ACTIVE, &manager->flags))
        return 1;
    if (SceneActorControl_TestFlags(gEngineFlags, 0x4800))
        id = MONSTER_CATEGORY_MIMIC;
    else {
        if (SceneActorRegistry_CountLivingByCategory(MONSTER_CATEGORY_MIMIC))
            return 0;
        id = MONSTER_CATEGORY_GHOST;
    }
    if (SceneActorRegistry_CountLivingByCategory(id))
        return 0;
    return 1;
}
