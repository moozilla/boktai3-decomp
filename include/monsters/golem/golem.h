#ifndef GUARD_GOLEM_H
#define GUARD_GOLEM_H

#include "monsters/chase_actor.h"

/* Bits of Golem.golemFlags. */
enum GolemFlag {
    /* Set by every hit (Golem_UpdateHitReaction); the next roll windup that sees it clears it
     * and lasts 0 frames instead of a random 30-80 (Golem_UpdateRollWindup). */
    GOLEM_FLAG_HIT = 0x800,
    /* Golem_SetReachableDestination stored targetDestination; while set,
     * Golem_TrackTargetDestination does not overwrite it and a dazzled target does not stop the
     * roll (Golem_Roll). Golem_ClearDestinationFlag clears it. */
    GOLEM_FLAG_DESTINATION_SET = 0x80000,
};

/* The phase 2 behaviors (sGolemBehaviorHandlers, RoomActor.behavior while state 0, phase 2). */
enum GolemBehavior {
    GOLEM_BEHAVIOR_BEGIN_ROLL = 0,     /* Golem_BeginRoll: wind up, then roll */
    GOLEM_BEHAVIOR_ROLL = 1,           /* Golem_Roll: roll along the cell grid at the target */
    GOLEM_BEHAVIOR_DASH_OR_ROLL = 2,   /* Golem_DashOrRoll */
    GOLEM_BEHAVIOR_END_ROLL = 3,       /* Golem_EndRoll: stop, then chase or walk the route */
    GOLEM_BEHAVIOR_DASH_WINDUP = 4,    /* Golem_WaitDashWindup: 120 frames facing the target */
    GOLEM_BEHAVIOR_DASH = 5,           /* Golem_RunDash */
    GOLEM_BEHAVIOR_WINDUP_THEN_ROLL = 6, /* Golem_WindUpThenRoll */
    GOLEM_BEHAVIOR_DASH_OR_RECENTER = 7, /* Golem_DashOrRecenter */
    GOLEM_BEHAVIOR_RECOIL_THEN_ROLL = 8, /* Golem_RecoilThenRoll */
    GOLEM_BEHAVIOR_ARRIVE_AND_RESTORE = 9, /* Golem_ArriveAndRestore */
};

/* Directional animation entries (SceneActorAnimation_SelectDirectionalEntry), named from the
 * controls that play them. */
enum GolemAnimation {
    GOLEM_ANIMATION_STAND = 0,
    GOLEM_ANIMATION_IDLE = 1, /* Golem_UpdateIdleState (low confidence) */
    GOLEM_ANIMATION_HIT = 3,
    GOLEM_ANIMATION_COLLAPSE = 6, /* Golem_UpdateDying */
    GOLEM_ANIMATION_REFORM = 7,   /* Golem_UpdateDeath, Golem_UpdateRevivalReturn */
    GOLEM_ANIMATION_DEFEAT = 10,
    GOLEM_ANIMATION_WINDUP = 14, /* the crouch before a roll (Golem_BeginRollWindup) */
    GOLEM_ANIMATION_DASH = 15,
};

/* Rolling sequences, chosen by facing quadrant (Golem_SelectAnimation). */
#define GOLEM_SEQUENCE_STOP 7
#define GOLEM_SEQUENCE_ROLL 8

/*
 * The Golem (MONSTER_CATEGORY_GOLEM), 0x6B0 bytes: a chase actor that rolls at the player along
 * the room's cell grid and, with a full dash meter, dashes. Its own members start at 0x624.
 * See docs/subsystems/monsters.md, "Golem".
 */
struct Golem {
    struct ChaseActor chase;
    u8 responseCount; /* hits answered with the find reaction (counted up to 3) */
    /* Set when the roll arrives at a cell; the first frame with zero speed after it plays the
     * stop sound (variant event sound 4) and clears it. */
    u8 stopSoundPending;
    u16 countdown;    /* counted down to 0 while the Golem can act; nothing in its code sets it */
    u32 golemFlags;   /* enum GolemFlag */
    u32 initialRange; /* tracking.range at creation (written only) */
    u8 unknown630[4];
    /* Collision id of the player a frontal roll or dash hit; Golem_RunDash reports it to the
     * target query when the dash ends. */
    u16 dashHitId;
    u8 unknown636[2];
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    u8 unknown664[0x10];
    u8 unknown674[8];
    u32 field67C; /* only cleared (Golem_ResetCombatState) */
    /* Roll stamina: 160 at creation, 120 when a roll begins or after a hit; a turn off the roll
     * line costs 10, a slide to a stop or a dash-or-recenter step 30; at 0 the roll ends. */
    s16 stamina;
    s16 speed;         /* rolling speed: roll (terrain-dependent ramp), windups, dash 0x200 */
    u16 settleSpeed;   /* animation speed of the stop moves: 0x40 >> (settleSpeed >> 7); set to 2 */
    u16 pursuitFrames; /* frames spent rolling (written only) */
    /* Dash meter, 0 to 400: fills while an undazzled target is in view, faster the closer it is
     * (Golem_FillDashMeter); 400 (variant 0) or 200 (other variants) allows a dash
     * (Golem_CanDash). A player contact adds 200 (head-on, during a dash, or when not
     * rolling); a side contact mid-roll by an undazzled player fills it
     * (Golem_OnAttackCollision). */
    u16 dashMeter;
    u16 windupFrames;   /* how long the roll windup lasts (Golem_UpdateRollWindup) */
    u8 facingQuadrant;  /* body direction in quarters, refreshed each frame */
    u8 stopPhase;       /* stop moves: 0 slow down, 1 center on the cell, 2 wait */
    u8 rollHeading;     /* cardinal heading of the roll line */
    u8 settleFrames;    /* frames waited in stop phase 2 */
    u8 previousHeading; /* rollHeading as of the last frame (Golem_TickFacingQuadrant) */
    u8 slideDirection;  /* the direction a slide or stop moves in */
    u8 unknown692;
    u8 field693; /* only cleared (Golem_Init) */
    /* The target's position snapped to its cell center, refreshed while rolling or chasing
     * (Golem_TrackTargetDestination, Golem_SetReachableDestination) when the route mesh reaches
     * it; the roll copies it into rollTarget. */
    struct ContactPosition targetDestination;
    struct ContactPosition rollTarget; /* the cell the roll line runs to */
    u8 unknown6A4[8];
    u16 shakeStrength; /* camera shake after a slam (30) */
    u16 shakeTimer;    /* frames of camera shake left (20) */
};
typedef char GolemSize[(sizeof(struct Golem) == 0x6B0) ? 1 : -1];

#endif // GUARD_GOLEM_H
