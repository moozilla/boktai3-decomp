#ifndef GUARD_SCENE_ACTOR_GROUP_H
#define GUARD_SCENE_ACTOR_GROUP_H

#include "scene/collision/contact_position.h"
#include "player/target_registry/target_registry.h"

struct SceneActorChaseRoutePoint {
    s16 x, z;
};

struct SceneActorRouteDefinition;

struct SceneActorRegistryRoute {
    u8 unknown0[2], pointIndex, pointPhase;
    struct SceneActorRouteDefinition *definition;
    struct SceneActorChaseRoutePoint *point;
    u8 currentPoint, branches[2], activeBranch;
    u8 routeId, parameterB, pointId, unknown13;
};

struct SceneActorControlGate {
    s16 flags;
    u16 duration, counter, field41A;
    void *control;
};

struct SceneActorRegistryControl {
    u32 parameter : 16;
    u32 radius : 16;
    u32 radiusSquared;
    u16 timer;
    u8 mode, active;
    struct ContactPosition targetPosition;
    u16 field14;
    u8 unknown16[2];
    u32 targetId; /* id of the player or stimulus being pursued; 0 when none */
};

/* Header shared by group views beginning at actor +0x3D4. */
struct SceneActorRegistryControlGroup {
    u16 bodyId;
    u8 unknown2[2];
    struct ContactPosition *bodyPosition;
    u8 unknown8[0x28];
    struct MotionTarget motionTarget; /* +0x30, between the body data and the control gate */
    struct SceneActorControlGate gate;
    struct SceneActorRegistryControl control;
    void *field43C;
    u32 field440;
    void *fallback;
};

struct SceneActorChaseSavedControl {
    void *control;
    u8 state, phase, behavior, kind;
};

/* State restored when a reaction's delay elapses (actor +0x468). */
struct SceneActorTimedRestoration {
    u8 state, phase, behavior, reserved;
    s32 threshold;
    void *control;
};

typedef char SceneActorTimedRestorationSizeCheck[
    sizeof(struct SceneActorTimedRestoration) == 0xC ? 1 : -1];

/* The response at actor +0x460 holds two independent controls. Turns save
 * the interrupted controller. A delay can schedule its own restoration. */
struct SceneActorResponseState {
    struct SceneActorChaseSavedControl saved;
    struct SceneActorTimedRestoration timed;
};

typedef char
    SceneActorResponseStateSizeCheck[sizeof(struct SceneActorResponseState) == 0x14 ? 1 : -1];

struct SceneActorChaseTurnState {
    u8 direction, savedDirection;
    s8 turnsRemaining;
    u8 unknown3;
};

struct ChaseRouteProbe;

/* Header of the four-part effect group at actor +0x47C.
 * A spawn increments both counts. Fading a part immediately lowers
 * the unfaded count, leaving the part active through the fade. */
struct SceneActorEffectConfig {
    u8 active, mode, activeParts, unfadedParts;
    u8 kind, variant, unknown6[2];
};

/* Extended pursuit group. Other species keep their distinct private tails. */
struct SceneActorChaseGroup {
    struct SceneActorRegistryControlGroup common;
    struct SceneActorRegistryRoute homeRoute;
    void *contactNode;
    struct SceneActorResponseState response;
    void *attachment;
    u8 unknown478[4];
    struct SceneActorEffectConfig effectConfig;
    const struct ContactPosition *effectOrigin;
    u8 unknown488[0xE8];
    void *field570, *field574;
    u8 unknown578[0x3E];
    s16 halfHealth;
    /* Escalating hits on Mummy give each of four parts a duration.
     * The status name is tentative. The separate timer at +5C6 is
     * also used by Ghoul. */
    u16 burnDurations[4]; /* +0x5B8 */
    u16 burnCount, activeBurnSlots, burnTimer, field5C6;
    u16 contactCooldown; /* set to 60 frames on a collider contact, counted down each frame */
    u8 hitReactionLatch, unknown5CB;
    u16 effect;
    u16 hitBurstInterval; /* one third of the contact lock time */
    struct ChaseRouteProbe *route;
    struct ContactPosition *destination;
    struct SceneActorChaseTurnState turn;
    void *contactControl;
    void *animationEndControl; /* state 8, after a reaction's animation (default ResumeAfterAnimation) */
    void *routeResumeControl;  /* state 15, back onto the route (default TryResumeRoute) */
    void *routeChoiceControl;
    void *routeRestoreCallback; /* run on pending flag 0x100: each class's route or pursuit restart */
    void *turnControl;
    void *routePhaseCallback;
    void *fallback;
    void *fadeControl;        /* state 0x15 (default BeginFadedState) */
    void *defeatBurstControl; /* default BeginDefeatBurst */
    u32 animateCallback;      /* MonsterInit's `animate` argument */
    u32 field608;             /* only ever cleared */
    void *contactArrivalControl; /* state 0x19, on reaching the contact node in contact recovery */
    /* SceneActorReaction_SetMotionMode: mode 0 turns the colliders off and installs heldControl
     * (state 0x1F); mode 1 restores them, pushes the actor back and installs releaseControl
     * (state 0x20). Names are low confidence. */
    void *heldControl, *releaseControl;
    void *interactionCallback, *responseCallback;
    u32 field620; /* only ever cleared */
};

#endif
