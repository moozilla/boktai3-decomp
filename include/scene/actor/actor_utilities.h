#ifndef GUARD_SCENE_ACTOR_UTILITIES_H
#define GUARD_SCENE_ACTOR_UTILITIES_H
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/motion/scene_actor_route.h"
#include "objects/scene_object.h"
#include "engine/video/display_sequence.h"
#include "engine/math/monster_particle_random.h"
#include "effects/effect_group.h"
struct SceneActorSequenceDrawable {
    struct SceneActorControlMotionDrawable drawable;
    void *sequenceResource;
};
struct SceneActorFacingBody {
    u8 unknown0[9], facing, unknownA[2];
    u16 x, unknownE, z;
};
struct SceneActorResponseState {
    u8 unknown0[8];
    u8 state, phase, behavior, unknownB;
    u32 threshold, control;
};
struct SceneActorRandomRoute {
    struct SceneActorRouteCursor cursor;
    u8 previousIndex;
};
s32 SceneActorTerrain_FindReachableCell(struct ContactPosition *, s32, s32);
s16 Math_GetVectorLength(s16, s16);
s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);
s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);
struct SceneActorRoutePoint *Path_GetPointData(struct SceneActorRouteDefinition *);
s32 Inventory_GetItemId(u32);
s32 Inventory_GetItemPackedState(u32);
u32 ActorMode_SelectOddStateVariant(struct ChaseActor *);
#endif
