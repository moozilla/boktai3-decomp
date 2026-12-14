#ifndef GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_BODY_H
#define GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_BODY_H
#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "monsters/centipede_spread.h"
#include "ui/title/actor_animation_controller.h"
#include "engine/engine.h"
#include "link/session/room_actor.h"
/* Complete allocation used by Centipede_Create; private roles are tentative. */
/* The route being followed; its position is the point approached. */
struct CentipedeRoute {
    u8 unknown0[0xC];
    struct ContactPosition waypoint;
};

enum CentipedeRecoveryTiming {
    CENTIPEDE_RECOVERY_FINAL_PHASE_FRAMES = 59,
    CENTIPEDE_RECOVERY_PULSE_PERIOD = 24,
    CENTIPEDE_RECOVERY_PULSE_SOUND = 984,
};

struct TentacleBody {
    struct RoomActor base;
    struct TentacleAnimationSegment segments[4];
    u8 trailShiftPeriod; /* frames between shifts of the segment targets (Centipede_ShiftSegmentTrail) */
    u8 spin;
    u8 unknown876[2];
    u8 routeHistoryIndex;
    u8 blockedFrameCount;
    u16 returnCell;
    u16 routeHistory[6];
    struct SceneActorBody markedSegmentBody;
    u16 attackFlags; /* 1 marked segment body live, 2 spread wind-up, 4 airborne: landing plays sound 0x3D4 */
    u8 wavePhase;
    u8 trailDelay; /* confidence=low: frames until the segment positions shift again */
    s8 oscillationDirection;
    u8 unknown8D5;
    s16 hitReactionTimer;
    s16 oscillationPhase;
    s16 segmentCount;
    u8 unknown8DC[8];
    u16 routeMotionTimer;
    u16 releaseFrame;
    u8 wanderAttempts, wanderDirection, remainingSegments, healthPerSegment;
    s32 pendingImpulse;
    struct TentacleAnimationSegment *impulseSegment;
    u16 pulseSoundDelay; /* frames before the recovery pulse sound starts (Centipede_UpdateRecoveryPace) */
    u8 unknown8F6[2];
    struct CentipedeRoute route; /* +8f8 */
    u8 unknown90C[0x18];
    struct ContactPosition returnCenter, savedPosition;
};
typedef char TentacleBodySize[(sizeof(struct TentacleBody) == 0x934) ? 1 : -1];
void SceneActorBehavior_ApplyContactReaction(struct SceneActorBehaviorContactView *,
                                             struct SceneActorBehaviorContactView *,
                                             struct RoomActor *);
void Centipede_EnterHitReaction(struct ChaseActor *);
void CentipedeBody_GetDirectionFrame(u16 direction, s32 *row, s32 *mirrored);
void CentipedeBody_ResetDirectionalAnimations(struct TentacleBody *body, s32 kind);
void CentipedeBody_RefreshDirectionalAnimations(struct TentacleBody *body, s32 kind);
void Centipede_AssignSegmentPhases(void *);
void Centipede_UpdateReappear(struct ChaseActor *s);
void Centipede_ResetAtSavedPosition(struct ChaseActor *);
void SceneActorPalette_ClearCompletedTransitions(void);
void CentipedeBody_RestartSegmentAnimations(struct TentacleBody *body, s32 kind, s32 row, s32 mirrored);
void CentipedeBody_UpdateSpreadRelease(struct ChaseActor *actor, s32 frame);
void CentipedeBody_UpdateChargeSpread(struct ChaseActor *actor, s32 frame);
void Centipede_SwaySegments(struct ChaseActor *actor, s32 magnitude, s32 angleStep, s32 mode);
void CentipedeBody_BeginDirectedAttack(struct ChaseActor *actor);
void CentipedeBody_UpdateAttackRecovery(struct ChaseActor *actor, s32 frame);
void SceneActor_AimArcAtPlayer(void *);
void CentipedeBody_OnAttackCollision(u8 *unused, struct ContactCollider *obj,
                                     struct ChaseActor *ctx);
void CentipedeBody_OnBodyContact(struct SceneActorBehaviorContactView *source,
                                 struct SceneActorBehaviorContactView *destination,
                                 struct ChaseActor *actor);
void CentipedeBody_UpdateAttackWindup(struct ChaseActor *actor);
void CentipedeBody_ResetDirectionalPose(struct ChaseActor *actor);
void CentipedeBody_OnIdleState(void);
void CentipedeBody_UpdateInactiveState(void);
void CentipedeBody_UpdateTimedAction(struct ChaseActor *p, s32 time);
void CentipedeBody_UpdateHiddenTransition(struct ChaseActor *s, s32 arg, u32 unused);
void CentipedeBody_UpdateAnimationEleven(struct ChaseActor *p);
void CentipedeBody_UpdateSpreadWindup(struct ChaseActor *actor);
void CentipedeBody_UpdateSpreadPreparation(struct ChaseActor *actor);

static inline void CentipedeBody_SelectAnimation(struct RoomActor *actor, u32 selection,
                                                 u32 variant, u32 flags)
{
    u32 force;
    if (flags & 0x10) {
        force = 0x10;
        flags &= ~0x10;
    } else
        force = 0;
    if (!actor->drawableKind) {
        struct SceneActorAnimationSequenceDrawable *drawable;
        actor->animationIndex = selection;
        drawable = actor->drawable;
        Anim_SetSequence(&drawable->sequence, (void *)drawable->resource, (u16)selection,
                         (u8)variant, (u8)flags);
    } else {
        struct AnimSprite *tile =
            &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile;
        selection += variant;
        if (!force && actor->animationIndex == selection && !actor->restart) {
            if (flags == 1 && (tile->flags & 4))
                return;
            if (flags == 0 && !(tile->flags & 4))
                return;
        }
        actor->animationIndex = selection;
        {
            u32 mask = 4;
            u32 mode;
            if (flags & mask)
                mode = 6;
            else
                mode = 4;
            Anim_SetKeyframes(&((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile,
                              actor->drawable, (u16)selection, 2, (u16)mode);
            flags &= 1;
            if (flags)
                tile->flags |= mask;
            else
                tile->flags &= ~4;
        }
    }
    actor->restart = 0;
}
#endif
