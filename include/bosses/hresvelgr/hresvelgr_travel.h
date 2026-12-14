#ifndef GUARD_HRESVELGR_TRAVEL_H
#define GUARD_HRESVELGR_TRAVEL_H

#include "engine/math/scene_vec.h"
#include "engine/task.h"
#include "bosses/boss_actor.h"
#include "scene/actor/scene_actor_components.h"
#include "bosses/hresvelgr/boss_action_state.h"
#include "engine/video/anim_sprite.h"
#include "scene/collision/contact_collider.h"
#include "scene/motion/scene_facing.h"

#define HRESVELGR_ANIMATION_COUNT 39 /* animations 1 and up are real */

/* base.actionAnimation / actionState: the moves of sHresvelgrReactionHandlers
 * (Hresvelgr_ApplyRequestedAction). Named after their handlers; confidence=low. */
enum HresvelgrMove {
    HRESVELGR_MOVE_NONE,
    HRESVELGR_MOVE_TARGET_MOTION,         /* Hresvelgr_UpdateTargetMotion */
    HRESVELGR_MOVE_ALTERNATING_MOTION,    /* Hresvelgr_UpdateAlternatingMotion */
    HRESVELGR_MOVE_DIRECTIONAL,           /* Hresvelgr_MoveDirectionalAnimation */
    HRESVELGR_MOVE_RECOIL_BURST,          /* Hresvelgr_UpdateRecoilBurstPhase */
    HRESVELGR_MOVE_BURST,                 /* Hresvelgr_UpdateBurstPhase */
    HRESVELGR_MOVE_ADJACENT_RECOIL_BURST, /* Hresvelgr_UpdateAdjacentRecoilBurstPhase */
    HRESVELGR_MOVE_ADJACENT_BURST,        /* Hresvelgr_UpdateAdjacentBurstPhase */
    HRESVELGR_MOVE_RANDOM_BURST,          /* Hresvelgr_UpdateRandomBurstPhase */
    HRESVELGR_MOVE_ADJACENT_RANDOM_BURST, /* Hresvelgr_UpdateAdjacentRandomBurstPhase */
    HRESVELGR_MOVE_RANDOM_VOLLEY,         /* Hresvelgr_UpdateRandomVolleyPhase */
    HRESVELGR_MOVE_ALTERNATING_VOLLEY,    /* Hresvelgr_UpdateAlternatingVolley */
    HRESVELGR_MOVE_RECOVERY,              /* Hresvelgr_UpdateRecoveryPhase */
    HRESVELGR_MOVE_FACING_ACTION,         /* Hresvelgr_UpdateFacingActionPhase */
    HRESVELGR_MOVE_SIDE_TARGET,           /* Hresvelgr_PlaySideTargetSequence */
    HRESVELGR_MOVE_TARGET_SEQUENCE,       /* Hresvelgr_MoveTargetSequence */
    HRESVELGR_MOVE_TURNING_CHARGE,        /* Hresvelgr_UpdateTurningCharge */
    HRESVELGR_MOVE_PLAYER_RELEASE,        /* Hresvelgr_UpdatePlayerRelease: Shrike Drop's slam */
    HRESVELGR_MOVE_BOUNDARY_SEQUENCE,     /* Hresvelgr_MoveBoundarySequence */
    HRESVELGR_MOVE_DELAYED_REPOSITION,    /* Hresvelgr_PlayDelayedReposition */
    HRESVELGR_MOVE_ALTERNATING_ORBIT,     /* Hresvelgr_UpdateAlternatingOrbit */
    HRESVELGR_MOVE_ASCENT,                /* Hresvelgr_PlayAscentSequence */
    HRESVELGR_MOVE_BOUNDARY_BARRAGE,      /* Hresvelgr_UpdateBoundaryBarrage */
    HRESVELGR_MOVE_DESCENT,               /* Hresvelgr_PlayDescent */
    HRESVELGR_MOVE_TARGETED_TRAVEL,       /* Hresvelgr_PlayTargetedTravel */
    HRESVELGR_MOVE_NEAREST_POINT_TRAVEL,  /* Hresvelgr_PlayNearestPointTravel */
    HRESVELGR_MOVE_GROUND_SLAM,           /* Hresvelgr_UpdateGroundSlam */
    HRESVELGR_MOVE_HAZARD_VISIT,          /* Hresvelgr_UpdateHazardVisit: the Solar Roots */
    HRESVELGR_MOVE_HOLD_STILL,            /* Hresvelgr_MoveHoldStill */
    HRESVELGR_MOVE_REST,                  /* Hresvelgr_BeginRestAnimation */
    HRESVELGR_MOVE_RANDOM_ANIMATION,      /* Hresvelgr_UpdateRandomAnimation */
    HRESVELGR_MOVE_RISING_PROJECTILE,     /* Hresvelgr_UpdateRisingProjectile */
    HRESVELGR_MOVE_MOTION_PHASE,          /* Hresvelgr_UpdateMotionPhase */
    HRESVELGR_MOVE_RANDOM_MOTION_BURST,   /* Hresvelgr_EmitRandomMotionBurst */
    HRESVELGR_MOVE_FLINCH,             /* Hresvelgr_UpdateFlinch: knocked back after flinchDamage */
    HRESVELGR_MOVE_TIMED_POSE,         /* Hresvelgr_UpdateTimedPose */
    HRESVELGR_MOVE_COLLISION_REACTION, /* Hresvelgr_MoveCollisionReaction */
    HRESVELGR_MOVE_FLAGGED_MOTION_BURST, /* Hresvelgr_UpdateFlaggedMotionBurst */
    HRESVELGR_MOVE_DEFEAT,               /* Hresvelgr_PlayDefeatSequence */
};

/* actionPhase in active mode: the behaviors of sHresvelgrPrimaryBehaviorHandlers
 * (Hresvelgr_UpdatePrimaryBehavior), named after their handlers. */
enum HresvelgrBehavior {
    HRESVELGR_BEHAVIOR_HOVER_UNTIL_FACING,     /* Hresvelgr_UpdateHoverUntilFacing */
    HRESVELGR_BEHAVIOR_ALTERNATING_HOVER,      /* Hresvelgr_UpdateAlternatingHover */
    HRESVELGR_BEHAVIOR_TRAVEL_VOLLEY,          /* Hresvelgr_UpdateTravelVolley */
    HRESVELGR_BEHAVIOR_TRAVEL_BURST_SEQUENCE,  /* Hresvelgr_UpdateTravelBurstSequence */
    HRESVELGR_BEHAVIOR_TERRAIN_MANEUVER,       /* Hresvelgr_UpdateTerrainManeuver */
    HRESVELGR_BEHAVIOR_REPEATED_TRAVEL_VOLLEY, /* Hresvelgr_UpdateRepeatedTravelVolley */
    HRESVELGR_BEHAVIOR_ASCENT_BARRAGE,         /* Hresvelgr_UpdateAscentBarrage */
    HRESVELGR_BEHAVIOR_TETHER_SEQUENCE,        /* Hresvelgr_UpdateTetherSequence */
    HRESVELGR_BEHAVIOR_REPEATED_CHARGE,        /* Hresvelgr_UpdateRepeatedCharge */
    HRESVELGR_BEHAVIOR_OPENING_ATTACK_CYCLE,   /* Hresvelgr_UpdateOpeningAttackCycle */
    HRESVELGR_BEHAVIOR_ATTACK_CYCLE,           /* Hresvelgr_UpdateAttackCycle */
    HRESVELGR_BEHAVIOR_HAZARD_VISIT,           /* Hresvelgr_UpdateHazardVisitBehavior */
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

/* base.stepFlags: requests for the rest of this frame, cleared before each behavior step
 * (Hresvelgr_UpdateBehaviorMode). Measured in the full battle and the Dark Fang fight: COUNTER in
 * behavior HRESVELGR_BEHAVIOR_ATTACK_CYCLE during moves TARGET_SEQUENCE and DIRECTIONAL,
 * CENTER_CAMERA with it during DIRECTIONAL and during COLLISION_REACTION. */
enum HresvelgrStepFlags {
    /* Hresvelgr_UpdateRestart has put back the saved move: Hresvelgr_RunStateCallback marks it
     * finished for this frame instead of running it. */
    HRESVELGR_STEP_SKIP_MOVE = 1,
    /* A hit whose statRewardFlags are exactly 16 sets action flag 0x04000000 instead of doing
     * damage (Hresvelgr_ApplyContactDamage); the attack cycles answer it with the turning
     * charge. */
    HRESVELGR_STEP_COUNTER = 2,
    /* With action flag 0x200000, camera slot 8 is put on the boss itself instead of between
     * the player and the boss (Hresvelgr_UpdateCollisionPresentation). */
    HRESVELGR_STEP_CENTER_CAMERA = 4,
};

/* The Hresvelgr boss: one task block (Hresvelgr_Create), registered as boss slot 1 and kept in
 * gHresvelgr. The first 0x174 bytes are the boss base (struct BossActor, bosses/boss_actor.h),
 * run by the shared boss code in src/scene/actor/scene_actors.c. How Hresvelgr uses its members:
 *  - base.body: direction (0x51) is the facing (Hresvelgr_SetHeading), motion (0x5C) the
 *    velocity;
 *  - base.callbackFrame: frames in the current move (read by the travel phases);
 *  - base.actionFlags: per-frame bits (1 flinch, 2 defeated, 4 and 8 colliders off);
 *  - base.stepFlags: enum HresvelgrStepFlags, cleared before each behavior step;
 *  - base.actionAnimation / actionState: enum HresvelgrMove;
 *  - base.actionMode, actionIndex, actionPhase: the behavior (enum HresvelgrBehavior in active
 *    mode);
 *  - base.effectTimer: its low byte is the sway angle, a sine index
 *    (Hresvelgr_UpdateAnimationAndTargets);
 *  - base.eventArguments: the script's event arguments (keyword 'A').
 * Past 0x174 the layout is Hresvelgr's own. */
struct HresvelgrTravelActor {
    struct BossActor base;
    struct AnimSpriteResource animationData;
    struct AnimSprite animation;
    struct ContactCollider attackCollider, bodyColliders[2];
    struct BossActionState action, behavior; /* 0x2F0, 0x300 */
    /* 0x310: frames of render shake: Hresvelgr_UpdateAnimationAndTargets jitters the sprite
     * around the body while it counts down. Set 15 by a hit that throws debris
     * (Hresvelgr_ApplyContactDamage), 8 by Hresvelgr_StartMotionBurst (FLINCH,
     * RANDOM_MOTION_BURST, FLAGGED_MOTION_BURST) and 6 by Hresvelgr_MoveCollisionReaction;
     * measured 8 and 6. */
    u16 renderShake;
    s16 paletteRestoreTimer; /* 0x312: 10 after a hit; the normal palette returns at 0. */
    /* 0x314: set from the hitting collider's responseValue by the body colliders; counted
     * down by Hresvelgr_UpdateCollisionPresentation; no sunlight damage while set. */
    u16 invulnerabilityTimer;
    u16 verticalSway;
    /* 0x318: 60 frames after a flinch (Hresvelgr_UpdateRecoveryBurstThenResume): colliders off,
     * the sprite flickers; nonzero at the next behavior choice picks a post-flinch table. */
    u16 recoveryFrames;
    u16 sunlightCooldown; /* 0x31A: 60 frames between two sunlight hits. */
    /* 0x31C: the hits of this frame on the body collider (Hresvelgr_OnBodyContact) and the
     * lower body collider (Hresvelgr_OnSecondaryContact): damage (the hit's cost shifted
     * right by bodyDamageShift / lowerBodyDamageShift) and the hit's reaction flags.
     * Hresvelgr_ApplyContactDamage takes the body's, else the lower body's, and clears all
     * four. Named from the code only: in four recorded fights (full battle, slam loop, Dark
     * Fang, shot contact) neither callback ran; all his damage came from sunlight or the bite. */
    u16 bodyHitDamage, lowerBodyHitDamage;
    u16 bodyHitFlags, lowerBodyHitFlags;
    /* 0x324: damage taken since the last flinch; a hit that takes it past flinchThreshold sets
     * flag 1 (Hresvelgr_ApplyContactDamage), which starts HRESVELGR_MOVE_FLINCH. Cleared when
     * Hresvelgr_SelectNextBehavior starts a table over. */
    u16 flinchDamage;
    /* 0x326: requests for Hresvelgr_ApplyContactDamage, which clears them: debris (set by a
     * body hit), sparks (a hit with reaction flag 0x20) and a forced flinch (no writer
     * found). */
    u16 debrisPending;
    u8 sparksPending, flinchPending;
    u8 hitDirection; /* 0x32A: the heading of the last body hit */
    u8 side;
    /* 0x32C: which of the four behavior tables Hresvelgr_SelectNextBehavior walks
     * (enum HresvelgrBehaviorTable) and the position in it. */
    u16 behaviorTable, behaviorIndex;
    u16 chargeCount;
    u8 pad332[2];
    s16 turn; /* 0x334: signed heading change of the turning charge, chosen on contact. */
    u16 burstCount;
    struct ContactPosition shotOffsets[4];
    /* 0x358: script keyword 'a' first three values (default 50, 80, 60): the attack
     * collider's power, knockback power and invincibility frames
     * (Hresvelgr_InitializeCollider, Collider_SetAttackProperties). */
    s16 attackPower, attackKnockback, attackInvincibility;
    s16 shotCount, shotRange, shotSpeed; /* 0x35E: shot pool setup values */
    s16 effectCount, effectRange, effectLifetime;
    s16 projectileCount, projectileRange, projectileLifetime;
    s16 releaseHeight; /* 0x370: height passed to the released player's position request. */
    u16 backgroundState;
    s16 flinchThreshold; /* 0x374: script keyword 's' fourth value (default 100); see flinchDamage. */
    /* 0x376: script keyword 's' second and third values: a hit on the lower body or the body
     * does its cost shifted right by this much (also given to Collider_SetBodyProperties,
     * and the lower body's as SceneActors_SetHealthLimits's extra health). */
    s16 lowerBodyDamageShift, bodyDamageShift;
    /* 0x37A: script keyword 's' sixth value: hundredths added to the hitting player's
     * contact statistics on a body hit, after base.contactHundredths. */
    s16 hitContactHundredths;
    u16 playerCount;
    u16 unknown37E, unknown380;
    u8 cameraState;
    u8 behaviorFinished;
    void *savedCallback;
    u8 savedPhase, savedAnimation;
    /* 0x38A: speed of a travel to `target`: the distance / 40.8 (at least 2), so a straight
     * travel takes about 41 frames (Hresvelgr_SetTargetPosition, _RefreshTarget; measured
     * distance / speed 41-49 when set, arrival after 42-129 frames with the turning); also the
     * arrival radius of Hresvelgr_UpdateTravel. */
    u16 travelSpeed;
    struct ContactPosition bodyOffset;    /* 0x38C */
    struct ContactPosition bodyRotation;  /* 0x394 */
    struct ContactPosition target;        /* 0x39C */
    struct ContactPosition delta;         /* 0x3A4: applied to velocity by the motion phases. */
    struct ContactPosition savedPosition; /* 0x3AC */
    u8 scaledShadow[0x6C];
    void *hazards; /* 0x420: growth hazard list visited by Hresvelgr_UpdateHazardVisit. */
    u16 normalPalette[16][16]; /* 0x424: copied from bank 0x2F0 at initialization. */
    u8 pad624[0x704 - 0x624];
    u16 flashPalette[7][16]; /* 0x704: initialized to RGB555 gray. */
    s32 experienceReward;    /* 0x7E4: -E, awarded on defeat. */
};

typedef char HresvelgrTravelActorSizeCheck[sizeof(struct HresvelgrTravelActor) == 0x7E8 ? 1 : -1];

static inline void Hresvelgr_SetHeading(struct HresvelgrTravelActor *actor, u16 heading)
{
    actor->base.body.direction = heading;
    actor->base.animationFacing4 = SceneFacing_FourWay(actor->base.body.direction);
    actor->base.animationFacing8 = SceneFacing_EightWay(actor->base.body.direction);
}

/* Drop the hits of this frame (bodyHitDamage and the three after it). */
static inline void Hresvelgr_ClearPendingHits(struct HresvelgrTravelActor *actor)
{
    actor->bodyHitDamage = 0;
    actor->lowerBodyHitDamage = 0;
    actor->bodyHitFlags = 0;
    actor->lowerBodyHitFlags = 0;
}

static inline void Hresvelgr_SetTravelVector(struct ContactPosition *vector, s32 x, s32 y, s32 z)
{
    vector->x = x;
    vector->y = y;
    vector->z = z;
}

/* StateActor_ConsumeActionEntry on this type. */
static inline u8 Hresvelgr_ConsumeActionEntry(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionEnter) {
        actor->base.actionEnter = 0;
        actor->base.actionFinished = 0;
        return TRUE;
    }
    return FALSE;
}

static inline u8 Hresvelgr_EnterVulnerableBehavior(struct HresvelgrTravelActor *actor)
{
    actor->base.vulnerable = 1;
    return Hresvelgr_ConsumeActionEntry(actor);
}

static inline u32 Hresvelgr_TestFlags(const struct HresvelgrTravelActor *actor, u32 mask)
{
    return actor->base.actionFlags & mask;
}

static inline void Hresvelgr_SetFlags(struct HresvelgrTravelActor *actor, u32 flags)
{
    actor->base.actionFlags |= flags;
}

/* SceneActorState_SetAnimation on this type: request move ANIMATION (enum HresvelgrMove). */
static inline void Hresvelgr_SetActionAnimation(struct HresvelgrTravelActor *actor, u32 animation)
{
    actor->base.actionAnimation = animation;
}

/* Select an action (mode, index, phase) without restarting it. */
static inline void Hresvelgr_SetAction(struct HresvelgrTravelActor *actor, u32 mode, u32 index,
                                       u32 phase)
{
    actor->base.actionMode = mode;
    actor->base.actionIndex = index;
    actor->base.actionPhase = phase;
}

/* SceneActorState_StartAction on this type. */
static inline void Hresvelgr_StartAction(struct HresvelgrTravelActor *actor, u32 mode, u32 index,
                                         u32 phase)
{
    Hresvelgr_SetAction(actor, mode, index, phase);
    actor->base.actionTimer = 0;
    actor->base.actionEnter = 1;
}

/* Install a reaction callback and its state without restarting it. */
static inline void Hresvelgr_SetReaction(struct HresvelgrTravelActor *actor,
                                         void (*callback)(void *), int state)
{
    actor->base.actionState = state;
    actor->base.actionCallback = (void (*)(void *, int))callback;
}

/* SceneActorState_EnterAction on this type: hand the actor to move CALLBACK as move STATE
 * (enum HresvelgrMove), with its frame count and reaction phase reset. */
static inline void Hresvelgr_StartReaction(struct HresvelgrTravelActor *actor,
                                           void (*callback)(void *), int state)
{
    Hresvelgr_SetReaction(actor, callback, state);
    actor->base.callbackFrame = 0;
    actor->base.actionChanged = 1;
    actor->base.reactionPhase = 0;
    actor->base.reactionTimer = 0;
}

static inline void Hresvelgr_EnterPhase(struct HresvelgrTravelActor *actor, u32 phase)
{
    actor->base.reactionPhase = phase;
    actor->base.reactionTimer = 0;
}

s32 Hresvelgr_RefreshTarget(struct HresvelgrTravelActor *);

#endif
