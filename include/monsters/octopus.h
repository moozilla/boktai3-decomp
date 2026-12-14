#ifndef GUARD_OCTOPUS_H
#define GUARD_OCTOPUS_H

#include "monsters/chase_actor.h"

/* The Octopus (GCL key 3F99, category MONSTER_CATEGORY_OCTOPUS): a monster that waits on one
 * terrain cell, grabs whoever stands on the cell it faces, holds them, lifts and slams them, and
 * sinks back. Its code mirrors the Ivy's (include/monsters/ivy/ivy.h) with other animations and
 * an extra throw and slam; docs/subsystems/monsters.md, "Octopus". */

/* Animation profile slots (SceneActorAnimation_SelectDirectionalEntry/Flags). */
enum OctopusAnimationSlot {
    OCTOPUS_ANIM_STAND = 0,
    OCTOPUS_ANIM_HIT = 3,       /* Octopus_UpdateStagger, Octopus_UpdateDefeat */
    OCTOPUS_ANIM_GRAB = 5,      /* Octopus_UpdateGrabAttack */
    OCTOPUS_ANIM_ACTIVE = 0xE,  /* Octopus_UpdateActiveState: up and waving */
    OCTOPUS_ANIM_EMERGE = 15,   /* Octopus_Emerge */
    OCTOPUS_ANIM_SUBMERGE = 16, /* Octopus_Submerge, Octopus_BeginIdleAnimation */
    OCTOPUS_ANIM_RETRACT = 17,  /* Octopus_RetractAfterGrab: a grab that caught nothing */
    OCTOPUS_ANIM_HOLD = 0x12,   /* Octopus_UpdateHold, also the frame a grab connects on */
    OCTOPUS_ANIM_THROW = 0x13,  /* Octopus_ThrowCapturedTarget */
    OCTOPUS_ANIM_SINK = 0x14,   /* SceneActorAnimation_SelectProfileEntry: slam and retreat */
};

/* The control kind passed with each Octopus control to SceneActorChase_SetControl. */
enum OctopusControlKind {
    OCTOPUS_CONTROL_GRAB = 3,          /* Octopus_UpdateGrabAttack */
    OCTOPUS_CONTROL_DELAY = 14,        /* SceneActorReaction_RestoreAlternateAfterDelay */
    OCTOPUS_CONTROL_IDLE = 0x10,       /* SceneActorControl_OnIdle */
    OCTOPUS_CONTROL_ACTIVE = 0x22,     /* Octopus_UpdateActiveState */
    OCTOPUS_CONTROL_SUBMERGE = 0x23,   /* Octopus_Submerge */
    OCTOPUS_CONTROL_HOLD = 0x25,       /* Octopus_UpdateHold */
    OCTOPUS_CONTROL_THROW = 0x26,      /* Octopus_ThrowCapturedTarget */
    OCTOPUS_CONTROL_RETRACT = 0x27,    /* Octopus_RetractAfterGrab */
    OCTOPUS_CONTROL_SLAM = 0x28,       /* Octopus_SlamCapturedTarget */
    OCTOPUS_CONTROL_EMERGE = 0x29,     /* Octopus_Emerge */
    OCTOPUS_CONTROL_HIT_RECOIL = 0x2A, /* Octopus_UpdateStagger */
    OCTOPUS_CONTROL_SHOOT = 0x2D,      /* Octopus_ShootAtTarget */
};

/* State 0 phase 0 (sOctopusActionHandlers): the Octopus waiting on its cell. */
enum OctopusAction {
    OCTOPUS_ACTION_SINK = 0,           /* Octopus_SinkThenRest */
    OCTOPUS_ACTION_WAIT_HIDDEN = 1,    /* Octopus_WaitHiddenForTarget */
    OCTOPUS_ACTION_WAIT_ADJACENT = 2,  /* Octopus_WaitForAdjacentTarget: up, then grab */
    OCTOPUS_ACTION_COOL_DOWN = 3,      /* Octopus_WaitThenResetPhase: 60 frames, then action 0 */
    OCTOPUS_ACTION_EMERGE_THEN_GRAB = 4, /* Octopus_EmergeThenGrab */
};

/* State 0 phase 2 (sOctopusBehaviorHandlers): one capture, each step waiting for its control. */
enum OctopusBehavior {
    /* Octopus_WaitForHold: nothing selects it; the grab runs in state 3 (CONTROL_ONLY) and a
     * grab that connects selects OCTOPUS_BEHAVIOR_HOLD itself (measured). */
    OCTOPUS_BEHAVIOR_GRAB = 0,
    OCTOPUS_BEHAVIOR_HOLD = 1,      /* Octopus_WaitThenThrow: the hold runs, then the throw */
    OCTOPUS_BEHAVIOR_THROW = 2,     /* Octopus_WaitThenSlam: the throw runs, then the slam */
    /* 3 and 4 only take the state entry: the installed control drives the Octopus. */
    OCTOPUS_BEHAVIOR_RETRACTED = 3, /* Octopus_StayRetracted: after a grab that missed */
    OCTOPUS_BEHAVIOR_FINISHING = 4, /* Octopus_StayUntilIdle: during the slam */
    OCTOPUS_BEHAVIOR_WATCH = 5,     /* Octopus_WatchForNearbyPlayer */
};

/* State 1 phase 0 (sOctopusWithdrawnHandlers). */
enum OctopusWithdrawnStep {
    OCTOPUS_WITHDRAWN_WAIT = 0,     /* Octopus_WaitLimitThenResetPhase */
    OCTOPUS_WITHDRAWN_COUNT = 1,    /* SceneActorControl_CountFlaggedFrames */
    OCTOPUS_WITHDRAWN_HIDE = 2,     /* Octopus_HideWithoutCollision */
    OCTOPUS_WITHDRAWN_FINISH = 3,   /* Octopus_WithdrawWhenDone */
};

/* Body.mode of a target reference: 0-3 a player slot, 4 a registry actor. */
#define OCTOPUS_TARGET_ACTOR 4

/* Scratch the defeat clears and spins with (Octopus_UpdateDefeat). */
struct OctopusDefeatMotion {
    u8 unknown0[6];
    s16 spinSpeed; /* added to the sprite's rotation each frame; at least 10 either way */
};

/* The Octopus's class fields past the chase actor (Octopus_Create allocates 0x63C bytes). */
struct Octopus {
    struct ChaseActor chase;
    struct OctopusDefeatMotion defeatMotion;
    u32 captureFlags;     /* Ivy's capture bits (enum IvyCaptureFlag); the Octopus only clears it */
    u32 holderActorId;    /* sent message 8 when it dies; nothing in this file sets it (low) */
    s16 targetMissFrames; /* frames Octopus_WaitForAdjacentTarget found no one next to it */
    s16 targetMissLimit;  /* keyword 'P' value 1: misses before it gives up and sinks */
    /* The player's facing-change counter (facingChangeEffects) when the hold began: changing
     * facing more than escapePresses times breaks free, as from the Ivy. */
    u8 startPresses;
    u8 escapePresses; /* keyword 'P' value 3: presses that free a held player */
    u8 interval;      /* keyword 'P' value 2: frames between squeezes (damage) */
    u8 unknown63B;
};

typedef char OctopusSizeCheck[sizeof(struct Octopus) == 0x63C ? 1 : -1];

#endif // GUARD_OCTOPUS_H
