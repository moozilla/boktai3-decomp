#include "link/session/room_actor.h"
#include "scene/actor/scene_actor_palette.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "engine/word_flags.h"
void SceneActorPalette_ClearCompletedTransitions(void)
{
    struct SceneActorRegistryManager *manager = gSceneActorRegistryManager;
    if (!manager || !WordFlags_Has(REGISTRY_PALETTE_ACTIVE, &manager->flags))
        return;
    if (SceneActorControl_TestFlags(gEngineFlags, 0x4800)) {
        if (SceneActorRegistry_CountLivingByCategory(MONSTER_CATEGORY_MIMIC))
            return;
    } else {
        if ((u8)SceneActorRegistry_TestCategoryFlags(MONSTER_CATEGORY_MIMIC, 0x20000))
            return;
        if ((u8)SceneActorRegistry_TestCategoryFlags(MONSTER_CATEGORY_GHOST, 0x20000))
            return;
    }
    WordFlags_And(~(REGISTRY_PALETTE_ACTIVE | REGISTRY_PALETTE_AUXILIARY), &manager->flags);
}
