#ifndef GUARD_MUMMY_H
#define GUARD_MUMMY_H

#include "monsters/chase_actor.h"

/* Mummy.flags: the Mummy's own pursuit bits. */
enum MummyFlag {
    /* Stepping away from a bouncing bomb (Mummy_TryDodgeBomb). */
    MUMMY_FLAG_DODGING_BOMB = 0x400,
    /* A player pressed against a wall was found within reach along a straight line
     * (Mummy_TryTargetPlayerOnWall); until it clears, contact with a player against a wall
     * counts (Mummy_OnAttackCollision). Cleared when an attack ends. */
    MUMMY_FLAG_ENGAGED_WALL_PLAYER = 0x800,
    /* Following the player's route after a bomb throw (Mummy_RunBombThrow); cleared by the
     * probe navigation and whenever the player-route control is not running
     * (Mummy_ClearRouteFlagsOutsidePlayerRoute). */
    MUMMY_FLAG_FOLLOWING_AFTER_THROW = 0x1000,
    /* Investigating a stimulus (a noise; Mummy_TryStimulusRoute). Mummy_TryEngageTarget clears
     * it and restores response slot 0. */
    MUMMY_FLAG_INVESTIGATING = 0x4000,
    /* Either of these keeps the Mummy from engaging a target (Mummy_TryEngageTarget). */
    MUMMY_FLAG_BUSY_ROUTE = MUMMY_FLAG_DODGING_BOMB | MUMMY_FLAG_FOLLOWING_AFTER_THROW,
};

/* The Mummy (category 1, MONSTER_CATEGORY_MUMMY): a chase actor that throws bouncing bombs from
 * range and leaps at a player who comes close. Members past the chase actor, named from their
 * readers and writers in src/monsters/mummy/. Vorn has its own layout here except routeProbe
 * and destination at 0x6F4, which both pass to MonsterInit_InitializeGroupWithBounds. */
struct Mummy {
    struct ChaseActor chase;
    u8 unknown624[0xA8];
    /* Keyword 'B' (two values, defaults 20 and 180): the fastest a thrown bomb may travel
     * (Mummy_ThrowBombVolley) and the first bomb's fuse in frames. Each further bomb of a volley
     * gets 4/5 of the previous fuse. */
    u16 maxBombSpeed;
    u16 bombFuse;
    u16 bombCooldown; /* bombFuse + 30 after a throw; the Mummy only attacks from beyond
                       * leapDistance when it is 0 (Mummy_IsAttackReady) */
    u16 straightRouteCooldown; /* 240 after Mummy_RequestStraightRoute starts a route */
    u16 bombDodgeCooldown;     /* 30 frames between bomb dodges (Mummy_StepAwayFromBomb) */
    u16 bombWait; /* bombFuse after a throw: the Mummy stands until its bombs went off
                   * (Mummy_UpdatePlayerRoute) */
    /* Squared distance (tracking.range * 3 / 10) under which the Mummy leaps instead of
     * throwing bombs (Mummy_SelectAttack). */
    u32 leapDistance;
    u32 initialTrackingRange; /* tracking.range at init; nothing reads it */
    u8 unknown6E0[8];
    u16 initialTrackingX;     /* tracking.x at init; nothing reads it */
    u8 interactionFrames; /* While nonzero, retains the active stimulus interaction. */
    u8 unknown6EB[3];
    u16 counter6EE; /* only cleared (Mummy_ResetRevivalMotion) */
    u8 unknown6F0[2];
    u16 flags; /* enum MummyFlag */
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
};

typedef char MummySize[(sizeof(struct Mummy) == 0x720) ? 1 : -1];

#endif // GUARD_MUMMY_H
