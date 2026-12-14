#ifndef GUARD_HRESVELGR_TRAVEL_H
#define GUARD_HRESVELGR_TRAVEL_H

#include "engine/math/scene_vec.h"
#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"
#include "bosses/hresvelgr/boss_action_state.h"
#include "engine/video/anim_sprite.h"
#include "scene/collision/contact_collider.h"
#include "scene/motion/scene_facing.h"

#define HRESVELGR_ANIMATION_COUNT 39 /* animations 1 and up are real */

/* requestedAnimation / currentAnimation: the moves of sHresvelgrReactionHandlers
 * (Hresvelgr_ApplyRequestedAction). Named after their handlers; confidence=low. */
enum HresvelgrMove {
    HRESVELGR_MOVE_NONE,
    HRESVELGR_MOVE_TARGET_MOTION,            /* Hresvelgr_UpdateTargetMotion */
    HRESVELGR_MOVE_ALTERNATING_MOTION,       /* Hresvelgr_UpdateAlternatingMotion */
    HRESVELGR_MOVE_DIRECTIONAL,              /* Hresvelgr_MoveDirectionalAnimation */
    HRESVELGR_MOVE_RECOIL_BURST,             /* Hresvelgr_UpdateRecoilBurstPhase */
    HRESVELGR_MOVE_BURST,                    /* Hresvelgr_UpdateBurstPhase */
    HRESVELGR_MOVE_ADJACENT_RECOIL_BURST,    /* Hresvelgr_UpdateAdjacentRecoilBurstPhase */
    HRESVELGR_MOVE_ADJACENT_BURST,           /* Hresvelgr_UpdateAdjacentBurstPhase */
    HRESVELGR_MOVE_RANDOM_BURST,             /* Hresvelgr_UpdateRandomBurstPhase */
    HRESVELGR_MOVE_ADJACENT_RANDOM_BURST,    /* Hresvelgr_UpdateAdjacentRandomBurstPhase */
    HRESVELGR_MOVE_RANDOM_VOLLEY,            /* Hresvelgr_UpdateRandomVolleyPhase */
    HRESVELGR_MOVE_ALTERNATING_VOLLEY,       /* Hresvelgr_UpdateAlternatingVolley */
    HRESVELGR_MOVE_RECOVERY,                 /* Hresvelgr_UpdateRecoveryPhase */
    HRESVELGR_MOVE_FACING_ACTION,            /* Hresvelgr_UpdateFacingActionPhase */
    HRESVELGR_MOVE_SIDE_TARGET,              /* Hresvelgr_PlaySideTargetSequence */
    HRESVELGR_MOVE_TARGET_SEQUENCE,          /* Hresvelgr_MoveTargetSequence */
    HRESVELGR_MOVE_TURNING_CHARGE,           /* Hresvelgr_UpdateTurningCharge */
    HRESVELGR_MOVE_PLAYER_RELEASE,           /* Hresvelgr_UpdatePlayerRelease: Shrike Drop's slam */
    HRESVELGR_MOVE_BOUNDARY_SEQUENCE,        /* Hresvelgr_MoveBoundarySequence */
    HRESVELGR_MOVE_DELAYED_REPOSITION,       /* Hresvelgr_PlayDelayedReposition */
    HRESVELGR_MOVE_ALTERNATING_ORBIT,        /* Hresvelgr_UpdateAlternatingOrbit */
    HRESVELGR_MOVE_ASCENT,                   /* Hresvelgr_PlayAscentSequence */
    HRESVELGR_MOVE_BOUNDARY_BARRAGE,         /* Hresvelgr_UpdateBoundaryBarrage */
    HRESVELGR_MOVE_DESCENT,                  /* Hresvelgr_PlayDescent */
    HRESVELGR_MOVE_TARGETED_TRAVEL,          /* Hresvelgr_PlayTargetedTravel */
    HRESVELGR_MOVE_NEAREST_POINT_TRAVEL,     /* Hresvelgr_PlayNearestPointTravel */
    HRESVELGR_MOVE_GROUND_SLAM,              /* Hresvelgr_UpdateGroundSlam */
    HRESVELGR_MOVE_HAZARD_VISIT,             /* Hresvelgr_UpdateHazardVisit: the Solar Roots */
    HRESVELGR_MOVE_HOLD_STILL,               /* Hresvelgr_MoveHoldStill */
    HRESVELGR_MOVE_REST,                     /* Hresvelgr_BeginRestAnimation */
    HRESVELGR_MOVE_RANDOM_ANIMATION,         /* Hresvelgr_UpdateRandomAnimation */
    HRESVELGR_MOVE_RISING_PROJECTILE,        /* Hresvelgr_UpdateRisingProjectile */
    HRESVELGR_MOVE_MOTION_PHASE,             /* Hresvelgr_UpdateMotionPhase */
    HRESVELGR_MOVE_RANDOM_MOTION_BURST,      /* Hresvelgr_EmitRandomMotionBurst */
    HRESVELGR_MOVE_FLINCH,                   /* Hresvelgr_UpdateFlinch: knocked back after flinchDamage */
    HRESVELGR_MOVE_TIMED_POSE,               /* Hresvelgr_UpdateTimedPose */
    HRESVELGR_MOVE_COLLISION_REACTION,       /* Hresvelgr_MoveCollisionReaction */
    HRESVELGR_MOVE_FLAGGED_MOTION_BURST,     /* Hresvelgr_UpdateFlaggedMotionBurst */
    HRESVELGR_MOVE_DEFEAT,                   /* Hresvelgr_PlayDefeatSequence */
};

/* actionPhase in active mode: the behaviors of sHresvelgrPrimaryBehaviorHandlers
 * (Hresvelgr_UpdatePrimaryBehavior), named after their handlers. */
enum HresvelgrBehavior {
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING,    /* Hresvelgr_UpdateHoverUntilFacing */
    HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,     /* Hresvelgr_UpdateAlternatingHover */
    HRESVELGR_BEHAVIOR_TRAVEL_VOLLEY,         /* Hresvelgr_UpdateTravelVolley */
    HRESVELGR_BEHAVIOR_TRAVEL_BURST_SEQUENCE, /* Hresvelgr_UpdateTravelBurstSequence */
    HRESVELGR_BEHAVIOR_TERRAIN_MANEUVER,      /* Hresvelgr_UpdateTerrainManeuver */
    HRESVELGR_BEHAVIOR_REPEATED_TRAVEL_VOLLEY, /* Hresvelgr_UpdateRepeatedTravelVolley */
    HRESVELGR_BEHAVIOR_ASCENT_BARRAGE,        /* Hresvelgr_UpdateAscentBarrage */
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,       /* Hresvelgr_UpdateTetherSequence */
    HRESVELGR_BEHAVIOR_REPEATED_CHARGE,       /* Hresvelgr_UpdateRepeatedCharge */
    HRESVELGR_BEHAVIOR_OPENING_ATTACK_CYCLE,  /* Hresvelgr_UpdateOpeningAttackCycle */
    HRESVELGR_BEHAVIOR_ATTACK_CYCLE,          /* Hresvelgr_UpdateAttackCycle */
    HRESVELGR_BEHAVIOR_HAZARD_VISIT,          /* Hresvelgr_UpdateHazardVisitBehavior */
};

/* behaviorTable: which list Hresvelgr_SelectNextBehavior walks. "Wounded" is below half
 * health; the post-flinch tables run once when recoveryFrames is still counting at the end of a
 * behavior, then hand back to the plain table. Measured in the full battle
 * (tools/portcov/recipes/pilot-hresvelgr-full-battle.json, notes/review/rv-boss-ratatosk-hresvelgr_2026-12-13.md). */
enum HresvelgrBehaviorTable {
    HRESVELGR_TABLE_HEALTHY,
    HRESVELGR_TABLE_WOUNDED,
    HRESVELGR_TABLE_HEALTHY_AFTER_FLINCH,
    HRESVELGR_TABLE_WOUNDED_AFTER_FLINCH,
};

struct HresvelgrTravelActor {
    struct Task task;
    /* 0x18: no reader or writer found (the same gap as Ratatosk's). */
    u8 unknown18[0x30];
    /* 0x48: the scene-actor framework's body; direction (0x51) is the facing, motion (0x5C)
     * the velocity. */
    struct SceneActorBody body;
    u32 tick; /* 0x90: frames in the current behavior (read by the travel phases). */
    s16 health, maxHealth; /* 0x94: SceneActors_SetHealthLimits. */
    u8 pad98[0x9A - 0x98];
    u8 vulnerable;
    u8 pad9B;
    u32 flags;
    u8 padA0, behaviorFlags;
    u8 phase, animationCompletions;
    u32 phaseFrame;
    u8 facing4, facing8, requestedAnimation, currentAnimation;
    u8 actionMode, actionIndex, actionPhase, finished;
    u8 actionEnter, changed, pulse;
    u8 padB3[0xBC - 0xB3];
    u32 contactFlags, contactAttributes;
    u32 actionTimer; /* 0xC4: StateActor actionTimer. */
    u32 targetDistance; /* 0xC8 */
    u8 targetHeading;
    u8 padCD[0xE4 - 0xCD];
    u8 swayAngle;
    u8 padE5[0xF0 - 0xE5];
    u32 eventScripts[4]; /* 0xF0 */
    void *actionCallback; /* 0x100: StateActor actionCallback. */
    void *callback;
    void *actionRequestCallback; /* 0x108 */
    struct Player *player;
    struct ContactPosition *origin;
    s8 savedHeading;
    u8 pad115[0x5F];
    struct AnimSpriteResource animationData;
    struct AnimSprite animation;
    struct ContactCollider attackCollider, bodyColliders[2];
    struct BossActionState action, behavior; /* 0x2F0, 0x300 */
    u16 reactionStage; /* 0x310: set 6 by Hresvelgr_MoveCollisionReaction (tentative). */
    s16 paletteRestoreTimer;
    u16 invulnerabilityTimer, verticalSway;
    /* 0x318: 60 frames after a flinch (Hresvelgr_UpdateRecoveryBurstThenResume): colliders off,
     * the sprite flickers; nonzero at the next behavior choice picks a post-flinch table. */
    u16 recoveryFrames;
    u8 pad31A[2];
    s16 motionX, motionY, motionZ, motionW;
    /* 0x324: damage taken since the last flinch; a hit that takes it past flinchThreshold sets
     * flag 1 (Hresvelgr_ApplyContactDamage), which starts HRESVELGR_MOVE_FLINCH. Cleared when
     * Hresvelgr_SelectNextBehavior starts a table over. */
    u16 flinchDamage;
    u8 pad326[5];
    u8 side;
    /* 0x32C: which of the four behavior tables Hresvelgr_SelectNextBehavior walks
     * (enum HresvelgrBehaviorTable) and the position in it. */
    u16 behaviorTable, behaviorIndex;
    u16 chargeCount;
    u8 pad332[2];
    s16 turn; /* 0x334: signed heading change of the turning charge, chosen on contact. */
    u16 burstCount;
    struct SceneVec shotOffsets[4];
    u16 unknown358, unknown35A, unknown35C;
    s16 shotCount, shotRange, shotSpeed; /* 0x35E: shot pool setup values */
    s16 effectCount, effectRange, effectLifetime;
    s16 projectileCount, projectileRange, projectileLifetime;
    s16 releaseHeight; /* 0x370: height passed to the released player's position request. */
    u16 backgroundState;
    u16 flinchThreshold; /* 0x374: script keyword 's' fourth value (default 100); see flinchDamage. */
    s16 lowerBodyDamage, bodyDamage;
    u16 unknown37A;
    u16 playerCount;
    u16 unknown37E, unknown380;
    u8 cameraState;
    u8 behaviorFinished;
    void *savedCallback;
    u8 savedPhase, savedAnimation;
    s16 travel;
    struct ContactPosition bodyOffset; /* 0x38C */
    struct SceneVec bodyRotation; /* 0x394 */
    struct ContactPosition target; /* 0x39C */
    struct ContactPosition delta; /* 0x3A4: applied to velocity by the motion phases. */
    struct ContactPosition savedPosition; /* 0x3AC */
    u8 scaledShadow[0x6C];
    void *hazards; /* 0x420: growth hazard list visited by Hresvelgr_UpdateHazardVisit. */
    u16 normalPalette[16][16]; /* 0x424: copied from bank 0x2F0 at initialization. */
    u8 pad624[0x704 - 0x624];
    u16 flashPalette[7][16]; /* 0x704: initialized to RGB555 gray. */
    s32 experienceReward; /* 0x7E4: -E, awarded on defeat. */
};

typedef char HresvelgrTravelActorSizeCheck[sizeof(struct HresvelgrTravelActor) == 0x7E8 ? 1 : -1];

static inline void Hresvelgr_SetHeading(struct HresvelgrTravelActor *actor, u16 heading)
{
    actor->body.direction = heading;
    actor->facing4 = SceneFacing_FourWay(actor->body.direction);
    actor->facing8 = SceneFacing_EightWay(actor->body.direction);
}

static inline void Hresvelgr_ClearMotion(struct HresvelgrTravelActor *actor)
{
    actor->motionX = 0;
    actor->motionY = 0;
    actor->motionZ = 0;
    actor->motionW = 0;
}

static inline void Hresvelgr_SetTravelVector(struct SceneVec *vector, s32 x, s32 y, s32 z)
{
    vector->x = x;
    vector->y = y;
    vector->z = z;
}

/* StateActor_ConsumeActionEntry on this type. */
static inline u8 Hresvelgr_ConsumeActionEntry(struct HresvelgrTravelActor *actor)
{
    if (actor->actionEnter) {
        actor->actionEnter = 0;
        actor->finished = 0;
        return TRUE;
    }
    return FALSE;
}

static inline u8 Hresvelgr_EnterVulnerableBehavior(struct HresvelgrTravelActor *actor)
{
    actor->vulnerable = 1;
    return Hresvelgr_ConsumeActionEntry(actor);
}

static inline u32 Hresvelgr_TestFlags(const struct HresvelgrTravelActor *actor, u32 mask)
{
    return actor->flags & mask;
}

static inline void Hresvelgr_SetFlags(struct HresvelgrTravelActor *actor, u32 flags)
{
    actor->flags |= flags;
}

/* SceneActorState_SetAnimation on this type: requestedAnimation is the StateActor's
 * actionAnimation (0xAA). */
static inline void Hresvelgr_SetActionAnimation(struct HresvelgrTravelActor *actor, u32 animation)
{
    actor->requestedAnimation = animation;
}

/* Select an action (mode, index, phase) without restarting it. */
static inline void Hresvelgr_SetAction(struct HresvelgrTravelActor *actor, u32 mode, u32 index,
                                       u32 phase)
{
    actor->actionMode = mode;
    actor->actionIndex = index;
    actor->actionPhase = phase;
}

/* SceneActorState_StartAction on this type. */
static inline void Hresvelgr_StartAction(struct HresvelgrTravelActor *actor, u32 mode, u32 index,
                                         u32 phase)
{
    Hresvelgr_SetAction(actor, mode, index, phase);
    actor->actionTimer = 0;
    actor->actionEnter = 1;
}

/* Install a reaction callback and its state without restarting it. */
static inline void Hresvelgr_SetReaction(struct HresvelgrTravelActor *actor,
                                         void (*callback)(void *), int state)
{
    actor->currentAnimation = state;
    actor->actionCallback = callback;
}

/* SceneActorState_EnterAction on this type: hand the actor to a reaction callback
 * as reaction state STATE (tick, currentAnimation, phase and phaseFrame are the
 * StateActor's callbackFrame, actionState, reactionPhase and reactionTimer). */
static inline void Hresvelgr_StartReaction(struct HresvelgrTravelActor *actor,
                                           void (*callback)(void *), int state)
{
    Hresvelgr_SetReaction(actor, callback, state);
    actor->tick = 0;
    actor->changed = 1;
    actor->phase = 0;
    actor->phaseFrame = 0;
}

static inline void Hresvelgr_EnterPhase(struct HresvelgrTravelActor *actor, u32 phase)
{
    actor->phase = phase;
    actor->phaseFrame = 0;
}

s32 Hresvelgr_RefreshTarget(struct HresvelgrTravelActor *);

#endif
