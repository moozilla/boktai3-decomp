#ifndef GUARD_SCENE_ACTOR_EFFECTS_H
#define GUARD_SCENE_ACTOR_EFFECTS_H
#include "scene/actor/scene_actor_registry.h"
#include "scene/motion/scene_actor_terrain.h"
/* Packed stack offset: each member is initialized before the effect call. */
struct SceneActorEffectsOffset {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
    u32 padding : 16;
};
s32 EffectGroup_Spawn(void *, u32, u32, struct SceneActorEffectsOffset *);
#endif
