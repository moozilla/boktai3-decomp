#ifndef GUARD_VANARGAND_PAIR_ATTACK_H
#define GUARD_VANARGAND_PAIR_ATTACK_H

#include "bosses/vanargand/paired_scene_actor.h"
#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/scene_event_types.h"
#include "npc/story_character/state_actor.h"
#include "engine/math/scene_vec.h"
#include "bosses/vanargand/positioned_effect_coordinates.h"
#include "bosses/vanargand/screen_palette_transition_layout.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/anim_sprite.h"
#include "engine/video/sprite.h"
#include "bosses/vanargand/vanargand_damage_part.h"
#include "bosses/vanargand/vanargand_stage_colors.h"

struct Player;
/* The sprite whose frames Vanargand's charge sequence shows (Vanargand_InitChargeSprite). */
struct VanargandChargeSprite {
    struct DisplaySequenceSprite sprite;
    u8 animation[0x64 - 0x2C];
    u8 sequence[0x10];
    void *resource;
    u32 unknown78;
    struct ContactPosition *anchor; /* the head's anchor (VanargandHeadSprite.position) */
    struct ContactPosition offset;  /* the sprite sits at anchor + offset (PositionedEffect_UpdateVectors) */
    u32 unknown88;
};

void Vanargand_StopBackdropFade(struct ScreenPaletteTransition *fade);

/* The state layer: what the body is doing. Vanargand_RequestState(p, state) asks for one;
 * Vanargand_EnterRequestedState installs it next frame from sVanargandStateHandlers and the
 * handler runs every frame through stateCallback, with its own phase and timer. A state sets
 * finished when it is done; the action layer below reads that. Names follow what each handler
 * does (docs/bosses/vanargand.md); none was checked against the game's own names. */
enum VanargandState {
    VANARGAND_STATE_NONE,
    VANARGAND_STATE_IDLE,             /* Vanargand_Idle */
    VANARGAND_STATE_REGROW_HALF,      /* Vanargand_RegrowHalf */
    VANARGAND_STATE_CHARGE_BEAM,      /* Vanargand_UpdateChargeSequence */
    VANARGAND_STATE_PROJECTILE_VOLLEY, /* Vanargand_UpdateSweepingProjectileAttack */
    VANARGAND_STATE_SIDE_STRIKE,      /* Vanargand_UpdateSideStrike */
    VANARGAND_STATE_ALTERNATE_SLAM,   /* Vanargand_UpdateAlternatingPairAttack */
    VANARGAND_STATE_DOUBLE_IMPACT,    /* Vanargand_UpdateDoubleImpact */
    VANARGAND_STATE_STRIKE_FLURRY,    /* Vanargand_UpdateStrikeFlurry */
    VANARGAND_STATE_GRAB_AND_CARRY,   /* Vanargand_UpdateGrabAndCarry */
    VANARGAND_STATE_PINCER,           /* Vanargand_UpdatePincer */
    VANARGAND_STATE_REPEATED_PINCER,  /* Vanargand_UpdateRepeatedPincer */
    VANARGAND_STATE_SHOCKWAVE,        /* Vanargand_UpdateShockwave */
    VANARGAND_STATE_DESCEND,          /* Vanargand_UpdateDescendTrack */
    VANARGAND_STATE_RETURN_MID,       /* Vanargand_UpdateMotionReturn */
    VANARGAND_STATE_LONG_HOLD,        /* Vanargand_UpdateLongHold */
    VANARGAND_STATE_RISE,             /* Vanargand_UpdateRise */
    VANARGAND_STATE_DRAIN,            /* Vanargand_UpdatePlayerDrain */
    VANARGAND_STATE_RELEASE_PLAYER,   /* Vanargand_UpdateCaptureRelease */
    VANARGAND_STATE_DASH,             /* Vanargand_UpdateTargetDash */
    VANARGAND_STATE_HIT_LEAP,         /* Vanargand_UpdateHitLeap */
    VANARGAND_STATE_DEFEAT,           /* Vanargand_RunDefeatSequence */
    VANARGAND_STATE_STAGGER_LEAP,     /* Vanargand_UpdateStaggerLeap */
    VANARGAND_STATE_RECOVER,          /* Vanargand_UpdateRecover */
    VANARGAND_STATE_FLINCH,           /* Vanargand_UpdateFlinch */
    VANARGAND_STATE_KNOCKBACK,        /* Vanargand_UpdateKnockback */
    VANARGAND_STATE_SCRIPT_POSE_A,    /* Vanargand_HoldScriptPoseA */
    VANARGAND_STATE_SCRIPT_POSE_B,    /* Vanargand_HoldScriptPoseB */
    VANARGAND_STATE_SCRIPT_ROAR,      /* Vanargand_HoldScriptRoar */
    VANARGAND_STATE_SCRIPT_POSE_C,    /* Vanargand_HoldScriptPoseC */
    VANARGAND_STATE_WAIT_PLAYER_FREE, /* Vanargand_WaitForPlayerFree */
    VANARGAND_STATE_PART_REVEAL,      /* Vanargand_UpdatePartReveal */
    VANARGAND_STATE_COUNT
};

/* The action layer: the brain that picks the next state. actionMode picks a table
 * (Vanargand_RunAction), actionPhase an entry in it; Vanargand_StartAction(p, mode, 0, phase)
 * and Vanargand_EnterActionPhase(p, phase) move it. */
enum VanargandActionMode {
    VANARGAND_MODE_FIGHT,    /* VanargandAction_RunFight: interrupts first, then enum VanargandFightPhase */
    VANARGAND_MODE_REACTION, /* VanargandAction_RunReaction: enum VanargandReactionPhase */
    VANARGAND_MODE_SCRIPTED  /* VanargandAction_RunScripted: enum VanargandScriptPhase, driven by scene commands */
};

/* Mode 0: the fight. Each phase requests its state, waits for finished, then lets
 * VanargandAttack_UpdateRow and VanargandAttack_Start choose the next phase. */
enum VanargandFightPhase {
    VANARGAND_FIGHT_IDLE,            /* VanargandAction_IdleWait */
    VANARGAND_FIGHT_REGROW_HALVES,   /* VanargandAction_RegrowHalves */
    VANARGAND_FIGHT_CHARGE_BEAM,     /* VanargandAction_ChargeBeam */
    VANARGAND_FIGHT_VOLLEY,          /* VanargandAction_Volley */
    VANARGAND_FIGHT_SIDE_STRIKE,     /* VanargandAction_SideStrike */
    VANARGAND_FIGHT_ALTERNATE_SLAM,  /* VanargandAction_AlternateSlam */
    VANARGAND_FIGHT_COMBO,           /* VanargandAction_Combo */
    VANARGAND_FIGHT_PINCER,          /* VanargandAction_Pincer */
    VANARGAND_FIGHT_REPEATED_PINCER, /* VanargandAction_RepeatedPincer */
    VANARGAND_FIGHT_SHOCKWAVE,       /* VanargandAction_Shockwave */
    VANARGAND_FIGHT_GRAB,            /* VanargandAction_Grab */
    VANARGAND_FIGHT_DESCEND,         /* VanargandAction_Descend */
    VANARGAND_FIGHT_RETURN_THEN_VOLLEY, /* VanargandAction_ReturnThenVolley */
    VANARGAND_FIGHT_REPOSITION,      /* VanargandAction_Reposition */
    VANARGAND_FIGHT_RISE,            /* VanargandAction_Rise */
    VANARGAND_FIGHT_LONG_HOLD,       /* VanargandAction_LongHold */
    VANARGAND_FIGHT_DRAIN,           /* VanargandAction_Drain */
    VANARGAND_FIGHT_RELEASE,         /* VanargandAction_Release */
    VANARGAND_FIGHT_DASH             /* VanargandAction_Dash */
};

/* The attack the fight picks next (attackChoice): VanargandAttack_PickFromRow reads it from a
 * row of sVanargandAttackRows, VanargandAttack_Start turns it into a fight phase. */
enum VanargandAttack {
    VANARGAND_ATTACK_NONE,
    VANARGAND_ATTACK_STRIKE,     /* side strike, alternate slam or combo, by halves and health */
    VANARGAND_ATTACK_VOLLEY,     /* projectile volley (returning to the middle first when raised) */
    VANARGAND_ATTACK_PINCER,     /* pincer, repeated below full health */
    VANARGAND_ATTACK_SHOCKWAVE,
    VANARGAND_ATTACK_GRAB,       /* grab and carry, or the dash when no half is left */
    VANARGAND_ATTACK_REPOSITION,
    VANARGAND_ATTACK_BEAM,       /* the charge beam */
    VANARGAND_ATTACK_LONG_HOLD,
    VANARGAND_ATTACK_REGROW,     /* bring the halves back */
    VANARGAND_ATTACK_RISE
};

/* Mode 1: reactions to damage (VanargandAction_CheckInterrupts, Vanargand_OnDamage). */
enum VanargandReactionPhase {
    VANARGAND_REACT_STAGGER,         /* VanargandAction_Stagger: halves still up */
    VANARGAND_REACT_STAGGER_EXPOSED, /* VanargandAction_StaggerExposed: no halves left */
    VANARGAND_REACT_RECOVER,         /* VanargandAction_Recover */
    VANARGAND_REACT_PART_LEAP,       /* VanargandAction_PartLeap */
    VANARGAND_REACT_FLINCH,          /* VanargandAction_Flinch */
    VANARGAND_REACT_KNOCKBACK,       /* VanargandAction_Knockback */
    VANARGAND_REACT_DEFEAT           /* VanargandAction_Defeat */
};

/* Mode 2: scripted steps. A scene command picks the phase; the phase acknowledges the command
 * (Trigger_ConsumePending) when its state finishes. */
enum VanargandScriptPhase {
    VANARGAND_SCRIPT_IDLE,        /* VanargandScript_Idle */
    VANARGAND_SCRIPT_POSE_A,      /* VanargandScript_PoseA */
    VANARGAND_SCRIPT_POSE_B,      /* VanargandScript_PoseB */
    VANARGAND_SCRIPT_REGROW,      /* VanargandScript_Regrow */
    VANARGAND_SCRIPT_RISE,        /* VanargandScript_Rise */
    VANARGAND_SCRIPT_DESCEND,     /* VanargandScript_Descend */
    VANARGAND_SCRIPT_ROAR,        /* VanargandScript_Roar */
    VANARGAND_SCRIPT_BEAM,        /* VanargandScript_Beam */
    VANARGAND_SCRIPT_STAGE_EVENT, /* VanargandScript_RunStageEvent */
    VANARGAND_SCRIPT_POSE_C,      /* VanargandScript_PoseC */
    VANARGAND_SCRIPT_PART_REVEAL  /* VanargandScript_PartReveal */
};

/* VanargandPairAttack.flags: requests for this frame. SceneActors_RunStateCallback clears the
 * word before the state callback runs, so a state sets the bits it wants every frame;
 * Vanargand_UpdatePresentation and the next frame's Vanargand_UpdateAnimationAndTargets act on
 * them. Bits not listed here have readers that are not understood yet. */
enum VanargandFlags {
    VANARGAND_FLAG_STAGGER = 1 << 0,          /* damage crossed the stage threshold (Vanargand_ApplyPendingDamage) */
    VANARGAND_FLAG_DEFEATED = 1 << 1,         /* health reached 0 */
    VANARGAND_FLAG_INVULNERABLE = 1 << 2,     /* the damage collider is off and pending damage is dropped */
    VANARGAND_FLAG_COLLIDERS_PARKED = 1 << 3, /* the attack colliders are not moved or refreshed */
    VANARGAND_FLAG_HIDE_HEAD = 1 << 4,        /* the head sprite is hidden (and the charge sprite with it) */
    VANARGAND_FLAG_NO_DAMAGE = 1 << 6,        /* SceneActors_UpdateEffects turns the damage target off */
    VANARGAND_FLAG_PART_LEAP = 1 << 16,       /* a part was hit hard enough to start the leap (state 20) */
    VANARGAND_FLAG_MOVE_ARRIVED = 1 << 17,    /* the moving pair attack reached its destination */
    VANARGAND_FLAG_CIRCLE_PLAYER = 1 << 18,   /* the body eases to 128 units from the arena center, toward the player */
    VANARGAND_FLAG_SHOW_CHARGE = 1 << 19,     /* the charge sprite is shown */
    VANARGAND_FLAG_BOB_STOPPED = 1 << 20,     /* the backdrop does not bob */
    VANARGAND_FLAG_CAMERA_CUE = 1 << 21,      /* the camera follows the target pendingCue names */
    VANARGAND_FLAG_ANIMATION_PAUSED = 1 << 26 /* the head animation does not step */
};

/* The head sprite and what hangs off its anchor (0x18C in the body). Vanargand_InitAnimatedAttachment
 * gets a pointer to it and reaches every member from that pointer. */
struct VanargandHeadSprite {
    struct AnimSprite animation;                 /* the head (Vanargand_InitAnimatedAttachment) */
    u8 resource[0x20];                           /* +0x60: its relocated resource header */
    struct ContactPosition position;             /* +0x80: the sprite's anchor, copied from body.position */
    struct ContactPosition arcEnd;               /* +0x88: where the arc of sprites ends */
    struct ScreenPaletteTransition backdropFade; /* +0x90: BG layer 1's palette fade */
    struct VanargandChargeSprite chargeSprite;   /* +0xA8 */
    u8 unknown134[0x10];
};

struct VanargandPairAttack;
void Vanargand_InitAnimatedAttachment(struct VanargandPairAttack *, struct VanargandHeadSprite *);
void Vanargand_InitBackgroundAttachment(struct VanargandPairAttack *, struct ScreenPaletteTransition *, void *);
void Vanargand_InitChargeSprite(struct VanargandPairAttack *, struct VanargandChargeSprite *, struct ContactPosition *);

/* The Vanargand body: a task (Vanargand_Create: Task_Create(9, 0xF48)) that is also a scene
 * actor (SceneActors_Register slot 5, SceneActors_Initialize) and so shares the scene-actor
 * layout from 0x48 to 0x174 with every boss: the body, health, the reaction state machine
 * (state/phase/timer, stateCallback) and the action state machine (actionMode, actionIndex,
 * actionPhase). Its own data begins at 0x174. */
struct VanargandPairAttack {
    struct Task task;
    /* 0x18: no code writes these bytes after Task_Create clears the block (a store watch over
     * the whole prologue fight saw only that clear); Nidhoggr keeps a SceneEventReceiver here. */
    u8 unused18[0x48 - 0x18];
    struct SceneActorBody body; /* 0x48: SceneActors_Initialize -> SceneBody_Init. */
    /* 0x90-0x174: the scene-actor fields every boss shares with struct StateActor
     * (npc/story_character/state_actor.h names them; SceneActors_* in scene/actor/scene_actors.c
     * read and write them on this object). */
    u32 callbackFrame; /* 0x90: frames stateCallback has run; its frame argument. */
    s16 health, maxHealth; /* 0x94: SceneActors_SetHealthLimits. */
    u16 extraHealth;
    u8 vulnerable, registrySlot; /* 0x9A */
    u32 flags; /* 0x9C: enum VanargandFlags; cleared each frame by SceneActors_RunStateCallback. */
    u8 lowHealth;       /* 0xA0: healthRatio <= 63. */
    u8 modeInterrupted; /* 0xA1: cleared before the mode callback (tentative). */
    u8 phase;           /* 0xA2: step inside the current state. */
    u8 animationCompletions; /* 0xA3: times the body animation finished since it started. */
    u32 timer;               /* 0xA4: frames in the current phase. */
    u8 animationFacing4, animationFacing8;
    u8 requestedState;     /* 0xAA: enum VanargandState wanted next frame (Vanargand_EnterRequestedState). */
    u8 state;              /* 0xAB: enum VanargandState, the running stateCallback. */
    u8 actionMode, actionIndex, actionPhase; /* 0xAC: the action machine (Vanargand_RunAction). */
    u8 finished;           /* 0xAF: the current action finished this frame. */
    u8 entered;            /* 0xB0: set on entering an action phase, taken on its first frame. */
    u8 stateEntered;       /* 0xB1: set by Vanargand_EnterState, taken on the state's first frame. */
    u8 animationFinished;  /* 0xB2: SceneActors_UpdateAnimation: the animation ended this frame. */
    u8 locked;
    u8 shakeFrames, shakeStrength; /* 0xB4: SceneActors_SetShake. */
    u8 animationOffset, animationMirrored;
    u16 animationSequence, previousAnimationSequence; /* 0xB8 */
    u8 unknownBC[0xC4 - 0xBC];
    u32 actionTimer;        /* 0xC4: frames in the current action phase. */
    s32 targetDistances[1]; /* 0xC8: squared planar distance to each target. */
    u8 targetBearings[1];   /* 0xCC: angle to each target. */
    u8 unknownCD[3];
    struct ContactPosition targetPosition; /* 0xD0: SceneActors_UpdateTargetMetrics. */
    s32 targetDistanceSquared, targetHeading;
    u8 targetMetricsValid, healthRatio; /* 0xE0: healthRatio is health * 128 / maxHealth. */
    u8 unknownE2[2];
    u32 effectTimer;
    u32 firstEventScript, secondEventScript; /* 0xE8: script 'c' (SceneActors_SetEventScripts). */
    s32 eventArguments[4]; /* 0xF0: extra arguments of those scripts. */
    void (*stateCallback)(void *, s32); /* 0x100: SceneActors_RunStateCallback calls it. */
    u8 (*callback)(struct VanargandPairAttack *);
    void *modeCallback; /* 0x108 */
    struct Player *players[1];               /* 0x10C: the targets (targetCount of them). */
    struct SceneVec *playerPositions[1];     /* 0x110: &players[i]->position. */
    s8 savedFacing;
    u8 unknown115[3];
    struct SceneMessageReceiver receiver; /* 0x118: SceneActors_Initialize registers it. */
    void *attachmentEffect;               /* 0x14C */
    u16 effectParameter;
    s16 effectDuration;
    u8 ambientParticle, intermittentEffect, continuousEffect;
    u8 unknown157;
    s32 defense;                              /* 0x158 */
    struct StateActorDamageEffect damageEffect; /* 0x15C: SceneActors_SetDamageCallback. */
    u8 unknown164[4];
    u8 damageReceiver[4]; /* 0x168 */
    s32 damageKind;
    int (*damageCallback)(void *, int, int); /* 0x170 */
    struct VanargandBackdrop backdrop;  /* 0x174: the BG layer that draws the body. */
    struct VanargandHeadSprite head;    /* 0x18C */
    struct PositionedArc arc; /* 0x2D0: six sprites strung from backdrop.shifted to arcEnd. */
    struct VanargandDamagePart part;
    struct MotionTrack track;
    struct VanargandAttackPair *pair;
    s32 targetCount;      /* 0x570 */
    u32 frameCounter;     /* 0x574: counted up by Vanargand_Update; the bob phase. */
    u32 impactShake;      /* 0x578 */
    void *projectilePool; /* 0x57C */
    u32 selected;
    /* 0x584: script 'a' (attack_parameters). */
    u16 bodyAttack;   /* attack of the body's colliders and the halves' default */
    u16 strikeAttack; /* the halves' attack in the strikes and a lone pincer */
    u16 pincerAttack; /* the halves' attack in a pincer with both halves */
    u16 drainDamage;
    u16 projectileAttack; /* 0x58C */
    u16 contactForce;    /* 0x58E (tentative) */
    u16 damageCallbackArgument; /* 0x590: passed to SceneActors_SetDamageCallback; nothing writes it, so 0 */
    u8 unknown592[6];
    u16 partThresholds[3]; /* 0x598: script 'S' */
    u16 phaseThresholds[3]; /* script 'V': accumulated damage that ends each phase */
    u32 hitFlags;
    s16 damage;
    s16 hitDuration;
    s16 accumulatedDamage;
    s16 flashTimer;
    s16 delay;
    s16 drainStartFrame;
    s16 repeats;
    s16 selectedHalf; /* 0x5B6 */
    u16 bobFrequency, bobShift; /* 0x5B8: the backdrop bob (Vanargand_SetOscillation). */
    u8 pad5BC[2];
    u16 unknown5BE;
    s16 proximityTimer; /* 0x5C0: frames the player has stayed within 512 units. */
    s16 lowered; /* 0x5C2: 1 while the body is down at ground height (set by the descend state, cleared by the rise). */
    u8 attackRow;    /* 0x5C4: row of sVanargandAttackRows the next attack comes from. */
    u8 attackColumn; /* 0x5C5: next column of that row. */
    u8 attackChoice; /* 0x5C6: the chosen attack (VanargandAttack_Start). */
    u8 healthLevel;  /* 0x5C7: 1 above 2/3 health, 2 above 1/3, 3 below. */
    struct ContactCollider attackCollider, radialColliders[2];
    struct ContactCollider damageSource; /* Contact collider also identifies damage numbers. */
    u16 palettes[16][16];
    u8 fadeA[0xB18 - 0x918];
    u8 fadeB[0xD18 - 0xB18];
    u8 fadeC[0xF18 - 0xD18];
    s32 paletteFrame;    /* 0xF18 */
    u32 paletteSelector; /* 0xF1C */
    u16 paletteMode;     /* 0xF20 */
    u16 paletteShift;    /* 0xF22 */
    u32 variant;
    u32 phaseScripts[3]; /* 0xF28: script 'e': run as each phase ends (VanargandScript_RunStageEvent). */
    s32 stage; /* 0xF34: 0-3, advanced as each phase script runs; picks phaseThresholds and the stage colors. */
    s32 experienceReward; /* 0xF38: -E, awarded on defeat. */
    u16 flash;
    u16 pendingCue;
    s32 debugValue; /* 0xF40 */
    void *afterimages;
};

typedef char VanargandPairAttackSizeCheck[sizeof(struct VanargandPairAttack) == 0xF48 ? 1 : -1];

static inline u32 VanargandPairAttack_TestFlags(const struct VanargandPairAttack *owner, u32 mask)
{
    return owner->flags & mask;
}

static inline void VanargandPairAttack_SetFlags(struct VanargandPairAttack *owner, u32 flags)
{
    owner->flags |= flags;
}

/* Bob of the positioned effect: sine of (frequency * tick), shifted left by amplitudeShift
   (PositionedEffect_UpdateOscillatingCoordinates). */
static inline void Vanargand_SetOscillation(struct VanargandPairAttack *p, u32 frequency,
                                            u32 amplitudeShift)
{
    p->bobFrequency = frequency;
    p->bobShift = amplitudeShift;
}

static inline void VanargandPairAttack_EnterPhase(struct VanargandPairAttack *owner, u32 phase)
{
    owner->phase = phase;
    owner->timer = 0;
}

/* StateActor_ConsumeActionEntry on the body. */
static inline u8 Vanargand_ConsumeActionEntry(struct VanargandPairAttack *owner)
{
    if (owner->entered) {
        owner->entered = 0;
        owner->finished = 0;
        return TRUE;
    }
    return FALSE;
}

/* Request STATE for the next frame (SceneActorState_SetAnimation on the body).
 * Vanargand_RequestState also stops the backdrop fade first; most action phases begin with it. */
static inline void Vanargand_SetRequestedState(struct VanargandPairAttack *owner, u32 state)
{
    owner->requestedState = state;
}

static inline void Vanargand_RequestState(struct VanargandPairAttack *owner, u32 state)
{
    Vanargand_StopBackdropFade(&owner->head.backdropFade);
    owner->requestedState = state;
}

/* SceneActorState_EnterPhase on the body: move to action phase PHASE and re-enter it. */
static inline void Vanargand_EnterActionPhase(struct VanargandPairAttack *owner, u32 phase)
{
    owner->actionPhase = phase;
    owner->actionTimer = 0;
    owner->entered = 1;
}

/* SceneActorState_StartAction on the body. */
static inline void Vanargand_StartAction(struct VanargandPairAttack *owner, u32 mode, u32 index,
                                         u32 phase)
{
    owner->actionMode = mode;
    owner->actionIndex = index;
    Vanargand_EnterActionPhase(owner, phase);
}

static inline struct VanargandAttackPair *Vanargand_GetAttackPair(struct VanargandPairAttack *owner)
{
    return owner->pair;
}

static inline u32 Vanargand_HalfState(const struct VanargandAttackPair *pair, u32 half)
{
    return half ? pair->halves[1].requestedState : pair->halves[0].requestedState;
}

void Vanargand_ResetPaletteTransition(struct VanargandPairAttack *);

/* Load the stage palette for the variant (also the leap's opening) and reset the palette
 * transition. */
static inline void Vanargand_LoadStagePalette(struct VanargandPairAttack *p,
                                              struct VanargandPairAttack *self)
{
    s32 kind = 0x6F;
    if (!p->variant)
        kind = 0x7F;
    switch (kind) {
        case 0x6F: {

            CpuSet(gPaletteBankData + 0xDE0, p->palettes, 0x04000020);
            CpuSet(p->fadeA, gBgPaletteBuffer, 0x04000068);
            Vanargand_SetStageColors(p->stage);
            break;
        }
        case 0x82:
            CpuSet(gPaletteBankData + 0x1040, p->palettes, 0x04000020);
            CpuSet(p->fadeB, gBgPaletteBuffer, 0x04000068);
            break;
        case 0x7F:
            CpuSet(gPaletteBankData + 0xFE0, p->palettes, 0x04000018);
            CpuSet(p->fadeC, gBgPaletteBuffer, 0x04000068);
            break;
        default:
            CpuSet(gPaletteBankData + 0x3240, self->palettes, 0x04000008);
            break;
    }
    Vanargand_ResetPaletteTransition(self);
}

/* Leaving reaction state 3 (the flash): restore the stage palette and stop the action
 * sequence. */
static inline void Vanargand_RestoreStagePalette(struct VanargandPairAttack *p,
                                                 struct VanargandPairAttack *self)
{
    Vanargand_LoadStagePalette(p, self);
    Vanargand_StopBackdropFade(&self->head.backdropFade);
}

/* SceneActorState_EnterAction on the body, restoring the palette when it leaves state 3. */
static inline void Vanargand_EnterState(struct VanargandPairAttack *p, s32 state,
                                           void (*callback)(void *, s32))
{
    struct VanargandPairAttack *self = p;
    // Keep the transition owner distinct from the callback installation owner.
    if (p->state == 3)
        Vanargand_RestoreStagePalette(p, self);
    {
        p->state = state;
        p->stateCallback = callback;
        p->callbackFrame = 0;
        p->stateEntered = 1;
        p->phase = 0;
        p->timer = 0;
    }
}

#endif
