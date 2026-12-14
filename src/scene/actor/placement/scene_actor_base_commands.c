#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "npc/manager/scene_actor_animation.h"
#include "engine/video/anim_sprite.h"
#include "global.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *actor, const u16 *command)
{
    if (actor->base.health > 0) {
        u16 routeId = command[1];
        u16 parameter = command[2];
        u16 point = command[3];
        Route_Start(&actor->group.homeRoute, routeId, parameter, point);
    }
}

void SceneActorTarget_ApplyResetCommand(struct ChaseActor *, const u16 *);

void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *actor, const u8 *script)
{
    SceneActorTarget_ApplyResetCommand(actor, (const u16 *)(script + 2));
}

void ActorShadow_Disable(void *);

static inline void DisableCollider(struct ContactCollider *collider)
{
    collider->flags = CONTACT_COLLIDER_DISABLED | collider->flags;
}

void SceneActorPlacement_HideActor(struct RoomActor *actor)
{
    if (!SceneActorPlacement_IsUnavailable(actor)) {
        u32 bit = 2;
        if (!(actor->behaviorFlags & bit)) {
            actor->behaviorFlags |= bit;
            ActorStatus_ClearDrawableFlags((void *)actor, 2);
            ActorStatus_SetDrawableFlags((void *)actor, 1);
            DisableCollider(&actor->colliderA);
            if (actor->shadow[0])
                ActorShadow_Disable(actor->shadow);
        }
    }
}

// confidence=low: resumes the actor drawable and shadow, then restores its reset control.

void SceneActorTerrain_ResumeDrawable(void *);

void ActorShadow_Enable(void *);

static inline void EnableCollider(struct ContactCollider *collider)
{
    collider->flags = (u16)~CONTACT_COLLIDER_DISABLED & collider->flags;
}

void SceneActorPlacement_ResumeResetControl(struct RoomActor *actor)
{
    u32 bit = 1;
    if (actor->behaviorFlags & bit) {
        SceneActorTerrain_ResumeDrawable(actor);
        if (actor->shadow[0])
            ActorShadow_Enable(actor->shadow);
        EnableCollider(&actor->colliderA);
        SceneActorRegistry_ResetRouteAndColliders((void *)actor);
        SceneActorTerrain_EnterState((struct ChaseActor *)actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
        SceneActorChase_SetControl((struct ChaseActor *)actor, actor->onHidden, 12);
    }
}

void SceneActorPlacement_ShowActor(struct RoomActor *actor)
{
    if (!SceneActorPlacement_IsUnavailable(actor)) {
        u32 zero = 1;
        u32 *field = &actor->behaviorFlags;
        u32 flags = *field;
        zero &= flags;
        if (!zero && (flags & 2)) {
            *field = flags & ~2;
            if (actor->shadow[0])
                ActorShadow_Enable(actor->shadow);
            EnableCollider(&actor->colliderA);
            actor->colliderA.responseValue = 0;
            ActorStatus_ClearDrawableFlags((void *)actor, 1);
        }
    }
}

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *actor)
{
    u32 one;
    u32 flags;
    if (!SceneActorPlacement_IsUnavailable((struct RoomActor *)actor)) {
        one = 1;
        flags = actor->base.behaviorFlags;
        one &= flags;
        if (!one && (flags & 2)) {
            SceneActorRegistry_RestoreActorDefaults(actor);
            actor->base.colliderA.responseValue = 0;
        }
    }
}

/* The script commands every monster accepts (the command packet's first halfword
 * selects one); the monster initializers install this table. The handlers take
 * different actor types, so the table is unprototyped. */
void (*gMonsterBaseScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
};
