#ifndef GUARD_GHOUL_STATES_H
#define GUARD_GHOUL_STATES_H

/* The Ghoul's actions, behavior, controls and animation slots (docs/subsystems/monsters.md,
 * "Ghoul"). Kept out of ghoul.h, which ghoul_disc.h brings into many other units. */

/* State 0, phase 0 (RoomActor.actionCallbacks = sGhoulActionHandlers): the shared route
 * steps (0-14; 4 is empty) and the Ghoul's three. */
enum GhoulAction {
    GHOUL_ACTION_WAIT = 0,              /* SceneActorRoute_UpdateWaitPhase */
    GHOUL_ACTION_TRIGGERED_WAIT = 1,    /* SceneActorRoute_UpdateTriggeredWaitPhase */
    GHOUL_ACTION_ROUTE_ADVANCE = 2,     /* SceneActorRoute_UpdateAdvancePhase: walk the route */
    GHOUL_ACTION_CONTACT_RECOVERY = 5,  /* SceneActorRoute_UpdateContactRecovery */
    GHOUL_ACTION_ROUTE_COMPLETION = 7,  /* SceneActorRoute_UpdateRouteCompletion: walk to a goal */
    GHOUL_ACTION_CONTACT_ROUTE = 12,    /* SceneActorReaction_UpdateContactRoute: the gate pursuit */
    GHOUL_ACTION_RETREAT = 15,          /* Ghoul_UpdateProbeApproach: run to the retreat point */
    GHOUL_ACTION_RESTART_OR_ADVANCE = 16, /* SceneActorControl_RestartOrAdvance */
    GHOUL_ACTION_WAIT_FOR_ROUTE = 17,   /* Ghoul_WaitForRouteResult */
};

/* State 0, phase 2 (sGhoulBehaviorHandlers). */
enum GhoulBehavior {
    GHOUL_BEHAVIOR_AIMED_DISC = 0, /* Ghoul_UpdateAimedDiscControl: throw a disc, then pursue */
};

/* The kind argument of SceneActorChase_SetControl for the Ghoul's own controls. */
enum GhoulControlKind {
    GHOUL_CONTROL_STAND = 0,         /* onStanding, Ghoul_UpdateStandingState */
    GHOUL_CONTROL_WALK = 1,          /* onAlternateEntry, Ghoul_UpdateIdleState */
    GHOUL_CONTROL_TURN = 2,          /* onEntry, Ghoul_TurnTowardRoute */
    GHOUL_CONTROL_GET_UP = 6,        /* Ghoul_GetUp */
    GHOUL_CONTROL_REVIVE = 0xD,      /* Ghoul_Revive */
    GHOUL_CONTROL_LANDING = 0x14,    /* Ghoul_RecoverFromLanding */
    GHOUL_CONTROL_DISC_THROW = 0x23, /* Ghoul_UpdateAimedDiscThrow, Ghoul_UpdateDiscThrow */
    GHOUL_CONTROL_RETREAT = 0x24,    /* Ghoul_StartRetreat */
};

/* Animation profile slots (SceneActorAnimation_SelectDirectionalEntry, profile 4). */
enum GhoulAnimationSlot {
    GHOUL_ANIMATION_STAND = 0,
    GHOUL_ANIMATION_WALK = 1,
    GHOUL_ANIMATION_HIT = 3,
    GHOUL_ANIMATION_THROW = 5,
    GHOUL_ANIMATION_GET_UP = 7,
    GHOUL_ANIMATION_DOWNED = 8,
    GHOUL_ANIMATION_RISE = 9, /* Ghoul_RiseAfterHiding, before the revival (low confidence) */
    GHOUL_ANIMATION_DEFEAT = 10,
    GHOUL_ANIMATION_LOOK_AROUND = 12, /* Ghoul_ReturnToRoute, 60 frames (low confidence) */
};

#endif // GUARD_GHOUL_STATES_H
