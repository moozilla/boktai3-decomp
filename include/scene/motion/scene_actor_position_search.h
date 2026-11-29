#ifndef GUARD_SCENE_ACTOR_POSITION_SEARCH_H
#define GUARD_SCENE_ACTOR_POSITION_SEARCH_H
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_actor.h"
struct SceneActorTaggedPosition {
    u8 unknown0[0xC];
    struct ContactPosition position;
    u8 unknown14[4];
    u32 tag;
};
u32 SceneStimulus_GetTaggedPosition(struct ContactPosition *coordinates, u32 index);
void SceneActorAttachment_FindReachableNeighbor(const struct SceneActorBody *, void *,
                                                struct ContactPosition *,
                                                const struct ContactPosition *);
#endif
