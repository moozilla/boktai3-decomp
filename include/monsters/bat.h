#ifndef GUARD_BAT_H
#define GUARD_BAT_H

#include "link/session/room_actor.h"
#include "scene/motion/motion_subject.h"

/*
 * Bat.flags. The bat roosts (hangs from the ceiling, shadow off) until the player comes near,
 * then flies in curves around the player and bites; after a bite it backs off, hovers and
 * dives at the player. Script commands fade it in and out.
 */
enum BatFlags {
    /* Bat_UpdateHoverHeight pins it to the ground (low: no writer found, never seen set in
     * scene 4148; cleared with the next two by Bat_ResumeFlight) */
    BAT_FLAG_GROUNDED = 1 << 0,
    /* hanging at roostGround + heightOffset: set by the placement keyword 'T' (Bat_Init);
     * cleared when the take-off ends (Bat_RestartFlight) or by script command 6
     * (Bat_LeaveRoost) */
    BAT_FLAG_ROOSTING = 1 << 1,
    /* its bite landed while it was already pursuing (Bat_OnAttackHit): it backs off
     * (Bat_UpdateRetreat); a further bite still deals damage but does not restart the retreat.
     * Cleared by Bat_ResumeFlight */
    BAT_FLAG_RETREATING = 1 << 2,
    /* flying straight at the player after a retreat (Bat_UpdateRetreat); Bat_GetFlightSpeed
     * adds 6 */
    BAT_FLAG_DIVING = 1 << 3,
    BAT_FLAG_HIDDEN = 1 << 4,    /* kept invisible (Bat_UpdateVisibilityAndHeight) */
    BAT_FLAG_APPEARING = 1 << 5, /* fading in (Bat_OnVisibilityCommand 0, Bat_UpdateFade) */
    BAT_FLAG_VANISHING = 1 << 6, /* fading out (Bat_OnVisibilityCommand 1, Bat_UpdateFade) */
};

/* State 0, phase 0 (RoomActor.actionCallbacks, Bat_InstallActionCallbacks); 2 is empty. */
enum BatAction {
    BAT_ACTION_ROOST = 0,           /* Bat_UpdateRoost */
    BAT_ACTION_TURN_TO_HEADING = 1, /* Bat_TurnToHeading */
    BAT_ACTION_TAKE_OFF = 3,        /* Bat_UpdateTakeOff */
    BAT_ACTION_RANDOM_DRIFT = 4,    /* Bat_UpdateRandomDrift */
};

/*
 * The bat: a room actor (category MONSTER_CATEGORY_BAT) followed by its flight state.
 * Bat_Create allocates 0x43C bytes. RoomActor.context points at the bat itself, and the bat's
 * own code reaches these members through it (`struct Bat *bat = actor->base.context`).
 */
struct Bat {
    struct RoomActor base;
    u32 flags; /* enum BatFlags */
    /* height above the ground at placement; Bat_UpdateTakeOff climbs back to within 20 of it */
    u16 height;
    /* placement keyword 'g' byte 1 (default 60; 180 in scene 4148): during a retreat
     * (Bat_UpdateRetreatAnimation) the attack collider is re-armed every this many frames */
    u8 attackInterval;
    u8 unknown3DB; /* only cleared (Bat_ResetToHome) */
    /* keyword 'g' byte 2 (default 3): Bat_UpdateRetreatAnimation ends the retreat when elapsed
     * passes it */
    u8 maxElapsed;
    u8 savedDirection; /* body direction the current animation was chosen for */
    /* ground height under the placement; a roosting bat hangs at roostGround + heightOffset */
    u16 roostGround;
    /* 0..1024 along the flight curve (Bat_AdvanceCurve); also picks the flight speed
     * (Bat_GetFlightSpeed) */
    u16 curveProgress;
    u8 bobPhase; /* index into the sine table for the hover bob */
    s8 swayStep; /* +1 or -1: direction sway moves in */
    s16 sway;    /* -320..320: how far the flight curve bends (Bat_TickSway) */
    /* Bat_UpdateRetreatAnimation: ticks of gPlayers[0]->facingChangeEffects since it started */
    u8 elapsed, startTick;
    u16 waitTimer;      /* Bat_UpdateRetreat: 30 frames of hovering, then the dive */
    u16 previousGround; /* ground height last frame: a step in the floor is absorbed */
    u8 driftAngle;      /* random direction of Bat_UpdateRandomDrift */
    u8 unknown3ED;
    u16 fadeFrame; /* frames into an appear or vanish fade */
    /* curve.position: the point on the flight curve the bat steers at (Bat_AdvanceCurve) */
    struct SceneActorMotionSubject curve;
    u8 unknown404[0x18];
    struct ContactPosition curveStart, curveEnd;
    struct ContactPosition clearedPosition; /* only ever zeroed (with each new curve) */
    struct ContactPosition initialPosition; /* placement position: Bat_ResetToHome returns here */
};
typedef char BatSizeCheck[sizeof(struct Bat) == 0x43C ? 1 : -1];

#endif // GUARD_BAT_H
