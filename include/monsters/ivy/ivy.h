#ifndef GUARD_IVY_H
#define GUARD_IVY_H

#include "monsters/chase_actor.h"

/* Bits of Ivy.captureFlags. */
enum IvyCaptureFlag {
    IVY_CAPTURE_RELEASED = 1,     /* the capture is over: contacts are ignored */
    IVY_CAPTURE_HOLDS_PLAYER = 2, /* a grabbed player still has to be put down */
};

/* Animation profile slots (SceneActorAnimation_SelectDirectionalEntry/Flags). */
enum IvyAnimationSlot {
    IVY_ANIM_STAND = 0,
    IVY_ANIM_HIT = 3,      /* Ivy_UpdateHitRecoil */
    IVY_ANIM_GRAB = 5,     /* Ivy_UpdateGrabAttack */
    IVY_ANIM_DEFEAT = 10,  /* Ivy_UpdateDefeat */
    IVY_ANIM_ACTIVE = 0xE, /* Ivy_UpdateActiveState: up and waving */
    IVY_ANIM_RISE = 15,    /* Ivy_Rise: out of the ground */
    IVY_ANIM_WITHER = 0x10,
    IVY_ANIM_RETRACT = 17, /* Ivy_RetractAfterGrab: a grab that caught nothing */
    IVY_ANIM_HOLD = 0x12,  /* Ivy_UpdateHold */
    IVY_ANIM_SINK = 20,    /* Ivy_Sink */
    IVY_ANIM_RELEASE = 0x15,
};

/* The control kind passed with each Ivy control to SceneActorChase_SetControl. */
enum IvyControlKind {
    IVY_CONTROL_GRAB = 3,          /* Ivy_UpdateGrabAttack */
    IVY_CONTROL_ACTIVE = 0x22,     /* Ivy_UpdateActiveState */
    IVY_CONTROL_HOLD = 0x25,       /* Ivy_UpdateHold */
    IVY_CONTROL_RETRACT = 0x27,    /* Ivy_RetractAfterGrab */
    IVY_CONTROL_RELEASE = 0x29,    /* Ivy_BeginRelease */
    IVY_CONTROL_RISE = 0x2A,       /* Ivy_Rise */
    IVY_CONTROL_HIT_RECOIL = 0x2B, /* Ivy_UpdateHitRecoil */
    IVY_CONTROL_WITHER = 0x2E,     /* Ivy_Wither */
};

/* State 0 phase 0 (sIvyActionHandlers): the vine waiting in the ground. These are what
 * SceneActorChase_SetBehavior takes (it selects phase 0). */
enum IvyAction {
    IVY_ACTION_WAIT_FOR_TARGET = 0, /* Ivy_WaitForAdjacentTarget */
    IVY_ACTION_RISE = 1,            /* Ivy_RiseFromHiding */
    IVY_ACTION_COOL_DOWN = 2,       /* Ivy_WaitThenResetPhase: 30 frames, then action 0 */
    IVY_ACTION_WITHER = 3,          /* Ivy_UpdateWithering */
};

/* State 0 phase 2 (sIvyBehaviorHandlers): one grab, each step waiting for its control. */
enum IvyBehavior {
    IVY_BEHAVIOR_GRAB = 0,     /* Ivy_WaitForHold: the grab runs, then the hold */
    IVY_BEHAVIOR_HOLD = 1,     /* Ivy_WaitThenBeginRelease: the hold runs, then the release */
    IVY_BEHAVIOR_RELEASE = 2,  /* Ivy_WaitThenResumeActive: the release runs, then cool down */
    IVY_BEHAVIOR_RELEASED = 3, /* Ivy_StayReleased: the control alone drives the vine */
};

/* Ivy's class fields past the chase actor (Ivy_Create allocates 0x640 bytes). */
struct Ivy {
    struct ChaseActor chase;
    u8 unknown624[8];
    u32 captureFlags; /* enum IvyCaptureFlag */
    u8 unknown630[4];
    s16 targetMissFrames; /* frames Ivy_WaitForAdjacentTarget found no one next to the vine */
    /* keyword 'P' value 1 (300 in the Ancient Tree): nothing in Ivy reads it. The Octopus, whose
     * code this is, reads the same slot as targetMissLimit and sinks after that many frames
     * with no one adjacent; Ivy_WaitForAdjacentTarget counts targetMissFrames with no limit. */
    u16 unusedTargetMissLimit;
    u32 retreatScript;    /* keyword 'd': run once on the first knockdown (Ivy_UpdateDefeat) */
    /* The player's d-pad press counter (facingChangeEffects, counted by
     * LinkPlayer_AdvanceActionTick) when the hold began: mashing the d-pad breaks free. */
    u8 startPresses;
    u8 escapePresses; /* keyword 'P' value 3: presses that free a held player */
    u8 interval;      /* keyword 'P' value 2: frames between squeezes (damage) */
    u8 unknown63F;
};

#endif // GUARD_IVY_H
