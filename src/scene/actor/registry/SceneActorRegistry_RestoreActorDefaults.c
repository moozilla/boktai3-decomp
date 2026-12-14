#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_restoration.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase_shared.h"

void SceneActorControl_OnIdle(u8 *);
void SceneActorPalette_ClearCompletedTransitions(void);
/* The latter two arguments are observed but unused by this initializer. */
void *ActorAttachment_ReleaseResource(void *, u32, u32);
void *ActorAttachment_ReleasePartsResource(void *, u32, u32);

static inline u8 SceneActorRegistry_HasNoObject(struct ChaseActor *actor)
{
    if (!actor->base.object)
        return 1;
    return 0;
}

static inline void SceneActorRegistry_ClearHitState(struct RoomActor *actor)
{
    actor->spottedObjectId = 0;
    actor->reactionDirection = 0;
    actor->animationDurationScale = 64;
    actor->hitAttributes = 0;
    actor->hitReactionFlags = 0;
    actor->hitOwners = 0;
    actor->hitResultFlags = 0;
    actor->field3CC = 0;
    actor->tracking.target = 0;
}

static inline void SceneActorRegistry_RestoreBase(struct RoomActor *actor)
{
    s32 health;

    actor->behaviorFlags = actor->saved.behaviorFlags;
    actor->statusFlags = actor->saved.statusFlags;
    actor->body.direction = actor->saved.direction;
    actor->state = actor->saved.state;
    actor->phase = actor->saved.phase;
    actor->behavior = actor->saved.behavior;
    actor->target = (void (*)(struct RoomActor *, s32))actor->saved.control;
    actor->controlKind = actor->saved.kind;
    actor->placementFlags = actor->saved.motionFlags;
    actor->heightOffset = actor->saved.heightOffset;

    health = actor->defaultHealth;
    if (health <= 0)
        health = 0;
    actor->health = health;

    actor->reactionFlags = 0;
    actor->motionFlags = 0;
    actor->stepDone = 0;
    actor->stateEntered = 1;
    actor->controlEntered = 1;
    actor->restart = 0;
}

static inline void SceneActorRegistry_ResetResponse(struct SceneActorChaseGroup *group)
{
    group->hitReactionLatch = 0;
    group->field5C6 = 0;
    group->common.control.mode = 0;
    Memory_Clear(group->burnDurations, sizeof(group->burnDurations));
    group->burnTimer = 0;
    group->burnCount = 0;
    group->activeBurnSlots = 0;
    SceneActorReaction_ResetResponseState(&group->response, "eneexin.h", 987);
    group->turn.direction = 0;
    group->turn.savedDirection = 0;
    group->turn.turnsRemaining = -1;
    group->response.saved.control = 0;
    group->response.saved.state = 0;
    group->response.saved.phase = 0;
    group->response.saved.behavior = 0;
    group->response.saved.kind = 0;
}

void SceneActorRegistry_RestoreActorDefaults(struct ChaseActor *actor)
{
    SceneActorRegistry_ResetRouteAndColliders(actor);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 16);

    if (SceneActorRegistry_HasNoObject(actor)) {
        SceneActorRegistry_RestoreBase(&actor->base);
        SceneActorRegistry_ClearHitState(&actor->base);
        SceneActorPalette_ClearCompletedTransitions();
    } else {
        SceneActorRegistry_RestoreBase(&actor->base);
        actor->group.common.gate.flags = 0;
        actor->group.common.gate.counter = 0;
        actor->base.attachmentTimer = 0;
        SceneActorRegistry_ClearHitState(&actor->base);
        actor->base.hitLockTimer = 0;
        SceneActorRegistry_ResetResponse(&actor->group);
        SceneActorPalette_ClearCompletedTransitions();
        actor->group.attachment =
            ActorAttachment_ReleaseResource(actor->group.attachment, 1, actor->base.body.id);
        actor->group.attachment =
            ActorAttachment_ReleasePartsResource(actor->group.attachment, 3, actor->base.body.id);
    }

    SceneActorChase_SetBehaviorFlags(actor, 2);
    {
        struct ContactCollider *collider = &actor->base.colliderA;
        collider->flags |= CONTACT_COLLIDER_DISABLED;
    }
    if (actor->base.routeReset)
        Callback_InvokeActor(actor, actor->base.routeReset);
    SceneActorPalette_ClearCompletedTransitions();
}
