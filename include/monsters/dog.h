#ifndef GUARD_DOG_H
#define GUARD_DOG_H

#include "monsters/chase_actor.h"

/* The Dog class (actor D635, Monster Book "Hound"): four variants chosen by
 * base.paletteOffset. The Monster Book entry (Bestiary_GetEntryForActor, category 0x15) maps
 * 0, 1, 3, 2 to entries 14, 16, 15, 17, which tools/assets/actors.py lists as hound, hot dog,
 * ice dog, hound+ (medium confidence: names from that list's order). The two elemental dogs
 * have a second, ranged attack (the breath) and leave footprints. */
enum DogVariant {
    DOG_VARIANT_HOUND = 0,
    DOG_VARIANT_ICE_DOG = 1,
    DOG_VARIANT_HOUND_PLUS = 2,
    DOG_VARIANT_HOT_DOG = 3,
};

/* Bits of Dog.flags. */
enum DogFlag {
    /* Set by Dog_TickRushTimer when rushTimer runs out, and taken at once to start the rush
     * (DOG_ACTION_RUSH). */
    DOG_FLAG_RUSH_DUE = 0x1,
    /* The breath attack is running: Dog_UpdateCollisionBounds puts the attack collider 512
     * units ahead (else 128) and gives it the wide box. */
    DOG_FLAG_BREATH = 0x2,
    DOG_FLAG_RETREAT_DONE = 0x4, /* the retreat run reached its cell (Dog_RunRetreat) */
    /* A retreat run is under way: Dog_UpdateTargetGate and Dog_SelectTargetAction do not pick
     * a new retreat or chase until an attack clears it. */
    DOG_FLAG_RETREATING = 0x8,
};

/* base.behavior while state 0 phase 0 runs sDogActionHandlers (Dog_InstallActionTable).
 * 0-13 are the shared route steps; 14-19 are the Dog's own. */
enum DogAction {
    DOG_ACTION_ROUTE_ADVANCE = 2,      /* SceneActorRoute_UpdateAdvancePhase: back on the route */
    DOG_ACTION_CONTACT_RECOVERY = 5,   /* SceneActorRoute_UpdateContactRecovery */
    DOG_ACTION_RETURN_ENTRY = 6,       /* SceneActorRoute_UpdateReturnEntry */
    DOG_ACTION_ROUTE_COMPLETION = 7,   /* SceneActorRoute_UpdateRouteCompletion */
    DOG_ACTION_CONTACT_ROUTE = 12,     /* SceneActorReaction_UpdateContactRoute: the gate pursuit */
    DOG_ACTION_ENTRY_TRANSITION = 13,  /* SceneActorControl_UpdateEntryTransition */
    DOG_ACTION_DELAYED_ROUTE_RECOVERY = 14, /* Dog_BeginDelayedRouteRecovery */
    DOG_ACTION_RUSH = 15,              /* Dog_RushPlayer: run at the player, leap in range */
    DOG_ACTION_ROUTE_TO_MARK = 16,     /* Dog_RouteToMarkedPosition: where the player stood */
    DOG_ACTION_RETREAT = 17,           /* Dog_RunRetreat: run to the chosen retreat cell */
    DOG_ACTION_TURN_THEN_RETREAT = 18, /* Dog_TurnThenRetreat */
    DOG_ACTION_TURN_TO_TARGET = 19,    /* Dog_TurnTowardTarget */
};

/* base.behavior while state 0 phase 2 runs sDogBehaviorHandlers (the two attacks). */
enum DogBehavior {
    DOG_BEHAVIOR_LEAP = 0,   /* Dog_UpdateLeapAttack: wind up, leap at the player, land */
    DOG_BEHAVIOR_BREATH = 1, /* Dog_UpdateBreathAttack: the Ice Dog's and Hot Dog's breath */
};

/* Animation slots (SceneActorAnimation_SelectDirectionalEntry) the Dog plays. */
enum DogAnimationSlot {
    DOG_ANIM_STAND = 0,
    DOG_ANIM_WALK = 1,
    DOG_ANIM_KNOCKBACK = 3, /* Dog_UpdateContactRecovery */
    DOG_ANIM_LEAP = 5,
    DOG_ANIM_DOWNED = 6,
    DOG_ANIM_GET_UP = 7,
    DOG_ANIM_DEFEAT = 10,
    DOG_ANIM_ALERT = 11, /* the pose before an attack or a route: Dog_UpdateAlertPose */
    DOG_ANIM_TURN = 13,  /* SceneActorTurn_SelectAnimation's sequence for a quarter turn */
    DOG_ANIM_RUN = 14,
    DOG_ANIM_LEAP_WINDUP = 15,
    DOG_ANIM_LEAP_LANDING = 16,
    DOG_ANIM_BREATH = 17,
};

/* The control kinds (the second argument of SceneActorChase_SetControl) of the Dog's own
 * controls; 0-0x1B are shared with the other chase classes. */
enum DogControlKind {
    DOG_CONTROL_DOWNED_GET_UP = 6,  /* Dog_UpdateGetUp */
    DOG_CONTROL_ALERT_POSE = 10,    /* Dog_UpdateAlertPose */
    DOG_CONTROL_LEAP_WINDUP = 0x22, /* Dog_UpdateLeapWindup */
    DOG_CONTROL_LEAP = 0x23,        /* Dog_LeapTowardTarget */
    DOG_CONTROL_LEAP_LANDING = 0x24, /* Dog_UpdateLeapLanding */
    DOG_CONTROL_BREATH_CHARGE = 0x25, /* Dog_UpdateBreathCharge */
    DOG_CONTROL_BREATH_BLAST = 0x26,  /* Dog_UpdateBreathBlast */
    DOG_CONTROL_DEFEAT_BLINK = 0x27,  /* Dog_UpdateDefeatBlink */
    DOG_CONTROL_RUN = 0x28,           /* Dog_UpdateRun */
    DOG_CONTROL_RETREAT_RUN = 0x2A,   /* Dog_UpdateRetreatRun */
    DOG_CONTROL_WAIT_TO_ATTACK = 0x2B, /* Dog_WaitUntilAttackReady */
};

/* Dog's class fields past the chase actor, as far as its code reads them (provisional). */
struct Dog {
    struct ChaseActor chase;
    struct ContactCollider collider; /* the bite: Collider_SetAttackProperties arms it */
    u32 flags; /* enum DogFlag */
    /* Squared distances to the tracking target (tracking.distance) that pick the action. */
    u32 leapAttackRangeSquared;    /* the near attack */
    u32 breathRangeSquared;     /* the far attack (palette 1 and 3) */
    u32 rushLeapRangeSquared;    /* keyword 'Y': the bite leaps within it */
    u32 retreatRangeSquared; /* within it the dog retreats */
    u32 chaseRangeSquared;   /* beyond it the dog chases */
    u16 rushTimer; /* counts down to the next queued action (flag 1) */
    u16 rushInterval, rushIntervalChasing; /* keyword 'Y'; the alternate when motion flag 0x80 */
    u16 actionCooldown; /* Counts down beside the near and far attack timers. */
    u16 leapCooldown;
    u16 breathCooldown;
    u16 leapCooldownFrames, breathCooldownFrames;
    /* The item taken from the player's inventory on contact (InventorySlot_PickRandom);
     * slot -1 when none. */
    s16 stolenSlot, stolenKind, stolenParameter;
    u8 turnClockwise; /* the retreat turns +64 (else -64) per blocked try */
    u8 retreatCount;  /* retreats taken; past 3 the dog chases instead */
    u8 turnDelay;
    u8 itemDamagePercent; /* keyword 'd' (50): a healing item taken costs this share of health */
    u8 unknown6AA[2];
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    struct ContactPosition leapTarget; /* where the leap lands: the player when it starts */
};
typedef char DogSize[(sizeof(struct Dog) == 0x6E0) ? 1 : -1];

#endif // GUARD_DOG_H
