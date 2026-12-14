#ifndef GUARD_CROW_H

#define GUARD_CROW_H

#include "scene/actor/scene_actor_reset.h"

#include "npc/manager/scene_actor_animation.h"

#include "scene/actor/scene_actor_control_phase.h"

#include "scene/motion/scene_actor_chase_reaction.h"

#include "scene/actor/scene_actor_control_motion.h"

#include "scene/motion/scene_actor_terrain.h"

#include "scene/motion/scene_actor_availability.h"

#include "scene/motion/scene_actor_motion.h"

#include "scene/motion/scene_actor_route.h"

#include "ui/title/actor_animation_controller.h"

#include "engine/video/display_sequence.h"

#include "engine/engine.h"

#include "scene/actor/scene_actor_behavior.h"
#include "link/session/room_actor.h"

/* The Crow (MONSTER_CATEGORY_CROW): a bird that stands and pecks on the ground, takes off
 * when it notices the player (or on script command 6), then circles the player and dives at
 * them (docs/subsystems/monsters.md, "Crow"). A registry monster: RoomActor plus the members
 * below (0x43C bytes). The variant is RoomActor.paletteOffset (keyword 'C'); variant 1
 * flies straight for less time and turns every 2 frames instead of 4. */

/* Crow.flags. */
enum CrowFlag {
    /* Cleared with the attack collider's disable bit (Crow_EnableAttackCollider); nothing in
     * the Crow sets it. */
    CROW_FLAG_UNUSED_1 = 0x1,
    /* Set by Crow_StopAtRaisedTerrain when the next step would enter higher ground: the
     * motion is zeroed and a dive pulls up (Crow_Dive). */
    CROW_FLAG_BLOCKED = 0x2,
    /* Keyword 'P' fifth value: the crow stays on the ground, still and without pecking,
     * until script command 6 (Crow_ScriptTakeOff) clears it. */
    CROW_FLAG_WAIT_FOR_SCRIPT = 0x4,
};

/* State 0, phase 0 (RoomActor.actionCallbacks = sCrowActionHandlers). */
enum CrowAction {
    CROW_ACTION_WAIT_ON_GROUND = 0, /* Crow_WaitOnGround: stand and peck, then hop */
    CROW_ACTION_CIRCLE = 1,         /* Crow_SteerAroundPlayer: circle, line up a dive */
    CROW_ACTION_HOP = 2,            /* Crow_HopWithinHomeCell: one hop inside the home cell */
    CROW_ACTION_TAKE_OFF = 3,       /* Crow_TakeOff: the take-off animation, then a dive */
    CROW_ACTION_FLY_STRAIGHT = 4,   /* Crow_FlyStraight: fly ahead, then circle again */
};

/* State 0, phase 2 (RoomActor.behaviorCallbacks = sCrowBehaviorHandlers): the dive. */
enum CrowBehavior {
    CROW_BEHAVIOR_RISE_BEFORE_DIVE = 0, /* Crow_RiseBeforeDive */
    CROW_BEHAVIOR_DIVE = 1,             /* Crow_Dive */
    CROW_BEHAVIOR_CLIMB = 2,            /* Crow_ClimbAfterDive */
};

/* The kind argument of SceneActorChase_SetControl for the Crow's controls. */
enum CrowControlKind {
    CROW_CONTROL_STAND = 0,        /* onStanding, Crow_PlayStandingAnimation */
    CROW_CONTROL_FLY = 1,          /* onAlternateEntry, Crow_PlayFlightAnimation */
    CROW_CONTROL_TURN = 2,         /* onEntry, Crow_PlayTurnAnimation */
    CROW_CONTROL_TAKE_OFF = 0x23,  /* Crow_PlayTakeOffAnimation */
    CROW_CONTROL_DIVE = 0x25,      /* Crow_PlayDiveAnimation */
    CROW_CONTROL_RISE = 0x26,      /* Crow_PlayRiseAnimation */
};

/* Animation profile slots (SceneActorAnimation_SelectDirectionalEntry, profile 0x13). */
enum CrowAnimationSlot {
    CROW_ANIMATION_STAND = 0,
    CROW_ANIMATION_FLY = 1,
    CROW_ANIMATION_TURN = 2, /* the profile entry Crow_PlayTurnAnimation and the dive pose use */
    CROW_ANIMATION_HIT = 3,
    CROW_ANIMATION_DEFEAT = 10,
    CROW_ANIMATION_FLAP = 14, /* one wing beat: the take-off repeats it, the rise holds it */
    CROW_ANIMATION_PECK = 15,
    CROW_ANIMATION_TAKE_OFF = 16,
};

/* Height the crow flies at above the ground (Crow_UpdateHeight, Crow_ClimbAfterDive). */
#define CROW_FLIGHT_HEIGHT 0x118

struct Crow {
    struct RoomActor base;
    u32 flags;         /* enum CrowFlag */
    u8 takeOffFlaps;   /* wing beats played by Crow_PlayTakeOffAnimation (ends at 5) */
    u8 diveSpeed;      /* keyword 'P' third value (at least 26): dive speed; the pull-up is twice it */
    u16 circleTime;    /* keyword 'P' fourth value plus 0-63: frames of circling before a dive may start */
    u8 speed;          /* keyword 'P' second value: flight speed */
    u8 turnDelay;      /* frames until the next heading step while circling (4, or 2 for variant 1) */
    u16 groundHeight;  /* ground height under the keyword 'p' position */
    u32 circleRange;   /* keyword 'P' first value, squared: inside it the crow circles sideways */
    u8 lineUpTurns;    /* heading steps spent lining up a dive; past 20 it flies straight instead */
    u8 unknown3E5[3];
    u16 homeCell, heightOffset; /* terrain cell and height of the keyword 'p' position */
    u8 bobPhase;       /* sine index of the take-off rise; restarted by a dive and a hit */
    u8 groundWaitTime; /* frames on the ground before a hop (20-147; each peck adds 40) */
    u8 field3EE, field3EF; /* only zeroed (Crow_ResetGroundState) */
    /* .position: where the player stood when the dive began (its target). */
    struct SceneActorMotionSubject curveSubject;
    u8 unknown404[0x18];
    /* Zeroed with velocity on a reset; nothing in the Crow reads them (the Lun keeps its curve
     * in the same slots). */
    struct ContactPosition curveStart, curveEnd;
    struct ContactPosition velocity; /* the hop's or the dive's motion per frame; .y also the rise */
    struct ContactPosition storedPosition; /* the keyword 'p' position, restored on a reset */
};

void SceneActorControl_OnIdle(u8 *);

void Crow_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *ctx);

void Crow_OnBodyContact(struct SceneActorBehaviorContactView *source,
                        struct SceneActorBehaviorContactView *destination,
                        struct ChaseActor *actor);

void Crow_PlayFlightAnimation(struct ChaseActor *p);

void Crow_PlayStandingAnimation(struct ChaseActor *actor, s32 tick);

void Crow_PlayTakeOffAnimation(struct ChaseActor *actor);

void Crow_PlayTurnAnimation(struct ChaseActor *actor);

void Crow_PlayDiveAnimation(struct ChaseActor *actor);

void Crow_PlayRiseAnimation(struct ChaseActor *p);

void Crow_RecoverFromDisplacement(struct ChaseActor *actor, s32 elapsed);

void Crow_UpdateDefeat(struct ChaseActor *actor, s32 frame);

void Crow_HopWithinHomeCell(struct ChaseActor *actor);

void Crow_SteerAroundPlayer(struct ChaseActor *actor);

void Crow_WaitOnGround(struct ChaseActor *actor);

void Crow_TakeOff(struct ChaseActor *s);

void Crow_FlyStraight(struct ChaseActor *actor);

void Crow_InstallActionTable(struct ChaseActor *p);

void Crow_ScriptTakeOff(struct ChaseActor *s);

void Crow_ResetGroundState(struct ChaseActor *actor);

void Crow_UpdateHeight(struct ChaseActor *actor);

void Crow_InitColliders(u8 *p);

u32 Crow_GetRouteSpeed(struct ChaseActor *p);

void Crow_InitProfile(struct ChaseActor *p);

void Crow_EnableAttackCollider(struct ChaseActor *s);

void Crow_GetDirectionalFrameAndFlip(u16 a, s32 *b, s32 *c);

void Crow_StopAtRaisedTerrain(struct ChaseActor *actor);

void Crow_PlayAnimationCue(struct ChaseActor *p);

s32 Crow_TryNoticePlayer(struct ChaseActor *s);

void Crow_TakeOffOnNotice(struct ChaseActor *s);

void Crow_ReadSpawnScript(void *input);

u32 Crow_PreUpdate(struct ChaseActor *actor);

u32 Crow_PostUpdate(struct ChaseActor *actor);

void Crow_RiseBeforeDive(struct ChaseActor *actor);

void Crow_Dive(struct ChaseActor *actor);

void Crow_ClimbAfterDive(struct ChaseActor *s);

void Crow_InstallBehaviorTable(struct ChaseActor *p);

u32 Crow_OnUpdate(struct ChaseActor *p);

u32 Crow_Update(struct ChaseActor *p);

u32 Crow_Destroy(struct ChaseActor *s);

s32 Crow_Init(void *object);

void Crow_Create(void);

#endif
