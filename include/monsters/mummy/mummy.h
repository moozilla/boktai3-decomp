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

/* Directional animation slots of the Mummy's profile (SceneActorAnimation_SelectDirectionalEntry). */
enum MummyAnimationSlot {
    MUMMY_ANIM_IDLE = 0,
    MUMMY_ANIM_WALK = 1,
    MUMMY_ANIM_ATTACK = 5,   /* both attacks: the bomb throw (frame 4 throws) and the leap */
    MUMMY_ANIM_BURN_END = 6, /* when the burn timer runs out (Mummy_UpdateRecoveryWait) */
    MUMMY_ANIM_RECOVER = 7,  /* held 60 frames, then back to the route */
    MUMMY_ANIM_COLLAPSE = 8, /* downed (Mummy_UpdateDowned) and rising from hiding */
    MUMMY_ANIM_DOWNED_END = 9,
    MUMMY_ANIM_DEFEAT = 10,
};

/* The Mummy's action table (sMummyActionHandlers, RoomActor.actionCallbacks, state 0 phase 0):
 * entries 0-13 are the shared route handlers (12 is the slot the shared chase code switches to
 * for a gate pursuit), 14-18 are the Mummy's own. */
enum MummyAction {
    MUMMY_ACTION_ROUTE_ADVANCE = 2,      /* SceneActorRoute_UpdateAdvancePhase */
    MUMMY_ACTION_CONTACT_RECOVERY = 5,   /* SceneActorRoute_UpdateContactRecovery */
    MUMMY_ACTION_RETURN_ENTRY = 6,       /* SceneActorRoute_UpdateReturnEntry */
    MUMMY_ACTION_ROUTE_COMPLETION = 7,   /* SceneActorRoute_UpdateRouteCompletion: back on patrol */
    MUMMY_ACTION_ROUTE_APPROACH = 8,     /* SceneActorControl_UpdateRouteApproach */
    MUMMY_ACTION_CONTACT_WAIT = 11,      /* SceneActorControl_UpdateContactWait */
    MUMMY_ACTION_PROBE_NAVIGATION = 12,  /* Mummy_UpdateProbeNavigation: the gate pursuit */
    MUMMY_ACTION_ENTRY_TRANSITION = 13,  /* SceneActorControl_UpdateEntryTransition */
    MUMMY_ACTION_RESUME_DELAYED_ROUTE,   /* Mummy_ResumeDelayedRoute */
    MUMMY_ACTION_WAIT_REPLACE_RESPONSE,  /* Mummy_WaitReplaceResponse */
    MUMMY_ACTION_FOLLOW_PLAYER_ROUTE,    /* Mummy_FollowPlayerRoute */
    MUMMY_ACTION_TURN_ON_PLAYER_ROUTE,   /* Mummy_TurnOnPlayerRoute */
    MUMMY_ACTION_STAND_ON_PLAYER_ROUTE,  /* Mummy_StandOnPlayerRoute */
};

/* Control kinds (the second argument of SceneActorChase_SetControl) the Mummy tests. */
enum MummyControlKind {
    MUMMY_CONTROL_LEAP = 3,          /* Mummy_UpdateLeap */
    MUMMY_CONTROL_BOMB_THROW = 0x26, /* Mummy_UpdateBombThrow */
    MUMMY_CONTROL_PLAYER_ROUTE = 0x27, /* Mummy_UpdatePlayerRoute */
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
