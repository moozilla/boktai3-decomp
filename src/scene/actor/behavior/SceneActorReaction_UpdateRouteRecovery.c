#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_behavior.h"
#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_straight_route.h"
#include "scene/actor/scene_actor_attachment.h"
#include "scene/motion/scene_actor_chase_shared.h"

// confidence=low: timed movement recovery restores a route and saves a delayed control.
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u8 result;
    u32 *savedFlags;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if ((s32)actor->base.stateTimer > 60) {
        struct ContactPosition target;
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x100);
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorBehavior_SetWordFlags(&actor->base.behaviorFlags, 0x10);
        {
            struct ContactPosition *p = &target;
            struct SceneActorChaseRoutePoint *route = group->homeRoute.point;
            s32 x;
            s32 z;
            p->x = route->x;
            p->z = route->z;
            x = p->x >> 8;
            z = p->z >> 8;
            savedFlags = &actor->base.behaviorFlags;
            p->y = SceneActorTerrain_GetHeight(Chase_CellIndex(x, z), p);
        }
        target.y = actor->base.body.position.y;
        SceneActorTerrain_RequestPath(actor, group->route, &actor->base.body.position, &target);
        group->destination->pad = 1;
        if (!(u8)SceneActorAttachment_TestPositionWindow(actor, &target, 32, 32)) {
            SceneActorChase_ClearWordFlags(savedFlags, 0xc0);
            SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 30);
        } else {
            SceneActorChase_ClearWordFlags(savedFlags, 0xd0);
            SceneActorDelay_Prepare(&group->response, actor->base.onStanding, 0, 30);
        }
        actor->base.animationDurationScale = 64;
    }
    actor->base.stateTimer++;
}