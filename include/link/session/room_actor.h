#ifndef GUARD_ROOM_ACTOR_H
#define GUARD_ROOM_ACTOR_H

#include "global.h"
#include "scene/collision/contact_collider.h"
#include "scene/actor/scene_actor_components.h"

/* Bits of RoomActor.statusFlags whose meaning reads the same in every class. */
enum RoomActorStatusFlag {
    ROOM_ACTOR_STATUS_ALTERNATE_PALETTE = 0x4000, /* draw with alternatePalette */
    ROOM_ACTOR_STATUS_INACTIVE = 0x20000,         /* takes no actions (SceneActor_ActionsBlocked) */
    ROOM_ACTOR_STATUS_INTERACTING = 0x1000000,    /* in an interaction with the player */
};

/* Bits of RoomActor.placementFlags. */
enum RoomActorPlacementFlag {
    ROOM_ACTOR_PLACEMENT_HIDDEN = 0x800, /* Set during hidden placement and cleared on entry. */
};

/* RoomActor.state: the top level of the state machine (see stateCallbacks). */
enum SceneActorState {
    SCENE_ACTOR_STATE_ACTIVE = 0, /* the class's own AI: route steps, alert, behaviors */
    /* Out of the AI and of the pause check: after a defeat it hides the actor offscreen
     * (behavior 2); Octopus and Ivy also wait here before returning to state 0. */
    SCENE_ACTOR_STATE_WITHDRAWN = 1,
    SCENE_ACTOR_STATE_SCRIPTED = 2, /* runs scene-event commands; a pause parks it here */
    /* No AI step: only the installed control (target) moves the actor (hit reactions,
     * staggers, defeats, a hidden defeated actor). */
    SCENE_ACTOR_STATE_CONTROL_ONLY = 3,
};

/* The shared state 1 phase 0 leaves (sDefaultWithdrawnCallbacks; Octopus and Ivy install their
 * own). */
enum SceneActorWithdrawnStep {
    SCENE_ACTOR_WITHDRAWN_TIMED = 0,          /* SceneActorControl_EnterTimedState */
    SCENE_ACTOR_WITHDRAWN_COUNT_FRAMES = 1,   /* SceneActorControl_CountFlaggedFrames */
    SCENE_ACTOR_WITHDRAWN_HIDE_OFFSCREEN = 2, /* SceneActorControl_HideOffscreen: after a defeat */
};

/* Bits of RoomActor.motionFlags. */
enum RoomActorMotionFlag {
    ROOM_ACTOR_MOTION_HOLDS_CONTACT = 0x1000, /* group.contactNode is held and must be released */
};

/* RoomActor.category: which monster class an actor is, as each class's init sets it
 * (MonsterInit_SetCategory); SceneActorRegistry_SendToCategory addresses actors by it.
 * 0, 0xB, 0xF and 0x10 have no setter found yet. */
enum MonsterCategory {
    MONSTER_CATEGORY_MUMMY = 1,
    MONSTER_CATEGORY_SPIDER = 2,
    MONSTER_CATEGORY_GOLEM = 3,
    MONSTER_CATEGORY_GHOUL = 4,
    /* The Skeleton class takes its category from keyword 'k' (scripts pass 5, 6 or 7). */
    MONSTER_CATEGORY_SKELETON = 5,          /* the default; Skeleton_ShedBones drops an actor back to it */
    MONSTER_CATEGORY_SKELETON_GUARD = 6,    /* Skeleton_TryBeginGuardedAttack's variant */
    MONSTER_CATEGORY_SKELETON_ARMED = 7,    /* Skeleton_TryBeginArmedAttack's variant */
    MONSTER_CATEGORY_SKELETON_SCRIPTED = 8, /* has a profile; only a script computing 'k' could pick it (low confidence) */
    MONSTER_CATEGORY_TENTACLE = 9,
    MONSTER_CATEGORY_MIMIC = 10,
    MONSTER_CATEGORY_AXE = 12,         /* variant 0 */
    MONSTER_CATEGORY_AXE_VARIANT = 13, /* any other variant (keyword 't') */
    MONSTER_CATEGORY_OCTOPUS = 14,
    MONSTER_CATEGORY_LUN = 0x11,
    MONSTER_CATEGORY_BAT = 0x12,
    MONSTER_CATEGORY_CROW = 0x13,
    MONSTER_CATEGORY_BEE = 0x14,
    MONSTER_CATEGORY_DOG = 0x15,
    MONSTER_CATEGORY_SLIME = 0x16,
    MONSTER_CATEGORY_GHOST = 0x17,
    MONSTER_CATEGORY_IVY = 0x18,
    MONSTER_CATEGORY_VORN = 0x19,
};

/*
 * The object every scene-actor registry entry allocates: the room's enemies (the props,
 * such as crates and floor switches, are pool slots of their own managers). Each class
 * embeds it as its first member, so a class pointer is also a RoomActor pointer. The chase families put a struct SceneActorChaseGroup at
 * 0x3D4 right after it; the others start their own fields there. Names are provisional
 * (confidence=low) where they still carry an offset.
 */
struct RoomActor {
    void *object;
    void *drawable;
    u8 drawableKind;
    u8 unknown9[3];
    u8 receiver[0x34]; /* 0x0C: a SceneMessageReceiver (include/script/demo_manager.h) */
    u8 movementProbe[0x10];
    struct SceneActorBody body;
    u8 category; /* enum MonsterCategory */
    u8 unknown99;
    u16 hudLabel; /* keyword 'V' (0xFFFF when absent); the HUD's label parameter (low) */
    s16 health;
    /* Keyword 'A': health, bodyPower, defense, contactReward, bodyAttributes, bodyWeakness;
     * keyword 'X' sets fieldA1 with the experience. SceneActorCollision_InitBody passes the
     * three body members to Collider_SetBodyProperties (collider power, reactionFlags,
     * statRewardFlags), which Collision_CalculateDamageResponse reads: a touch of the body
     * hurts the player with bodyPower and the attribute bits; against a hit on the body the
     * low six attribute bits are its resistances and the low six weakness bits its
     * weaknesses (docs/subsystems/scene.md, "Collision"). Measured: a Crow's 'A' gives power
     * 0, attributes 0x90, weakness 0x20. */
    u8 bodyPower;
    u8 defense;       /* subtracted from a hit's power */
    u8 contactReward; /* added to the player's contact stat (PlayerStats_AddContactHundredths) */
    u8 fieldA1;       /* passed to Player_RefreshLifeState with hitAttributes */
    u16 bodyAttributes, bodyWeakness;
    s16 attachmentLimit;   /* +0xA6: signed attachment restart threshold. */
    s16 attachmentRestart; /* keyword 'l'; copied into attachmentTimer when it restarts */
    u16 attachmentTimer;
    u32 experience; /* keyword 'X'; awarded on defeat (Player_AddExperience) */
    s16 defaultHealth;
    u16 hudKind; /* keyword 'K' (default 2); the HUD's type (low) */
    struct SceneActorAttackParameters attacks;
    struct SceneActorChaseTracking tracking;
    u8 unknown100[4];
    /* A control queued for the next frame (MonsterInit_SetMotionControl,
     * SceneActorBehavior_ActivatePendingControl): the control, its data and the callback
     * that releases the data, the control kind, and bit 0 set while one is pending. */
    u32 pendingControl;
    u32 pendingControlData, pendingControlRelease, pendingControlKind;
    u32 pendingControlFlags;
    struct SceneActorDefaultControl saved;
    struct ContactCollider colliderA;
    struct ContactCollider colliderB;
    u16 alternatePalette; /* +0x1DC: selected by status bit 0x4000. */
    u16 paletteBank;
    u16 basePaletteBank;
    u16 paletteAlternateBank;
    u16 alternateOffset; /* +0x1E4: alternate palette offset. */
    u16 paletteOffset;
    u16 flashTimer;                      /* frames of hit flash left */
    u16 paletteTimer;                    /* frames left on a palette effect */
    u32 scriptId;                        /* keyword 'R': the script the actor runs */
    /* Scripts the placement names (SceneActorScript_SetPropertiesFromScript), 0 for none. */
    u32 findScript;      /* keyword 'F': run when the actor finds its target, by the alert
                          * reaction (SceneActorChase_StartFindReaction, Vorn's vonfind.c,
                          * Skeleton rising, Slime) through SceneActorBehavior_CallFindScript */
    u32 dropScript;      /* keyword 'I': the item drop, run on defeat over plain ground
                          * (SceneActorBehavior_CallDropScript); spawns pass proc 0x46D,
                          * which rolls a random drop */
    u32 defeatScript;    /* keyword 'D': run when the defeat sequence ends, with the position,
                          * scriptArguments[0..2], hitOwners and the body id */
    s32 scriptArguments[5]; /* keyword 'G': passed to dropScript and defeatScript */
    u8 unknown210[0xC];
    void (*target)(struct RoomActor *actor, s32 frame); /* the running control */
    /* State handlers (MonsterInit_InstallSequenceCallbacks): the controls the shared code
     * switches the actor to with SceneActorChase_SetControl. */
    SceneActorAction onHidden; /* while hidden (Vorn starts in it when field68C is set) */
    SceneActorAction onEntry;  /* the two entry controls */
    SceneActorAction onAlternateEntry;
    SceneActorAction onStanding; /* the resting control, restored after reactions */
    SceneActorAction onReaction; /* after a hit or a stimulus */
    SceneActorAction onDefeat;   /* +0x234: installed by the defeat dispatch */
    void *sinkCallback;          /* how the actor sinks away (SinkAndRemove, SinkThenDefeat) */
    void *reactionGate; /* the class's test before a reaction (MonsterInit_SetReactionGate) */
    void *onLanding;    /* called when the actor lands (SceneActorMovement_UpdateAirborne):
                         * Slime_PlayPendingSound, Centipede_ScatterSegmentOffsets */
    u8 unknown244[4];
    void *routeReset; /* resets the route and motion (MonsterInit_SetRouteReset) */
    SceneActorCommandHandler
        onMessage; /* the registry's messages (SceneActorRegistry_SendToCategory, ...) */
    union SceneActorCommandTable commandTable;
    u8 unknown254[4];
    SceneActorResultCallback update;  /* every frame, from SceneActorRegistry_UpdateActors */
    SceneActorResultCallback destroy; /* on removal, before the block is freed */
    union SceneActorAnimationQuerySlot animationQuery;
    void *onDamage;    /* SceneActor_UpdateActiveCallbacks, before onUpdate */
    void *onContact;   /* the contact test of the shared reaction code */
    void *targetQuery; /* resolves a pending target object */
    union SceneActorContactQuerySlot contactQuery;
    void *onUpdate; /* the class's own step (X_OnUpdate), called with the context */
    void *defaultReaction;
    /*
     * The state machine (docs/OBJECT_MODEL.md, "The state machine"). Each frame stateCallbacks[state]
     * runs; the default tables (SceneActorBehavior_InstallCallbackTables) make that a call
     * into the state's phase table, and that a call into the phase's behavior table:
     *
     *   state 0 (active)       activePhaseCallbacks[phase]: phase 0 actionCallbacks[behavior],
     *                          1 alertCallbacks[behavior], 2 behaviorCallbacks[behavior]
     *   state 1 (withdrawn)    withdrawnPhaseCallbacks[phase]: phase 0 withdrawnCallbacks[behavior]
     *   state 2 (scripted)     scriptedPhaseCallbacks[phase]: phase 0 scriptedCallbacks[behavior]
     *   state 3 (control only) controlOnlyPhaseCallbacks[phase]: the leaf (0 nothing, 1 contact test)
     *
     * A class replaces the leaf tables it needs (its "ActionHandlers", "AltBehaviorHandlers",
     * "BehaviorHandlers", "ReactionHandlers"). Only the target control runs in state 3.
     */
    void **stateCallbacks;            /* +0x27C: indexed by state */
    void **activePhaseCallbacks;      /* +0x280: state 0, indexed by phase */
    void **actionCallbacks;           /* +0x284: state 0 phase 0, by behavior: route steps */
    /* +0x288: state 0 phase 1, by behavior: 0 reacts to a newly found target (face it, show
     * the response icon, run findScript), 1 waits after losing it. Entered when tracking
     * flag 8 is not yet set; SceneActorRegistry_ResetEligibleCategoryState alerts a room. */
    void **alertCallbacks;
    void **behaviorCallbacks;         /* +0x28C: state 0 phase 2, by behavior: the class's own */
    void **withdrawnPhaseCallbacks;   /* +0x290: state 1, indexed by phase */
    void **withdrawnCallbacks;        /* +0x294: state 1 phase 0, by behavior */
    void **scriptedPhaseCallbacks;    /* +0x298: state 2, indexed by phase */
    void **scriptedCallbacks;         /* +0x29C: state 2 phase 0, by behavior: trigger commands */
    void **controlOnlyPhaseCallbacks; /* +0x2A0: state 3, indexed by phase */
    u8 unknown2A4[4];
    /* Set together by SetState-style helpers (MonsterInit_SetState, SceneActorChase_SetState,
     * SceneActorTerrain_EnterState), which also zero stateTimer and set stateEntered. */
    u8 state;    /* enum SceneActorState: which phase table runs */
    u8 phase;    /* index into the state's phase table */
    u8 behavior; /* index into the phase's behavior table */
    u8 unknown2AB;
    u32 stateTimer; /* frames in the current state; each behavior step counts it up */
    u8 stepDone; /* set when the current control's step finishes; cleared by a new control */
    u8 stateEntered;   /* set by a state change; the behavior's first frame takes it
                        * (SceneActorControl_TakeStateEntry) to run its one-time setup */
    u8 controlEntered; /* set when a control is installed (SceneActorChase_SetControl); the
                        * control's first frame takes it, usually to pick an animation */
    u8 restart;
    u8 enabled, controlKind, reactionDirection,
        animationIndex; /* reactionDirection: source direction or contact-to-contact angle (0812F520) */
    u16 hitLockTimer; /* frames a contact keeps the actor locked (0x2D on a hit) */
    u8 unknown2BA[2];
    u16 defeatTimer; /* 0x2BC: set to 60 on entry to Spider_UpdateDefeat. */
    u16 groundHeight;
    u16 placementFlags; /* keyword 'M' of the placement script */
    u16 animationDurationScale; /* 0x40 = normal; 0x20 halves frame durations (faster), 0x40/3
                                 * thirds them; applied by SceneActorTurn_ApplyDuration (the
                                 * Centipede body also turns faster when it is small) */
    u32 profileMode;
    u16 controlFrame; /* frames the current control has run: passed to it as its frame
                       * (SceneActorControl_DispatchControl); 0 when a control is installed */
    u16 frameCounter; /* counts frames; effects pulse on it modulo an interval */
    u32 behaviorFlags;
    u32 statusFlags;
    u16 motionFlags;
    u16 reactionFlags; /* reactions requested for the next frame */
    /* the last hit (SceneActorReaction_HandleColliderContact) */
    u32 hitAttributes, hitReactionFlags;
    u32 hitOwners; /* which player or source the hit came from, one bit each */
    u16 reactionSoundVariant;
    /* Nonzero while a hit is being resolved: the damage calculation's ContactCollider.costFlags
     * (Collision_CalculateDamageResponse: 1 normal, 2 resisted, 4 effective, which skips the
     * plain hit sound and takes damage mode 4, | 8 struck from behind, +1/4 damage, which
     * Vorn and Golem answer with a stagger), or 1 for a hit that skipped the calculation.
     * Cleared by the status update. */
    u16 hitResultFlags;
    u16 bounceTenths; /* vertical speed kept on landing, in tenths (0 = stop dead);
                       * SceneActorMovement_UpdateAirborne. MonsterInit sets 8, most classes
                       * then 2 or 0; Centipede switches between 2 and 8 */
    u16 heightOffset; /* height above groundHeight */
    struct ContactPosition secondaryMotion;
    u16 terrainCell;
    u16 previousTerrainCell;
    u16 savedTargetCell;
    u16 regionId;
    struct ContactPosition previousPosition;
    /* Collision id of the object (a player) the actor's sensor or attack collider touched this
     * frame, 0 for none; zeroed each frame (SceneActorBehavior_UpdateTimersAndContacts). The
     * readers make it tracking.target (SceneActorContacts_FindObjectById) and count it in
     * gGameState->timesSpotted, the record book's "Spotted" (SceneActorBehavior_RecordSpotted). */
    s32 spottedObjectId;
    u32 profileId;
    u16 particleTimer; /* Counts down after a hit, emitting a spark every four frames. */
    u8 unknown30E[2];
    struct ContactPosition reactionStart,
        reactionEnd; /* +0x310/+0x318: reaction position snapshots. */
    u8 shadow[0xAC]; /* +0x320: first byte gates the shadow enable/disable API. */
    u8 field3CC;
    u8 nextDirection; /* direction index (0..7) the next phase turns to */
    u8 unknown3CE[2];
    void *context;
};

#endif // GUARD_ROOM_ACTOR_H
