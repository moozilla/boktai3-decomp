#ifndef GUARD_LUN_H
#define GUARD_LUN_H

#include "link/session/room_actor.h"
#include "engine/math/scene_vec.h"
#include "scene/actor/scene_actor_group.h"
#include "scene/motion/scene_actor_motion.h"
#include "scene/motion/scene_actor_route.h"

/* The Lun family (category MONSTER_CATEGORY_LUN): small floating flame spirits that drift
 * between route points, chase the player, and latch onto the player's head
 * (docs/subsystems/monsters.md, "Lun"). The variant is RoomActor.paletteOffset (script
 * keyword 'C'); Bestiary_GetEntryForActor maps it to Monster Book entries 68-70, whose names
 * and one-line descriptions are below. */
enum LunVariant {
    LUN_VARIANT_KLOROFOLUN = 0, /* "Sucks blood": drains the player and slows them */
    LUN_VARIANT_BURRNUN = 1,    /* "Sets you on fire" */
    LUN_VARIANT_CHILLUN = 2,    /* "Freezes you" */
};

/* The player status effects a latched Burrnun or Chillun queues (Player_QueueStatusEffect).
 * The player's contact code queues the same two for fire and ice contacts
 * (PlayerContact_ApplyResponse); the names follow the Monster Book (medium confidence). */
enum LunPlayerEffect {
    LUN_PLAYER_EFFECT_BURN = 1,
    LUN_PLAYER_EFFECT_FREEZE = 2,
};

/* Lun.flags. */
enum LunFlag {
    /* Thrown off the player and recovering (Lun_UpdateRecovery): the hover stops until
     * Lun_ResumeHover. */
    LUN_FLAG_GROUNDED = 0x1,
    /* Latched onto the player (Lun_TryLatchOnPlayer). For a Klorofolun the player is slowed
     * (movementSpeedReduction) until Lun_ReleasePlayer. */
    LUN_FLAG_LATCHED = 0x2,
};

/* Hover height above the ground. Lun_UpdateHoverHeight rises to it and holds it, and
 * Lun_TryLatchOnPlayer latches only when the gap to the player is within LUN_LATCH_REACH of it.
 * The low height is used while Lun_IsPlayerLow (interaction mode 5 during a passage) or the
 * player's action mode is 4; what those stances are on screen was not checked. */
#define LUN_HOVER_HEIGHT     0x104
#define LUN_HOVER_HEIGHT_LOW 0x3C
#define LUN_LATCH_REACH      0x20
/* The height a Lun waits at before it starts to wander (Lun_WaitThenWander). */
#define LUN_WANDER_HEIGHT 240

/* State 0, phase 0 (RoomActor.actionCallbacks = sLunActionHandlers). */
enum LunAction {
    LUN_ACTION_WAIT = 0,    /* Lun_WaitThenWander: rise, wait a second, pick a route point */
    LUN_ACTION_TURN = 1,    /* Lun_TurnToDestination: turn, then wander or chase */
    LUN_ACTION_WANDER = 2,  /* Lun_Wander: float along a curve between route points */
    LUN_ACTION_THROWN = 3,  /* Lun_UpdateThrownOff: flung off the player */
    LUN_ACTION_RECOVER = 4, /* Lun_UpdateRecovery: blink on the ground, then rise again */
};

/* State 0, phase 1: the alert reaction (RoomActor.alertCallbacks = sLunAlertHandlers). */
enum LunAlert {
    LUN_ALERT_FOUND = 0, /* Lun_AlertStartChase */
    LUN_ALERT_LOST = 1,  /* Lun_AlertWanderAway */
};

/* State 0, phase 2 (RoomActor.behaviorCallbacks = sLunBehaviorHandlers). */
enum LunBehavior {
    LUN_BEHAVIOR_LATCHED = 0, /* Lun_RideOnPlayer */
    LUN_BEHAVIOR_CHASE = 1,   /* Lun_ChasePlayer */
};

/* Animation profile slots (SceneActorAnimation_SelectProfileEntry, profile 0x11). */
enum LunAnimationSlot {
    LUN_ANIMATION_HOVER = 0,  /* the resting entry (SceneActorAnimation_SelectDirectionalEntry) */
    LUN_ANIMATION_FACING = 1, /* five facing frames plus mirroring (Lun_GetFacingFrame) */
    LUN_ANIMATION_DEFEAT = 10,
    LUN_ANIMATION_ALERT = 11,
    LUN_ANIMATION_LATCHED = 14,
    LUN_ANIMATION_THROWN = 15,
    LUN_ANIMATION_RECOVER = 16,
};

/* The kind argument of SceneActorChase_SetControl for Lun's own controls. */
enum LunControlKind {
    LUN_CONTROL_DRIFT = 1,         /* onAlternateEntry, Lun_UpdateDriftPose */
    LUN_CONTROL_TURN = 2,          /* onEntry, Lun_TurnTowardNextDirection */
    LUN_CONTROL_ALERT = 10,        /* Lun_UpdateAlertPose */
    LUN_CONTROL_HIT_RECOVERY = 20, /* Lun_RecoverFromHit */
    LUN_CONTROL_LATCHED = 0x23,    /* Lun_UpdateLatched */
    LUN_CONTROL_THROWN = 0x24,     /* Lun_ShowThrownPose */
};

/* Lun's class fields past the room actor (Lun_Create allocates 0x44C bytes). */
struct Lun {
    struct RoomActor base;
    u32 flags;             /* enum LunFlag */
    u8 drainPeriod;        /* keyword 'P' byte 0: frames between drains while latched */
    u8 shakeOffTurns;      /* keyword 'P' byte 1: facing changes that shake it off */
    u16 effectBuildup;     /* Burrnun/Chillun: buildup to the next status effect (over 100) */
    u16 spawnGroundHeight; /* ground height under keyword 'p' (written, never read) */
    u8 unknown3DE[2];
    u16 curveTime; /* 0-1024 along the current curve, in steps of 128 */
    u8 hoverPhase; /* sine index of the hover rise and bob */
    s8 swayStep;   /* +1 or -1: direction the curve's sideways bend moves */
    s16 sway;      /* sideways bend of the curve, -320..320 */
    /* While latched: the player's facing-change counter (Player.facingChangeEffects) when the
     * latch began, and how many changes have passed since. */
    u8 shakeCount, shakeCounterStart;
    struct SceneActorMotionSubject curveSubject; /* .position: the point on the curve */
    u8 unknown3FC[0x18];
    /* The curve starts at a route position; while latched the same bytes hold the player's
     * position from the previous frame. */
    union {
        struct ContactPosition route;
        struct ContactPosition player;
    } curveStart;
    struct ContactPosition curveEnd;
    struct ContactPosition driftMotion; /* motion added per frame, halved every 4 frames */
    /* Script placement and route playback share this cursor. */
    union {
        struct SceneActorRegistryRoute registry;
        struct SceneActorRouteCursor cursor;
    } route;
    u8 unknown440[2];
    u16 chaseDuration; /* keyword 'l': frames a chase lasts before the Lun wanders off */
    u16 chaseTimer;    /* counts chaseDuration down while chasing */
    u8 unknown446[6];
};

#endif // GUARD_LUN_H
