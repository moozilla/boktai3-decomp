#ifndef GUARD_MONSTERS_ARMOR_ARMOR_AI_H
#define GUARD_MONSTERS_ARMOR_ARMOR_AI_H

/* The Armor's three-level AI (docs/subsystems/monsters.md, "Armor"). Each frame
 * Armor_DispatchTypeUpdate runs the decision routine of the Armor's kind, which picks a
 * behavior (ActorController_SetBehavior); Armor_DispatchBehaviorUpdate runs the behavior,
 * which starts actions (DirectionalActor_TryBeginState, Armor_TryStartAction,
 * ActorController_ForceAction); ActorController_UpdateAnimation runs the action, which plays
 * the animation and moves the colliders. A level reports "finished" by setting its phase byte
 * (behaviorPhase, actionPhase) to ARMOR_PHASE_DONE. */

#define ARMOR_PHASE_DONE 0xFF

/* SceneCombatActor.kind: script keyword 't'. The Monster Book entry
 * (sArmorBestiaryEntryByVariant) names each kind; the '+' kinds are the stronger second
 * encounter. No placement passes 10, 14 or 15 (notes/play28_2026-12-10.md). */
enum ArmorKind {
    ARMOR_KIND_BRONZE = 0,
    ARMOR_KIND_IRON = 1,
    ARMOR_KIND_EARTH = 2,
    ARMOR_KIND_EARTH_PLUS = 3,
    ARMOR_KIND_CLOUD = 4,
    ARMOR_KIND_CLOUD_PLUS = 5,
    ARMOR_KIND_FLAME = 6,
    ARMOR_KIND_FLAME_PLUS = 7,
    ARMOR_KIND_FROST = 8,
    ARMOR_KIND_FROST_PLUS = 9,
    ARMOR_KIND_BLACK_KNIGHT_UNUSED = 10,
    ARMOR_KIND_BLACK_KNIGHT = 11,
    /* The Dual Armor fights as a Flame Armor, turns white (Armor_BehaviorFormChange) and
     * continues as a Frost Armor (ARMOR_FLAG_SECOND_FORM). The two unused kinds start as Frost. */
    ARMOR_KIND_DUAL = 12,
    ARMOR_KIND_DUAL_PLUS = 13,
    ARMOR_KIND_DUAL_REVERSED = 14,
    ARMOR_KIND_DUAL_PLUS_REVERSED = 15,
};

/* SceneCombatActor.flags. */
enum ArmorFlag {
    /* The outer armor is still on. A hit that takes health below guardThreshold while it is
     * set breaks it (ARMOR_BEHAVIOR_BREAK_ARMOR); the decisions pick other moves without it. */
    ARMOR_FLAG_ARMORED = 0x1,
    ARMOR_FLAG_GUARDING = 0x2,  /* raised by the guard actions; the decisions answer it */
    ARMOR_FLAG_BLOCKED = 0x10,  /* the movement probe hit a wall this frame (probeFlags bit 0) */
    ARMOR_FLAG_MOVING = 0x20,   /* a motion action drives body.motion: keep the movement probe */
    ARMOR_FLAG_RECOIL = 0x40,   /* recoil is being added to the motion (Armor_SetPlanarVelocity) */
    ARMOR_FLAG_DEFEATED = 0x80, /* health reached 0: no more decisions */
    ARMOR_FLAG_ARMOR_BROKE =
        0x100, /* the last hit broke the armor; the next hit runs contactScript */
    ARMOR_FLAG_SECOND_FORM = 0x200, /* the Dual Armor has switched element */
    ARMOR_FLAG_SPRITE_MODE =
        0x400, /* sets AnimSprite flag 0x200 (meaning unknown); scene commands 12, 13 */
    ARMOR_FLAG_HIDDEN = 0x800,    /* script keyword 'i': starts invisible */
    ARMOR_FLAG_FROZEN = 0x1000,   /* scene message 3 stops the update (4 resumes) */
    ARMOR_FLAG_SCRIPTED = 0x8000, /* scene commands drive it (message 1); message 0 frees it */
};

/* Walking pace, as ActorController_UpdateTargetMovement and the turn starters take it. */
enum ArmorPace {
    ARMOR_PACE_NORMAL = 0,
    ARMOR_PACE_SLOW = 1,
    ARMOR_PACE_FAST = 2,
    ARMOR_PACE_FASTER = 3,
};

/* What the walk turns into while approaching (the gait argument). */
enum ArmorGait {
    ARMOR_GAIT_PLAIN = 0,
    ARMOR_GAIT_SCATTER = 1, /* walk leaving the Flame Armor's scattered effect */
    ARMOR_GAIT_TRAIL = 2,   /* fast walk leaving a trail */
};

/* SceneCombatActor.action: index into sActorControllerActionCallbacks. Named after the
 * handler; the animation each plays is in its table (animation numbers are into the Armor
 * keyframe resource). */
enum ArmorAction {
    ARMOR_ACTION_STAND = 0, /* Armor_EnterFacingAnimation */
    ARMOR_ACTION_WALK = 1,
    ARMOR_ACTION_TURN_POSITIVE = 2, /* heading increases */
    ARMOR_ACTION_TURN_NEGATIVE = 3,
    ARMOR_ACTION_FLINCH = 4, /* ActorController_UpdateResetMotion */
    ARMOR_ACTION_FLINCH_CRITICAL = 5,
    ARMOR_ACTION_SWING = 6, /* collider out on frames 4 and 5 */
    ARMOR_ACTION_SPIN = 7,  /* ActorController_UpdateHeavyAttackCollider: collider circles */
    ARMOR_ACTION_FACE_DOWN =
        8,                 /* ActorController_UpdateFixedAnimationTransition: ends facing 0x40 */
    ARMOR_ACTION_SLAM = 9, /* ActorController_UpdateMovingAttackCollider: shake and burst */
    ARMOR_ACTION_POSE_FLASH = 10,   /* ActorController_UpdateFadeAnimationTransition */
    ARMOR_ACTION_POSE = 11,         /* ActorController_UpdateSoundedAnimationTransition */
    ARMOR_ACTION_POSE_PALETTE = 12, /* ActorController_UpdatePaletteAnimationTransition */
    ARMOR_ACTION_GUARD = 13,        /* ActorController_UpdateLayeredMid: refills guardHealth */
    ARMOR_ACTION_GUARD_HOLD = 14,   /* ActorController_UpdateLayeredEnd */
    ARMOR_ACTION_GUARD_SILENT = 15, /* ActorController_UpdateLayeredMidNoSound */
    ARMOR_ACTION_GUARD_BLOCK = 16,   /* ActorController_UpdateLayeredMidWithRestoreDelay */
    ARMOR_ACTION_SHED_ARMOR =
        17,                   /* ActorController_UpdateBounceParticle: clears ARMOR_FLAG_ARMORED */
    ARMOR_ACTION_DEFEAT = 18, /* Armor_UpdateDefeatSequence */
    ARMOR_ACTION_WALK_SLOW = 19,
    ARMOR_ACTION_TURN_POSITIVE_SLOW = 20,
    ARMOR_ACTION_TURN_NEGATIVE_SLOW = 21,
    ARMOR_ACTION_WALK_FAST = 22,
    ARMOR_ACTION_TURN_POSITIVE_FAST = 23,
    ARMOR_ACTION_TURN_NEGATIVE_FAST = 24,
    ARMOR_ACTION_RUN = 25,
    ARMOR_ACTION_TURN_POSITIVE_QUICK = 26, /* speed 0x20 */
    ARMOR_ACTION_TURN_NEGATIVE_QUICK = 27,
    ARMOR_ACTION_GLIDE = 28,        /* ArmorActor_UpdateFixedSpeedMotion */
    ARMOR_ACTION_SLAM_FORWARD = 29, /* ActorController_UpdateMovementVelocity: slam while moving */
    ARMOR_ACTION_CHARGE = 30,       /* ActorController_UpdateChargeAttackTransition */
    ARMOR_ACTION_WALK_SCATTER = 31,
    ARMOR_ACTION_RUN_SCATTER = 32,
    ARMOR_ACTION_DELAYED_POSE = 33, /* ActorController_FinishDelayedTransition */
    ARMOR_ACTION_STRAFE = 34,
    ARMOR_ACTION_STRAFE_SCATTER = 35,
    ARMOR_ACTION_RETREAT = 36,
    ARMOR_ACTION_STRAFE_FAST = 37,
    ARMOR_ACTION_WALK_FASTER = 38,
    ARMOR_ACTION_TURN_POSITIVE_FASTER = 39,
    ARMOR_ACTION_TURN_NEGATIVE_FASTER = 40,
    ARMOR_ACTION_STRAFE_FASTER = 41,
    ARMOR_ACTION_TIMED_MOVE = 42, /* ActorController_UpdateTimedMotion */
    ARMOR_ACTION_SLAM_SLIDE = 43, /* ActorController_UpdateDecayingVelocity */
    ARMOR_ACTION_WALK_FAST_TRAIL = 44,
    ARMOR_ACTION_RUN_TRAIL = 45,
    ARMOR_ACTION_BREAK_APART = 46,
    /* The entrance pose (animation 0x23): held while a scene keeps the Armor waiting, then
     * played with a per-kind sound before it stands. */
    ARMOR_ACTION_INTRO_HOLD = 47, /* ActorController_CompleteMotionTransition */
    ARMOR_ACTION_INTRO = 48,      /* ActorController_UpdateArmorAnimationTransition */
    ARMOR_ACTION_FORM_POSE = 49,  /* ActorController_UpdateLayeredAnimationTransition */
    ARMOR_ACTION_FORM_FLASH = 50, /* DirectionalActor_UpdateSequence */
};

/* SceneCombatActor.behavior: index into sArmorBehaviorCallbacks. */
enum ArmorBehavior {
    ARMOR_BEHAVIOR_IDLE = 0,
    ARMOR_BEHAVIOR_IDLE_RELEASED = 1, /* set (already finished) when a scene frees the Armor */
    ARMOR_BEHAVIOR_APPROACH = 2,
    ARMOR_BEHAVIOR_FACE_AND_SWING = 3,
    ARMOR_BEHAVIOR_FACE_AND_SLAM = 4,
    ARMOR_BEHAVIOR_SPIN = 5,
    ARMOR_BEHAVIOR_FACE_DOWN = 6,
    ARMOR_BEHAVIOR_PROJECTILE_PAIR = 7,
    ARMOR_BEHAVIOR_LAUNCH_PARTS = 8,
    ARMOR_BEHAVIOR_SCRIPTED_ATTACK = 9,
    ARMOR_BEHAVIOR_GUARD = 10, /* then ARMOR_BEHAVIOR_GUARD_HOLD */
    ARMOR_BEHAVIOR_GUARD_HOLD = 11,
    ARMOR_BEHAVIOR_GUARD_SILENT = 12,
    /* A hit landed on the raised guard (guardHealth still above 0); then ARMOR_BEHAVIOR_GUARD_HOLD.
     * Measured on the Bronze Armor: ten frames per blocked sword hit. */
    ARMOR_BEHAVIOR_GUARD_BLOCK = 13,
    ARMOR_BEHAVIOR_BREAK_ARMOR = 14,
    /* Armor_ReceiveColliderContact: an unguarded hit (measured: 23 frames, ARMOR_FLAG_RECOIL set) */
    ARMOR_BEHAVIOR_FLINCH = 15,
    ARMOR_BEHAVIOR_FLINCH_CRITICAL = 16, /* the same for a critical hit, guarded or not */
    ARMOR_BEHAVIOR_KNOCKED = 17, /* Armor_ReceiveTargetEvent's damage event */
    ARMOR_BEHAVIOR_DEFEAT = 18,
    ARMOR_BEHAVIOR_APPROACH_FAST = 19,
    ARMOR_BEHAVIOR_APPROACH_SLOW = 20,
    ARMOR_BEHAVIOR_GLIDE = 21,
    ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD = 22,
    ARMOR_BEHAVIOR_CHARGE = 23,
    ARMOR_BEHAVIOR_FACE_AND_RUN = 24,
    ARMOR_BEHAVIOR_FACE_AND_RUN_SCATTER = 25,
    ARMOR_BEHAVIOR_APPROACH_SCATTER = 26,
    ARMOR_BEHAVIOR_CIRCLE = 27,
    ARMOR_BEHAVIOR_CIRCLE_SCATTER = 28,
    ARMOR_BEHAVIOR_STOP = 29,
    ARMOR_BEHAVIOR_RETREAT = 30,
    ARMOR_BEHAVIOR_DROP_PARTS = 31,
    ARMOR_BEHAVIOR_CIRCLE_FAST = 32,
    ARMOR_BEHAVIOR_APPROACH_FASTER = 33,
    ARMOR_BEHAVIOR_CIRCLE_FASTER = 34,
    ARMOR_BEHAVIOR_SIDESTEP = 35,
    ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE = 36,
    ARMOR_BEHAVIOR_AXIS_CHASE = 37,
    ARMOR_BEHAVIOR_APPROACH_TRAIL = 38,
    ARMOR_BEHAVIOR_AXIS_CHASE_FAST = 39,
    ARMOR_BEHAVIOR_DEFEAT_BREAK_APART = 40,
    ARMOR_BEHAVIOR_FORM_CHANGE = 41, /* Armor_BehaviorFormChange */
    ARMOR_BEHAVIOR_SCRIPTED_TURN = 42,
    ARMOR_BEHAVIOR_SCRIPTED_VISIBILITY = 43,
    ARMOR_BEHAVIOR_INTRO_HOLD = 44, /* until scene message 0 or command 14 */
    ARMOR_BEHAVIOR_INTRO = 45,
};

#endif
