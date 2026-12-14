#ifndef GUARD_SCENE_ACTOR_ROUTE_H
#define GUARD_SCENE_ACTOR_ROUTE_H
#include "scene/actor/scene_actor_registry.h"
/* Prefix of the actor's embedded cursor at448; the reset-phase route view
 * continues beyond these twelve bytes. Point positions store X/Z, not XYZ. */
struct SceneActorRouteDefinition {
    u8 pointCount, unknown1;
    u16 pointOffset;
};
struct SceneActorRoutePoint {
    s16 x, z;
    /* low byte: frames a route follower waits at the point (Route_GetCurrentPointWait; an NPC
     * counts its copy down, SceneCharacter_UpdatePathWaitState); high byte: facing. Measured:
     * a White Forest hound (scene 4006) stands 61 frames at its points of wait 60. */
    u16 waitAndFacing;
    u8 attributes, unknown7;
};
struct SceneActorRouteCursor {
    /* waitTimer: frames waited at the current point, counted up to Route_GetCurrentPointWait
     * and reset by Route_Start/Route_AdvancePoint */
    u8 routeId, parameterB, pointIndex, waitTimer;
    struct SceneActorRouteDefinition *definition;
    struct SceneActorRoutePoint *point;
};
u32 Route_AdvancePoint(struct SceneActorRouteCursor *);
u32 SceneActorRoute_IsOutsidePointBounds(struct SceneActorRouteCursor *,
                                         const struct ContactPosition *, u32, u32);
/* Tentative destination object referenced by the actor's word at 0xDC. */
struct SceneActorRouteDestination {
    u8 unknown0[0xC];
    struct ContactPosition position;
};
/* Route context referenced by actor offset 0x3D0. Consumers 080C4CFC and
 * 080C4DBC copy destination words after terrain/path checks. The latter sets
 * bit 19 of flags628; the flag's broader meaning remains unknown. */
struct SceneActorRouteContext {
    u8 unknown0[0x628];
    u32 flags628;
    u8 unknown62C[0x68];
    struct ContactPosition destination;
};
/* Route mode -> kind, read by SceneActorRoute_AdvanceActorPoint (scene_actor_behavior .data). */
extern u8 gSceneActorRouteModeKinds[];
#endif
