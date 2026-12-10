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
        u16 a = command[1];
        u16 b = command[2];
        u16 c = command[3];
        Route_Start(&actor->group.homeRoute, a, b, c);
    }
}

void SceneActorTarget_ApplyResetCommand(struct ChaseActor *, const u16 *);

void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *actor, const u8 *script)
{
    SceneActorTarget_ApplyResetCommand(actor, (const u16 *)(script + 2));
}

void ActorShadow_Disable(void *);

static inline void MarkCollider(struct ContactCollider *p)
{
    p->flags = 4 | p->flags;
}

enum SceneActorPlacementBehaviorFlag {
    SCENE_ACTOR_PLACEMENT_RESET_PENDING = 1,
    SCENE_ACTOR_PLACEMENT_HIDDEN = 2,
};

static inline u32 SceneActorPlacement_ReadBehaviorFlag(struct RoomActor *actor,
                                                       enum SceneActorPlacementBehaviorFlag flag,
                                                       u32 **field, u32 *flags)
{
    u32 *behaviorFlags = &actor->behaviorFlags;
    if (field)
        *field = behaviorFlags;
    *flags = *behaviorFlags;
    return flag & *flags;
}

void SceneActorPlacement_HideActor(struct RoomActor *s)
{
    if (!SceneActorPlacement_IsUnavailable(s)) {
        u32 *field;
        u32 flags;
        if (!SceneActorPlacement_ReadBehaviorFlag(s, SCENE_ACTOR_PLACEMENT_HIDDEN, &field,
                                                  &flags)) {
            *field = flags | SCENE_ACTOR_PLACEMENT_HIDDEN;
            ActorStatus_ClearDrawableFlags((void *)s, 2);
            ActorStatus_SetDrawableFlags((void *)s, 1);
            MarkCollider(&s->colliderA);
            if (s->shadow[0])
                ActorShadow_Disable(s->shadow);
        }
    }
}

// confidence=low: resumes the actor drawable and shadow, then restores its reset control.

void SceneActorTerrain_ResumeDrawable(void *);

void ActorShadow_Enable(void *);

static inline void ClearCollider(struct ContactCollider *collider)
{
    collider->flags = 0xFFFB & collider->flags;
}

void SceneActorPlacement_ResumeResetControl(struct RoomActor *actor)
{
    u32 bit = 1;
    if (actor->behaviorFlags & bit) {
        SceneActorTerrain_ResumeDrawable(actor);
        if (actor->shadow[0])
            ActorShadow_Enable(actor->shadow);
        ClearCollider(&actor->colliderA);
        SceneActorRegistry_ResetRouteAndColliders((void *)actor);
        SceneActorTerrain_EnterState((struct ChaseActor *)actor, 3, 0, 0);
        SceneActorTerrain_InstallControl((struct ChaseActor *)actor, actor->onHidden, 12);
    }
}

void SceneActorPlacement_ShowActor(struct RoomActor *s)
{
    if (!SceneActorPlacement_IsUnavailable(s)) {
        u32 *field;
        u32 flags;
        u32 resetPending = SceneActorPlacement_ReadBehaviorFlag(
            s, SCENE_ACTOR_PLACEMENT_RESET_PENDING, &field, &flags);
        if (!resetPending && (flags & SCENE_ACTOR_PLACEMENT_HIDDEN)) {
            *field = flags & ~SCENE_ACTOR_PLACEMENT_HIDDEN;
            if (s->shadow[0])
                ActorShadow_Enable(s->shadow);
            ClearCollider(&s->colliderA);
            s->colliderA.responseValue = 0;
            ActorStatus_ClearDrawableFlags((void *)s, 1);
        }
    }
}

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *actor)
{
    if (!SceneActorPlacement_IsUnavailable(&actor->base)) {
        u32 flags;
        u32 resetPending = SceneActorPlacement_ReadBehaviorFlag(
            &actor->base, SCENE_ACTOR_PLACEMENT_RESET_PENDING, NULL, &flags);
        if (!resetPending && (flags & SCENE_ACTOR_PLACEMENT_HIDDEN)) {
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
