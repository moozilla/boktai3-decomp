#ifndef GUARD_SLIME_H
#define GUARD_SLIME_H

#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/motion/scene_actor_availability.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_motion.h"
#include "link/session/room_actor.h"

/* RoomActor.paletteOffset of a Slime: script keyword 'C', the color variant; the palette is
 * bank 0xCC + offset. Colors read from those palette banks in the emulator; the Monster Book
 * entry follows the variant (Bestiary_GetEntryForActor: 1 GREEN SLIME, 2 PURPLE, 4 RED, 5 BLUE;
 * 0 and 3 have no entry). Only the gray Slime behaves differently: it spits blobs when hit and
 * its contacts carry a random hit-flag set (Slime_RollGrayHitFlags). */
enum SlimeColor {
    SLIME_COLOR_YELLOW = 0,
    SLIME_COLOR_GREEN = 1,
    SLIME_COLOR_PURPLE = 2,
    SLIME_COLOR_GRAY = 3, /* gray-silver; no Monster Book entry */
    SLIME_COLOR_RED = 4,
    SLIME_COLOR_BLUE = 5,
};

/* The two hit-flag sets a gray Slime's attack contact and blobs carry, rolled per hit
 * (Slime_RollGrayHitFlags: 180 of 256 rolls the common set). They are ContactCollider
 * reactionFlags values; what the bits do to the player is not named yet. */
enum {
    SLIME_GRAY_HIT_FLAGS_COMMON = 0x400008,
    SLIME_GRAY_HIT_FLAGS_RARE = 0x200004,
};

/* Slime.flags. */
enum SlimeFlag {
    SLIME_FLAG_FOUND_TARGET = 0x4, /* the find script ran (Slime_AlertRunFindScript); never read */
    /* A split piece: spawned by a split script with keyword 'j', or the Slime that split
     * (Slime_Split). It counts as weakened: it chases and charges a leap at any health. */
    SLIME_FLAG_SPLIT = 0x8,
    SLIME_FLAG_LANDING_SOUND =
        0x10, /* play sound 0x3C2 on the next landing (Slime_PlayPendingSound) */
};

/* RoomActor.reactionFlags bits the Slime requests; the shared code consumes most of them. */
enum SlimeReactionRequest {
    SLIME_REQUEST_SMALL_SHAKE =
        0x10, /* jiggle the sprite by up to 10 (SceneActorPlacement_ConsumeShakeFlags) */
    SLIME_REQUEST_SHAKE = 0x20, /* jiggle it by up to 16 */
    SLIME_REQUEST_CHASE = 0x80, /* the shared dispatch calls reactionGate (Slime_FollowPlayer) */
    SLIME_REQUEST_WAIT = 0x100, /* Slime_ConsumeWaitRequest starts the wait */
    SLIME_REQUESTS_PURSUIT = 0x980, /* the set the shared code also clears together */
};

/* Control kinds (second argument of SceneActorChase_SetControl) of the Slime's controls. */
enum SlimeControlKind {
    SLIME_CONTROL_STAND = 0,         /* onStanding: Slime_Jiggle */
    SLIME_CONTROL_IDLE = 0x10,       /* SceneActorControl_OnIdle, the shared resting control */
    SLIME_CONTROL_KNOCKBACK = 0x12,  /* onReaction: Slime_UpdateKnockback */
    SLIME_CONTROL_WAIT_LOOP = 0x22,  /* Slime_PlayWaitAtRandomSpeed */
    SLIME_CONTROL_WAIT_PLAY = 0x23,  /* Slime_PlayWaitAnimation */
    SLIME_CONTROL_WAIT_HOLD = 0x24,  /* Slime_HoldWait */
    SLIME_CONTROL_WAIT_BEGIN = 0x26, /* Slime_BeginWait */
    SLIME_CONTROL_WAIT_END = 0x27,   /* Slime_EndWait */
    SLIME_CONTROL_IDLE_LOOP =
        0x29, /* Slime_PlayIdleLoop: reached only from an unreferenced control */
    SLIME_CONTROL_LEAP_SHAKE = 0x2A, /* Slime_ShakeBeforeLeap */
    SLIME_CONTROL_LEAP = 0x2B,       /* Slime_UpdateLeap */
    SLIME_CONTROL_LEAP_LAND = 0x2C,  /* Slime_LandFromLeap */
};

/* The Slime's action table (sSlimeActionHandlers, state 0 phase 0, by behavior): the shared
 * route handlers except these three. */
enum SlimeAction {
    SLIME_ACTION_STAND = 0,            /* Slime_Stand */
    SLIME_ACTION_WANDER = 2,           /* Slime_Wander */
    SLIME_ACTION_WAIT_WHILE_NEAR = 15, /* Slime_WaitWhileTargetNear */
};

#define SLIME_LAUNCH_THRESHOLD 600 /* launchCharge needed for a leap (Slime_Init) */

/* The Slime (category 0x16, MONSTER_CATEGORY_SLIME): a RoomActor class with no chase group. */
struct Slime {
    struct RoomActor base;
    /* Builds toward a leap at the player: +1 each frame a weakened Slime has its target in
     * reach (Slime_CheckTargetInReach), +80 per hit (Slime_OnHit); reset when the leap starts. */
    u16 launchCharge;
    u16 launchThreshold; /* SLIME_LAUNCH_THRESHOLD; Slime_FollowPlayer leaps at or above it */
    u16 previousGround;  /* groundHeight of the last frame (Slime_CheckRisingGround) */
    u16 halfHealth;      /* starting health / 2: below it the Slime is weakened */
    u8 unknown3DC[4];
    struct SceneActorMotionSubject
        wanderTarget; /* where Slime_Wander heads; the player while chasing */
    u8 unknown3F4[0x10];
    u16 splitScript, splitParameter; /* keyword 's' (Slime_ReadSplitScript, Slime_Split) */
    u16 waitTimer;                   /* frames left of a wait (Slime_HoldWait) */
    u16 flags;                       /* enum SlimeFlag */
};

void SceneActorControl_OnIdle(u8 *);
void Slime_ApplyBodyHit(struct ContactCollider *target, struct ContactCollider *info,
                        struct ChaseActor *actor);
void Slime_ResolveBodyContact(struct ContactCollider *contact, void *other,
                              struct ChaseActor *actor);
void Slime_ResetAnimation(struct ChaseActor *actor);
void Slime_PlayIdleLoop(struct ChaseActor *actor);
void Slime_Jiggle(struct ChaseActor *actor);
void Slime_BeginWait(struct ChaseActor *actor);
void Slime_EndWait(struct ChaseActor *actor);
void Slime_PlayWaitAtRandomSpeed(struct ChaseActor *actor);
void Slime_PlayWaitAnimation(struct ChaseActor *actor);
void Slime_HoldWait(struct ChaseActor *actor);
void Slime_EndIdleLoop(struct ChaseActor *p);
void Slime_OnUnusedControlEvent(void);
void Slime_UpdateKnockback(struct ChaseActor *actor);
void Slime_ShakeBeforeLeap(struct ChaseActor *actor, s32 elapsed);
void Slime_UpdateLeap(struct ChaseActor *actor);
void Slime_LandFromLeap(struct ChaseActor *actor);
void Slime_RunDefeatScript(struct ChaseActor *actor, s32 frame);
void Slime_AlertRunFindScript(struct ChaseActor *obj);
void Slime_InstallAlertHandlers(struct ChaseActor *actor);
void Slime_Wander(struct ChaseActor *actor);
void Slime_Stand(struct ChaseActor *actor);
void Slime_WaitWhileTargetNear(struct ChaseActor *actor);
void Slime_InstallActionHandlers(struct ChaseActor *actor);
void Slime_InitColliders(struct ChaseActor *actor);
void Slime_ResetIdlePlayback(struct ChaseActor *actor);
void Slime_OnUnusedEvent(void);
void Slime_InitProfile(struct ChaseActor *actor);
s32 Slime_GetAnimationMovePulse(struct ChaseActor *actor);
void Slime_SelectWanderTarget(struct ChaseActor *actor, u32 direction);
u32 Slime_CheckTargetInReach(struct ChaseActor *actor);
void Slime_FollowPlayer(struct ChaseActor *actor);
void Slime_OnInterrupt(struct ChaseActor *actor);
void Slime_ReadSplitScript(struct ChaseActor *actor);
void Slime_Split(struct ChaseActor *actor);
u32 Slime_RollGrayHitFlags(struct ChaseActor *actor);
void Slime_EmitDeathDebris(struct ChaseActor *actor);
void Slime_EmitTargetedReactionBurst(struct ChaseActor *input);
void Slime_EmitScatteredReactionBurst(struct ChaseActor *input);
void Slime_PlayPendingSound(struct ChaseActor *actor);
void Slime_TakeCrushHit(struct ChaseActor *actor);
u32 Slime_OnHit(struct ChaseActor *actor);
u32 Slime_ConsumeWaitRequest(struct ChaseActor *actor);
s32 Slime_CheckRisingGround(struct Slime *slime);
u32 Slime_OnUpdate(struct ChaseActor *actor);
u32 Slime_Update(struct ChaseActor *actor);
u32 Slime_Destroy(struct ChaseActor *actor);
s32 Slime_Init(void *object);
void Slime_Create(void);

#endif
