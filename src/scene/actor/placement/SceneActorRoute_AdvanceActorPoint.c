#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/motion/scene_actor_route.h"
#include "script/script_utility.h"
void SceneActorMovement_ResolveRoutePosition(struct ChaseActor *);
void SceneActorRoute_AdvanceActorPoint(struct ChaseActor *actor,
                                       struct SceneActorRouteCursor *cursor)
{
    struct SceneActorRouteCursor *embedded = &actor->group.homeRoute;
    u16 script = (u16)actor->base.scriptId;
    u32 mode;
    if (script) {
        s32 values[3];
        struct ScriptUtilityArguments args;
        values[0] = embedded->pointIndex;
        values[1] = actor->base.body.id;
        values[2] = actor->base.category;
        /* The shared argument convention leaves the unused halfword unspecified. */
        args.count = 3;
        args.values = values;
        Script_Call(script, &args);
    }
    Route_AdvancePoint(cursor);
    mode = cursor->point->attributes >> 4;
    if ((u8)SceneActorRoute_IsOutsidePointBounds(cursor, &actor->base.body.position, 32, 32)) {
        SceneActorMovement_ResolveRoutePosition(actor);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 2);
        actor->base.animationDurationScale = 64;
    } else if (gSceneActorRouteModeKinds[mode] == 1) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 1);
        {
            u32 *flags = &actor->base.statusFlags;
            u32 mask = ~0x20;
            u32 value;
            value = *flags;
            value &= mask;
            *flags = value;
        }
    } else {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 0);
    }
}
