#ifndef GUARD_SCENE_ACTOR_RESET_H
#define GUARD_SCENE_ACTOR_RESET_H
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_state.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
void Route_Start(struct SceneActorRegistryRoute *, u32, u32, u32);
s32 Path_GetPointPositionById(u16 *, u32, u32);
void ProximityVolume_TranslateBounds(void *, struct ContactPosition *);

/* The full defeat cleanup also clears reaction bits kept by the ordinary hit cleanup. */
enum SceneActorReactionEnd {
    SCENE_ACTOR_REACTION_HIT_END,
    SCENE_ACTOR_REACTION_DEFEAT,
};

static inline u16 SceneActorReaction_FlagsAfterEnd(const u16 *flags,
                                                   enum SceneActorReactionEnd reason)
{
    u32 cleared = reason == SCENE_ACTOR_REACTION_DEFEAT ? 0x49CB : 0x9C9;
    return *flags & ~cleared;
}

#endif
