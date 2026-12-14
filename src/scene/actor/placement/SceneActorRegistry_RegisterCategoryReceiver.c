#include "scene/actor/scene_actor_registry.h"
#include "engine/word_flags.h"
s32 SceneMessages_RegisterReceiver(u8 *, s32, s32);
static inline u8 IsScenePaused(void)
{
    if (gEngineFlags & 0x4800)
        return 1;
    return 0;
}
void SceneActorRegistry_RegisterCategoryReceiver(struct ChaseActor *actor)
{
    u32 category = actor->base.category;
    u32 paused = IsScenePaused();
    if (!paused && (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_SKELETON ||
                    category == MONSTER_CATEGORY_SKELETON_ARMED ||
                    category == MONSTER_CATEGORY_SKELETON_GUARD ||
                    category == MONSTER_CATEGORY_SKELETON_SCRIPTED ||
                    category == MONSTER_CATEGORY_DOG || category == MONSTER_CATEGORY_VORN ||
                    category == MONSTER_CATEGORY_GHOST || category == MONSTER_CATEGORY_BAT)) {
        SceneMessages_RegisterReceiver(actor->base.receiver, actor->base.body.id, 3);
        HalfwordFlags_Set(0x100, &actor->base.placementFlags);
    }
}
