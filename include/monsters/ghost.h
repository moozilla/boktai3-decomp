#ifndef GUARD_GHOST_H

#define GUARD_GHOST_H

#include "engine/math/scene_vec.h"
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

/* The Ghost (actor CCD3, category MONSTER_CATEGORY_GHOST): a floating monster that flies
 * between the points of its route, swoops at the player, grabs and drains energy, and fades
 * out where the sun shines (docs/subsystems/monsters.md, "Ghost"). A RoomActor class without
 * the chase group: its own members start at 0x3D4. Its code still takes `struct ChaseActor *`
 * because the shared chase helpers do; it never touches the chase group's bytes. */

/* Ghost.flags. Ghost_Init builds them from the script; base.saved.privateFlags keeps the
 * initial set and Ghost_ResetMovementState restores it. */
enum GhostFlag {
    GHOST_FLAG_SWOOP_AWAY = 0x4, /* Ghost_Swoop flies away from the player, then idles; no
                                  * setter in this file (the saved flags only) */
    /* The Ghost noticed the player moving (Ghost_ReactToPlayerMovement) and is after them: it
     * circles them and swoops at each move; Ghost_TickGiveUpPursuit ends it when giveUpTimer
     * runs out (each swoop renews it). */
    GHOST_FLAG_PURSUING = 0x10,
    GHOST_FLAG_APPEARING = 0x20, /* fading in: Ghost_TickVisibilityTransition flickers, then shows */
    GHOST_FLAG_VANISHING = 0x40, /* fading out: the same, then hides */
    /* The Ghost holds the player: movementSpeedReduction is raised by 3 until
     * Ghost_EndPlayerSlowdown or Ghost_ReleasePlayer takes it back. */
    GHOST_FLAG_SLOWING_PLAYER = 0x80,
    GHOST_FLAG_WORLD_FLAG_LIGHT = 0x100, /* keyword 'g': world flag 0x20, not the sun, reveals it */
    GHOST_FLAG_ALWAYS_HIDDEN = 0x200,    /* keyword 'i': a scripted Ghost stays invisible */
};

/* base.behavior while state 0 phase 0 runs sGhostActionHandlers (Ghost_InstallActionTable). */
enum GhostAction {
    GHOST_ACTION_IDLE = 0,    /* Ghost_IdleThenWander: hover 60 frames, pick a route point */
    GHOST_ACTION_TURN = 1,    /* Ghost_TurnToDestination: drift while turning to face it */
    GHOST_ACTION_FLY = 2,     /* Ghost_FlyToDestination: fly the swaying curve to the point */
    GHOST_ACTION_RECOIL = 3,  /* Ghost_Recoil: thrown off the player, then wander */
    GHOST_ACTION_SWOOP = 4,   /* Ghost_Swoop: a nine-point curve onto (or away from) the player */
};

/* base.behavior while state 0 phase 2 runs sGhostBehaviorHandlers (Ghost_InstallBehaviorTable). */
enum GhostBehavior {
    GHOST_BEHAVIOR_DRAIN = 0,  /* Ghost_DrainPlayer: cling to the player and drain energy */
    GHOST_BEHAVIOR_CIRCLE = 1, /* Ghost_CirclePlayer: loop around the player, slowing each loop */
    GHOST_BEHAVIOR_CHASE = 2,  /* Ghost_ChasePlayer: the same, tighter and faster; entered
                                * after a hit (Ghost_UpdateHitStagger) */
};

/* base.behavior while state 0 phase 1 runs sGhostAltBehaviorHandlers (Ghost_InstallAlertTable). */
enum GhostAlert {
    GHOST_ALERT_APPROACH = 0, /* Ghost_ApproachPlayer */
    GHOST_ALERT_LOST = 1,     /* Ghost_WanderAfterLosingTarget */
};

/* Animation slots (SceneActorProfiles_GetEntryAddress, SceneActorAnimation_SelectDirectionalEntry). */
enum GhostAnimationSlot {
    GHOST_ANIM_STAND = 0,
    GHOST_ANIM_FLY = 1,
    GHOST_ANIM_DEFEAT = 10,
    GHOST_ANIM_WAIT = 11,
    GHOST_ANIM_RECOIL = 15,
};

/* The control kinds (SceneActorChase_SetControl's last argument) of the Ghost's own controls. */
enum GhostControlKind {
    GHOST_CONTROL_DRAIN = 0x23,  /* Ghost_UpdateDrainControl; Ghost_HoverAbovePlayer stops bobbing */
    GHOST_CONTROL_RECOIL = 0x24, /* Ghost_UpdateRecoilAnimation */
};

/* The Ghost's speeds and timings that are written as numbers in the code. */
#define GHOST_SLOWDOWN 3              /* added to the held player's movementSpeedReduction */
#define GHOST_HOVER_HEIGHT 220        /* above the player's feet (100 while the player crouches) */
#define GHOST_SWAY_LIMIT 0x140        /* Ghost_UpdateCurveSway: the curve's sideways bend */
#define GHOST_CURVE_POINTS 9          /* Ghost_BuildMovementCurve: eight samples and the end */

struct GhostVisualResource {
    u8 unknown0[0xC];
    u32 paletteWord; /* Ghost_SetAfterimagePaletteWord writes it on all four afterimages */
    u8 unknown10[0xC];
};

/* A sprite with its animation: the Ghost's drawable (0x5C bytes, Ghost_Init) and each of its
 * four afterimages have this layout. */
struct GhostVisualSequence {
    struct GhostVisualResource animation;
    struct ActorAnim anim;
    void *resource;
    u16 lifetime; /* afterimage frames left; 0 hides it (Ghost_TickAfterimages) */
    u16 unknown5E;
};

struct GhostVisual {
    struct ActorSprite sprite;
    u8 unknown24[8];
    struct GhostVisualSequence sequence;
};

/* Route playback cursor followed by the registry's branch and script fields. */
struct GhostRouteCursor {
    struct SceneActorRouteCursor cursor;
    u8 currentPoint, branches[2], activeBranch;
    u8 routeId, parameterB, pointId, unknown13;
};

struct Ghost {
    struct RoomActor base;
    struct GhostVisual afterimages[4]; /* Ghost_EmitAfterimage: the trail while it swoops */
    u16 nextAfterimage, afterimageInterval;
    u32 flags;            /* enum GhostFlag */
    u32 approachDistance; /* Ghost_Swoop: a quarter of the squared distance; no reader */
    /* keyword 'P': energy is drained every drainInterval updates until the player has changed
     * facing more than drainDuration times (facingChangeEffects, counted in drainElapsed;
     * measured) or has no energy left (Ghost_UpdateDrainControl, Ghost_DrainPlayer); the third
     * value is particleStyle. */
    u8 drainInterval, drainDuration;
    u16 drainCounter;
    u16 baseHeight;  /* ground height at the placement (keyword 'p') */
    u16 flightSpeed; /* speed along the swoop and circle curves, raised every few frames */
    struct ContactPosition curvePoints[GHOST_CURVE_POINTS];
    u8 curveIndex, unknown5B1;
    u16 visibilityTimer; /* frames into a fade (GHOST_FLAG_APPEARING / _VANISHING) */
    u16 curveTime;       /* 0..1024 along the start-end curve, in steps of 128 */
    u8 hoverPhase;       /* sine index of the up-and-down bob (Ghost_HoverAbovePlayer) */
    s8 swayDirection;
    s16 sway; /* sideways bend of the flight curve, -GHOST_SWAY_LIMIT..GHOST_SWAY_LIMIT */
    u8 reactionDelay;     /* frames before the next look at the player's movement */
    u8 touchRevealFrames; /* frames the Ghost stays drawn after touching the player */
    u8 particleStyle, drainElapsed, drainStart, unknown5BF;
    u16 talkScript; /* keyword 'd': run when the player faces it and presses A */
    u8 unknown5C2[2];
    u32 talkRangeSquared;
    struct SceneActorMotionSubject curveTarget; /* the point on the curve it flies toward */
    u8 unknown5DC[0x10];
    struct ContactPosition start, end, motion;
    struct ContactPosition previousPlayerPosition __attribute__((aligned(4)));
    struct GhostRouteCursor route;
    u8 unknown620[2];
    u16 giveUpDelay; /* keyword 'l': frames a pursuit lasts */
    u16 giveUpTimer;
    u8 unknown626[6];
};

typedef char GhostSizeCheck[sizeof(struct Ghost) == 0x62C ? 1 : -1];

union GhostColliderVector {
    struct ContactPackedVector packed;
    struct ContactPosition position;
};

void SceneActorControl_OnIdle(u8 *);

static inline s32 Ghost_TerrainCell(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

void Ghost_NoOp(void);

void Ghost_GrabPlayerOnContact(void *unused, struct ContactCollider *contact,
                                struct ChaseActor *input);

void Ghost_OnBodyContact(struct ContactCollider *source, void *destination,
                                         struct ChaseActor *actor);

void Ghost_UpdateDrainControl(struct RoomActor *actor);

void Ghost_UpdateDirectionalPose(struct RoomActor *actor);

void Ghost_UpdateMovingPose(struct RoomActor *actor);

void Ghost_TurnTowardHeading(struct ChaseActor *actor);

void Ghost_UpdateWaitingAnimation(struct RoomActor *actor, s32 frame);

void Ghost_UpdateRecoilAnimation(struct ChaseActor *actor, s32 tick);

void Ghost_UpdateHitStagger(struct ChaseActor *actor, s32 tick);

void Ghost_UpdateDefeat(struct ChaseActor *actor);

void Ghost_FlyToDestination(struct ChaseActor *actor);

void Ghost_TurnToDestination(struct ChaseActor *a);

void Ghost_IdleThenWander(struct ChaseActor *actor);

void Ghost_Recoil(struct ChaseActor *actor);

void Ghost_Swoop(struct ChaseActor *actor);

void Ghost_InstallActionTable(struct ChaseActor *p);

void Ghost_CommandReleasePlayer(struct ChaseActor *s);

void Ghost_RequestVisibility(struct ChaseActor *input, const u16 *inputRequest);

void Ghost_HoverAbovePlayer(struct ChaseActor *actor);

void Ghost_UpdateCurveSway(struct ChaseActor *p);

u8 Ghost_PickRandomRoutePoint(struct SceneActorRouteCursor *p);

void Ghost_InitColliders(struct ChaseActor *actor);

s32 Ghost_GetMoveSpeed(void);

void Ghost_SetMovementEndpoints(struct ChaseActor *p, struct ContactPosition *q);

u8 Ghost_AdvanceMovementCurve(struct ChaseActor *actor);

void Ghost_InitActorProfile(struct ChaseActor *p);

void Ghost_ResetMovementState(struct ChaseActor *actor);

void Ghost_ReleasePlayer(struct ChaseActor *actor);

void Ghost_GetDirectionalFrame(u16 heading, s32 *variant, s32 *flags);

void Ghost_StartMovementToPosition(struct ChaseActor *s, struct ContactPosition *v);

void Ghost_EndPursuit(struct ChaseActor *s);

void Ghost_TickGiveUpPursuit(struct ChaseActor *actor);

void Ghost_ReactToPlayerMovement(struct ChaseActor *actor);

u32 Ghost_GetControlStatus(void);

void Ghost_OnControlCleanup(void);

void Ghost_SetAfterimagePaletteWord(struct ChaseActor *p, u32 value);

void Ghost_InitAfterimages(struct ChaseActor *actor);

void Ghost_EmitAfterimage(struct ChaseActor *actor);

void Ghost_TickAfterimages(struct ChaseActor *actor);

void Ghost_RemoveAfterimages(struct Ghost *p);

void Ghost_BuildMovementCurve(struct ChaseActor *actor, struct ContactPosition *target);

void Ghost_TickVisibilityTransition(struct ChaseActor *input);

void Ghost_TickTouchReveal(struct ChaseActor *a);

void Ghost_EndPlayerSlowdown(struct ChaseActor *s);

void Ghost_TickAttachmentTimer(struct ChaseActor *actor);

u32 Ghost_UpdateVisibility(struct ChaseActor *a);

u32 Ghost_UpdateColliderPositions(struct RoomActor *a);

void Ghost_DrainPlayer(struct ChaseActor *actor);

void Ghost_CirclePlayer(struct ChaseActor *actor);

void Ghost_ChasePlayer(struct ChaseActor *actor);

void Ghost_InstallBehaviorTable(struct ChaseActor *p);

void Ghost_ApproachPlayer(struct ChaseActor *actor);

void Ghost_WanderAfterLosingTarget(struct ChaseActor *actor);

void Ghost_InstallAlertTable(struct ChaseActor *p);

void Ghost_UpdateFacingTrigger(struct ChaseActor *actor);

void Ghost_UpdateTriggerControl(struct ChaseActor *actor);

void Ghost_InstallScriptedTable(struct ChaseActor *p);

u32 Ghost_OnBehaviorUpdate(struct ChaseActor *p);

u32 Ghost_OnActorUpdate(struct ChaseActor *p);

u32 Ghost_Destroy(struct ChaseActor *s);

s32 Ghost_Init(void *object);

void Ghost_Create(void);

#endif
