#ifndef GUARD_GOLEM_H
#define GUARD_GOLEM_H

#include "monsters/chase_actor.h"

/* Bits of Golem.golemFlags. */
enum GolemFlag {
    /* Set by every hit (Golem_UpdateHitReaction); the next charge windup that sees it clears it
     * and waits 0 frames instead of a random 30-80 (Golem_UpdateChargeBuildup). */
    GOLEM_FLAG_HIT = 0x800,
    /* Golem_SetReachableDestination stored a destination this frame; while it is set
     * Golem_TrackTargetDestination does not overwrite it, and a dazzled target does not stop the
     * charge (Golem_UpdateChargePursuit). Golem_ClearDestinationFlag clears it. */
    GOLEM_FLAG_DESTINATION_SET = 0x80000,
};

/*
 * The Golem (MONSTER_CATEGORY_GOLEM), 0x6B0 bytes: a chase actor that charges the player in a
 * straight line along the room's cell grid. Its own members start at 0x624. The charge members
 * (0x680-0x6A4) are shared by the charge, slide and stop controls in golem_main.c and
 * golem_main_2.c; see docs/subsystems/monsters.md, "Golem".
 */
struct Golem {
    struct ChaseActor chase;
    u8 responseCount; /* hits answered with the find reaction (counted up to 3) */
    /* Set when the charge arrives at a cell; the first frame with zero speed after it plays the
     * stop sound (variant event sound 4) and clears it. */
    u8 stopSoundPending;
    u16 countdown;   /* counted down to 0 while the Golem can act; nothing in its code sets it */
    u32 golemFlags;  /* enum GolemFlag */
    u32 initialRange; /* tracking.range at creation (written only) */
    u8 unknown630[4];
    u16 chargeHitId; /* collision id of the player a frontal charge hit; slide target */
    u8 unknown636[2];
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    u8 unknown664[0x10];
    u8 unknown674[8];
    u32 field67C; /* only cleared (Golem_ResetCombatState) */
    /* Charge stamina: 160 at creation, 120 after a return home or a hit; turning off the charge
     * line costs 10, a recovery slide or a charge-or-return step 30; at 0 the charge ends. */
    s16 stamina;
    s16 speed;          /* rolling speed of the charge, the windup ramp and the slide (0x200) */
    u16 settleSpeed;    /* animation speed of the stop moves: 0x40 >> (settleSpeed >> 7); set to 2 */
    u16 pursuitFrames;  /* frames spent in the charge pursuit (written only) */
    /* Charge meter, 0 to 400: grows while the Golem sees an undazzled target, faster the closer
     * it is (Golem_AddCharge); 400 (variant 0) or 200 (others) lets it charge (Golem_CanCharge). */
    u16 chargeMeter;
    u16 windupFrames;   /* how long the windup lasts (Golem_UpdateChargeBuildup) */
    u8 facingQuadrant;  /* body direction in quarters, refreshed each frame */
    u8 stopPhase;       /* stop moves: 0 slow down, 1 center on the cell, 2 wait */
    u8 chargeHeading;   /* cardinal heading of the charge line */
    u8 settleFrames;    /* frames waited in stop phase 2 */
    u8 previousHeading; /* chargeHeading as of the last frame (Golem_TickFacingQuadrant) */
    u8 slideDirection;  /* the direction a slide or recovery moves in */
    u8 unknown692;
    u8 field693; /* only cleared (Golem_Init) */
    /* The target's position snapped to its cell center, refreshed while charging or chasing
     * (Golem_TrackTargetDestination, Golem_SetReachableDestination) when the route mesh reaches
     * it; the charge copies it into chargeTarget. */
    struct ContactPosition targetDestination;
    struct ContactPosition chargeTarget; /* the cell the charge line runs to */
    u8 unknown6A4[8];
    u16 shakeStrength; /* camera shake after a slam (30) */
    u16 shakeTimer;    /* frames of camera shake left (20) */
};
typedef char GolemSize[(sizeof(struct Golem) == 0x6B0) ? 1 : -1];

#endif // GUARD_GOLEM_H
