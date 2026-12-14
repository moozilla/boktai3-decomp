#ifndef GUARD_SCENE_ACTOR_CHASE_DIRECT_ARRIVAL_H
#define GUARD_SCENE_ACTOR_CHASE_DIRECT_ARRIVAL_H

#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_terrain.h"

static inline u8 SceneActorChase_ArriveWithDirectFallback(void *obj)
{
    struct ContactPosition target;
    struct ChaseActor *actor = obj;
    struct SceneActorChaseGroup *group = SceneActorChase_GroupOf(obj);
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    s32 cell, player;
    const u16 *randomSamples = gRandomTable;
    SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        struct SceneActorChaseTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = SceneActorChase_PlayerSlot(t);
        if (player < 0) {
        invalid_target:
            Callback_InvokeActor(actor, group->fallback);
            return 0;
        }
        cell = ((struct SurfaceTrack *)gPlayers[player]->body.movementProbe)->cell;
    } else {
        struct SceneActorChaseTarget *t = tracking->target;
        cell = SceneActorTerrain_GetCellIndex(&t->position);
        player = 0;
    }
    if (cell != actor->base.terrainCell &&
        !SceneActorChase_Bits32(&gPlayers[player]->statusFlags,
                                0x20000))
        goto reroute;
    if (SceneActorChase_MotionFlags(actor, 0x400))
        return 0;
    SceneActorChase_GroupClearFlags(group, 4);
    if (SceneActorChase_MotionFlags(actor, 0x80)) {
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
    } else {
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 5);
        SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
        group->destination->y = SceneActorChase_HeightAt(
            SceneActorTerrain_GetCellIndex(group->destination), group->destination);
        group->destination->pad = 0;
    }
    SceneActorChase_BeginTurn(obj, actor->base.body.direction, randomSamples);
    SceneActorTerrain_RequestRetreatRoute(obj);
    actor->base.animationDurationScale = 0x20;
    return 0;
reroute:
    SceneActorChase_CellCenter(cell, &target);
    if (SceneActorChase_TryRoute(obj, group->route, &actor->base.body.position, &target))
        return 1;
    Callback_InvokeActor(actor, group->fallback);
    return 0;
}

#endif
