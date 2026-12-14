#ifndef GUARD_VORN_H
#define GUARD_VORN_H

#include "monsters/chase_actor.h"

/* Vorn.runFlags: which way the Vorn is running and how far it got. The Vorn is a thief: its
 * grab (attackCollider, Vorn_OnGrabContact) steals an item from the player's bag, and then it
 * runs. 0x1D (with item, evading, uphill, retreating) is "in a run mode" for the shared tests. */
enum VornRunFlag {
    VORN_RUN_WITH_ITEM = 0x1,   /* fleeing with a stolen item (Vorn_BeginFleeWithItem) */
    VORN_RUN_AT_REST = 0x2,     /* reached the end of a flee or evade route (Vorn_UpdateRunRoute) */
    VORN_RUN_EVADING = 0x4,     /* keeping away from the player after a hit (Vorn_BeginEvade) */
    VORN_RUN_UPHILL = 0x8,      /* on a detour to higher ground (Vorn_TryUphillRoute) */
    VORN_RUN_RETREATING = 0x10, /* keeping between minimumDistance and maximumDistance
                                 * (Vorn_SelectRetreatRoute) */
    VORN_RUN_RETREAT_STARTED = 0x20, /* the retreat run's first frame was taken (Vorn_UpdateRetreatRun) */
    VORN_RUN_RETREAT_ARRIVED = 0x40, /* the retreat run reached its cell */
    VORN_RUN_ANY_MODE = VORN_RUN_WITH_ITEM | VORN_RUN_EVADING | VORN_RUN_UPHILL | VORN_RUN_RETREATING,
};

/* Vorn's action (behavior) table, sVornActionHandlers: entries 0-14 are the shared route
 * handlers, 15-24 are Vorn's own. Chase_SetBehavior and SceneActorChase_SetBehavior take these. */
enum VornAction {
    VORN_ACTION_ROUTE_ADVANCE = 2,    /* SceneActorRoute_UpdateAdvancePhase */
    VORN_ACTION_ROUTE_COMPLETION = 7, /* SceneActorRoute_UpdateRouteCompletion: back on patrol */
    VORN_ACTION_RUN_ROUTE = 15,       /* Vorn_UpdateRunRoute: flee or evade along a route */
    VORN_ACTION_RUN_TURN,             /* Vorn_UpdateRunTurn */
    VORN_ACTION_REST_ANIMATION,       /* Vorn_UpdateRestAnimation */
    VORN_ACTION_SIDE_STEP,            /* Vorn_WaitForSideStep: 240 frames after the uphill run */
    VORN_ACTION_UPHILL_RUN,           /* Vorn_UpdateUphillRun */
    VORN_ACTION_UPHILL_TURN,          /* Vorn_UpdateUphillTurn */
    VORN_ACTION_RETREAT_RUN,          /* Vorn_UpdateRetreatRun */
    VORN_ACTION_RETREAT_TURN,         /* Vorn_UpdateRetreatTurn */
    VORN_ACTION_FACE_AFTER_RETREAT,   /* Vorn_UpdateFaceAfterRetreat */
    VORN_ACTION_AFTER_EATING,         /* Vorn_UpdateAfterEating */
};

/* Script item ids the Vorn's theft code tests (data/items.csv). */
enum VornItem {
    VORN_ITEM_ROTTEN_FRUIT = 2,
    VORN_ITEM_ROTTEN_MEAT = 5,
    VORN_ITEM_SOLAR_FRUIT = 13,
    VORN_ITEM_BAD_MUSHROOM = 14,
};

/* The Vorn (category 0x19, MONSTER_CATEGORY_VORN): a chase actor that steals items. Names come
 * from the readers and writers in src/monsters/vorn/; the original files are voncom.c, vonthk.c
 * and vonact.c (their __FILE__ strings). Mummy has its own layout past 0x624. */
struct Vorn {
    struct ChaseActor chase;
    /* Keyword 'x': a script to call once, delayedScriptDelay frames after creation
     * (Vorn_ReadDelayedScript, Vorn_UpdateDelayedScript). */
    u16 delayedScript;
    u8 delayedScriptDelay;
    u8 delayedScriptTimer;
    struct ContactCollider attackCollider; /* the grab; its callback steals (Vorn_OnGrabContact) */
    /* The stolen item: its bag slot (-1: none), item id (-1: none) and its packed state, as
     * Vorn_StealRandomItem took them out of the bag. The drop script gets the item id
     * (Vorn_CallDropScript). */
    s16 stolenSlot;
    s16 stolenItem;
    s16 stolenItemState;
    s16 eatPending; /* 1 after stealing spoiled food: the Vorn stops to eat it (Vorn_TryBeginEating) */
    s32 eatScript;  /* keyword 'd': run when it eats, with its position and the item id */
    /* Keyword 's' second value: a script the Vorn runs when it is the last actor in the room
     * (Vorn_TryLastActorScript, Vorn_UpdateLastActorScript). */
    u32 lastActorScript;
    u8 startHidden;    /* keyword 's' first value: 1 starts hidden, in state 3, shadow off */
    u8 lastActorTimer; /* 240-frame period between tries of lastActorScript */
    u8 unknown68E[2];
    u16 restAnimationTimer, restAnimationPeriod; /* Vorn_TryRestAnimation, 120 frames */
    u16 restAnimationCount;   /* rest animations played; bit 0 picks the mirrored variant */
    u8 restAnimationRetries;  /* always 0: the retry branch is dead (docs/BUGS.md D33) */
    u8 restAnimationDelay;    /* frames until the rest animation, 10 to 41 */
    u16 fleeTimer;            /* set to fleeDuration when a flee starts; nothing reads it */
    u16 fleeDuration;         /* keyword 'P', default 300 (Vorn_ReadFleeDuration) */
    u16 restTimer;            /* frames waited at the end of a flee route (max 120) */
    u16 fleeCooldown;         /* 60 frames before another flee may start */
    u8 unknown6A0[8];
    u16 nearTimer;            /* Vorn_UpdateEvadeWatch: frames the player stayed close */
    u16 farTimer;             /* Vorn_UpdateEvadeWatch: frames the player stayed far */
    u16 evadeCooldown;        /* 60 frames before another evade may start */
    u8 unknown6AE[2];
    struct ContactPosition uphillPosition; /* the uphill detour's destination */
    s8 uphillRouteId;                      /* keyword 'h' (-1 none): the route it picks from */
    u8 axis;                               /* side-step direction: 0 toward -x, 1 toward +x */
    u16 sideStepDuration;                  /* 240 frames */
    u16 uphillProbeDelay, uphillProbePeriod; /* 120 frames between uphill tries */
    /* Another Vorn announced that it is evading (category message 6; message 7 clears it).
     * Then this Vorn retreats instead of evading when hit (Vorn_SelectHitRecovery). */
    u8 otherVornEvading;
    u8 evadeAnnounced; /* this Vorn sent message 6 and owes message 7 (Vorn_SendMessage) */
    u8 unknown6C2[2];
    u32 retreatRequests;  /* counted, never read */
    u32 minimumDistance;  /* squared: 0x10000 (256 units) */
    u32 maximumDistance;  /* squared: 0x90000 (768 units) */
    u16 retreatCooldown;  /* 60 frames before another retreat may start */
    u8 unknown6D2[2];
    u16 runFlags;         /* enum VornRunFlag */
    u16 field6D6;         /* only cleared */
    struct ContactPosition grabTargetPosition; /* the target's position when a grab starts */
    struct ContactPosition vector6E0;          /* only cleared */
    u16 grabCooldown;     /* 120 frames after a grab (Vorn_UpdateGrab, Vorn_CanGrab) */
    u8 unknown6EA[2];
    u16 evadeCallTimer;   /* 60-frame period of the evading Vorn's call (Vorn_TickSound) */
    u8 unknown6EE[6];
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
};

typedef char VornSize[(sizeof(struct Vorn) == 0x720) ? 1 : -1];

#endif // GUARD_VORN_H
