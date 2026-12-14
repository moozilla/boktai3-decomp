#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_status.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_part_burst.h"
#include "engine/word_flags.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "ui/hud/damage_number_display.h"

s32 EffectGroup_Reset(struct EffectGroup *);
void SceneActorEffects_EmitRandomOffsets(struct ChaseActor *, s32, u32, s32, s32, u32);

static inline u8 Reaction_HasFlags(u32 bits)
{
    u8 flag = 0;

    if (bits)
        flag = 1;
    return flag;
}

static inline void Reaction_SpawnIntervalPart(struct SceneActorChaseGroup *group)
{
    struct ContactPosition velocity, spread, position;

    velocity.x = (Random_NextSample() & 15) - 7;
    velocity.y = (Random_NextSample() & 31) - 16;
    velocity.z = (Random_NextSample() & 15) - 7;
    spread.x = 5;
    spread.y = 10;
    spread.z = 5;
    position.x = group->effectOrigin->x;
    position.y = group->effectOrigin->y + 128;
    position.z = group->effectOrigin->z;
    EffectGroup_SpawnPart((struct EffectGroup *)&group->effectConfig, 3, &position, &velocity,
                          &spread, 40, 40);
}

static inline void Reaction_StartBurst(struct ChaseActor *actor, struct SceneActorChaseGroup *group)
{
    struct SceneActorRegistryControl *control;
    u32 *status;

    actor->base.body.direction = (((MonsterInit_GetDirection(actor) + 32) >> 6) & 3) << 6;
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 3);
    actor->base.animationDurationScale = 64;
    ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);
    status = &actor->base.statusFlags;
    WordFlags_And(~ROOM_ACTOR_STATUS_INTERACTING, status);

    actor->base.animationDurationScale = 64;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    HalfwordFlags_And(&actor->base.motionFlags, ~0x380);
    ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);
    control = &actor->group.common.control;
    if (Reaction_HasFlags(ActorStatus_BehaviorFlags(actor, 0x200000))) {
        ActorStatus_ClearInteraction(actor, control);
    }

    HalfwordFlags_And(&actor->base.motionFlags, ~0x400);
    actor->group.turn.turnsRemaining = -1;
    SceneActorReaction_ResetRouteControl(actor, &group->common.control);

    EffectGroup_Reset((struct EffectGroup *)&group->effectConfig);
    SceneActorEffects_EmitRandomOffsets(actor, 3, 2, 10, 20, 3600);
    WordFlags_Set(0x2000000, &actor->base.behaviorFlags);
    {
        u32 shown = ROOM_ACTOR_STATUS_ALTERNATE_PALETTE;

        *status = (shown | *status) & ~0x140;
        if (Reaction_HasFlags(*status & shown))
            ActorStatus_SetPalette(actor, actor->base.alternatePalette);
        else
            ActorStatus_SetPalette(actor, actor->base.alternateOffset);
    }
}

// confidence=high: emits parts at two hit-timer intervals and resumes the route on expiry.
void SceneActorReaction_UpdateTimedBurst(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u32 interval;

    if (SceneActorReaction_TakePrepared(actor))
        Reaction_StartBurst(actor, group);

    interval = group->hitBurstInterval;
    if (interval * 2 == actor->base.hitLockTimer || interval == actor->base.hitLockTimer) {
        Reaction_SpawnIntervalPart(group);
        SceneActorChase_OrReactionFlags(actor, 0x20);
    }
    if (actor->base.hitLockTimer <= 10)
        SceneActorChase_OrReactionFlags(actor, 0x20);
    {
        u32 timer = 65;
        actor->base.paletteTimer = timer;
    }

    if (!actor->base.hitLockTimer) {
        ContactCollider_SetFlags(&actor->base.colliderA, 0x100);
        if (ActorStatus_MotionFlags(actor, 0x2000))
            SceneActorEffects_SpawnContactParts(actor);
        ActorStatus_ClearMotionFlags(actor, 0x2000);
        Chase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_SetControl(actor, group->routeResumeControl, 15);
        actor->base.reactionDirection =
            (DamageNumber_ProjectScale((MonsterInit_GetDirection(actor) + 128) & 255) + 7) & 7;
    } else {
        actor->base.hitLockTimer--;
    }
}
