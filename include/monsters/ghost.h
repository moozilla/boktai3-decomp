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

struct GhostVisualResource {
    u8 unknown0[0xC];
    u32 paletteWord;
    u8 unknown10[0xC];
};

struct GhostVisualSequence {
    struct GhostVisualResource animation;
    struct ActorAnim anim;
    void *resource;
    u16 life, unknown5E;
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

/* Complete species allocation. Private field interpretations are tentative. */

struct Ghost {
    struct RoomActor base;
    struct GhostVisual visuals[4];
    u16 visualIndex, visualInterval;
    u32 flags, approachDistance;
    u8 drainInterval, drainDuration;
    u16 drainCounter;
    u16 baseHeight, routeSpeed;
    struct ContactPosition points[9];
    u8 index, unknown5B1;
    u16 visibilityTimer, curveTime;
    u8 flightPhase;
    s8 curveDirection;
    s16 curve;
    u8 reactionDelay, revealTicks, particleStyle, drainElapsed, drainStart, unknown5BF;
    u16 effectScript;
    u8 unknown5C2[2];
    u32 triggerRange;
    struct SceneActorMotionSubject curveSubject;
    u8 unknown5DC[0x10];
    struct ContactPosition start, end, motion;
    struct SceneVec previousPlayer __attribute__((aligned(4)));
    struct GhostRouteCursor route;
    u8 unknown620[2];
    u16 delayDuration, delay;
    u8 unknown626[6];
};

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
