#ifndef GUARD_BAT_H
#define GUARD_BAT_H

#include "link/session/room_actor.h"
#include "scene/motion/motion_subject.h"

/*
 * Bat.flags. The bat roosts (hangs from the ceiling, shadow off) until the player comes near,
 * then flies in curves around the player, now and then diving straight at them. Script
 * commands fade it in and out.
 */
enum BatFlags {
    BAT_FLAG_GROUNDED = 1 << 0,  /* Bat_UpdateHoverHeight pins it to the ground (low: no writer
                                 * found; cleared with the next two by Bat_ResumeFlight) */
    BAT_FLAG_ROOSTING = 1 << 1,  /* hanging at roostGround + heightOffset: set by the placement
                                 * keyword 'T' (Bat_Init), cleared by Bat_LeaveRoost */
    BAT_FLAG_RECOILING = 1 << 2, /* its attack hit while it was already pursuing
                                  * (Bat_OnAttackHit); further hits are ignored */
    BAT_FLAG_DIVING = 1 << 3,    /* the flight curve ends at the player (Bat_UpdateAttackRun);
                                  * Bat_GetFlightSpeed adds 6 */
    BAT_FLAG_HIDDEN = 1 << 4,    /* kept invisible (Bat_UpdateVisibilityAndHeight) */
    BAT_FLAG_APPEARING = 1 << 5, /* fading in (Bat_OnVisibilityCommand 0, Bat_UpdateFade) */
    BAT_FLAG_VANISHING = 1 << 6, /* fading out (Bat_OnVisibilityCommand 1, Bat_UpdateFade) */
};

/*
 * The bat: a room actor (category MONSTER_CATEGORY_BAT) followed by its flight state.
 * Bat_Create allocates 0x43C bytes. RoomActor.context points at the bat itself, and the bat's
 * own code reaches these members through it (`struct Bat *bat = actor->base.context`).
 */
struct Bat {
    struct RoomActor base;
    u32 flags;             /* enum BatFlags */
    u16 height;            /* height above the ground at placement; Bat_UpdateTakeOff climbs back
                    * to within 20 of it */
    u8 attackInterval;     /* placement keyword 'g' byte 1 (default 60): the attack collider is
                         * re-armed every this many frames during Bat_UpdateTimedFacing */
    u8 unknown3DB;         /* only cleared (Bat_ResetToHome) */
    u8 maxElapsed;         /* keyword 'g' byte 2 (default 3): Bat_UpdateTimedFacing ends when
                         * elapsed passes it */
    u8 savedDirection;     /* body direction the current animation was chosen for */
    u16 roostGround;       /* ground height under the placement; a roosting bat hangs at
                         * roostGround + heightOffset */
    u16 curveProgress;     /* 0..1024 along the flight curve (Bat_AdvanceCurve); also picks the
                         * flight speed (Bat_GetFlightSpeed) */
    u8 bobPhase;           /* index into the sine table for the hover bob */
    s8 swayStep;           /* +1 or -1: direction sway moves in */
    s16 sway;              /* -320..320: how far the flight curve bends (Bat_TickSway) */
    u8 elapsed, startTick; /* Bat_UpdateTimedFacing: ticks of gPlayers[0]->facingChangeEffects */
    u16 waitTimer;         /* frames before Bat_UpdateAttackRun dives again */
    u16 previousGround;    /* ground height last frame: a step in the floor is absorbed */
    u8 driftAngle;         /* random direction of Bat_UpdateRandomDrift */
    u8 unknown3ED;
    u16 fadeFrame;                        /* frames into an appear or vanish fade */
    struct SceneActorMotionSubject curve; /* curve.position: the point on the flight curve the
                                           * bat steers at (Bat_AdvanceCurve) */
    u8 unknown404[0x18];
    struct ContactPosition curveStart, curveEnd;
    struct ContactPosition clearedPosition; /* only ever zeroed (with each new curve) */
    struct ContactPosition initialPosition; /* placement position: Bat_ResetToHome returns here */
};
typedef char BatSizeCheck[sizeof(struct Bat) == 0x43C ? 1 : -1];

#endif // GUARD_BAT_H
