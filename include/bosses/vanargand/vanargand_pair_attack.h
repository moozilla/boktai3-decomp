#ifndef GUARD_VANARGAND_PAIR_ATTACK_H
#define GUARD_VANARGAND_PAIR_ATTACK_H

#include "bosses/vanargand/paired_scene_actor.h"
#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/scene_event_types.h"
#include "npc/story_character/state_actor.h"
#include "bosses/boss_actor.h"
#include "engine/math/scene_vec.h"
#include "bosses/vanargand/positioned_effect_coordinates.h"
#include "bosses/vanargand/screen_palette_transition_layout.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/anim_sprite.h"
#include "engine/video/sprite.h"
#include "engine/video/display_sequence.h"
#include "bosses/vanargand/vanargand_damage_part.h"
#include "bosses/vanargand/vanargand_stage_colors.h"

struct Player;
/* The sprite whose frames Vanargand's charge sequence shows (Vanargand_InitChargeSprite). */
struct VanargandChargeSprite {
    struct DisplaySequenceSprite sprite;
    u8 animation[0x64 - 0x2C];
    struct DisplaySequenceState sequence; /* the charge sequence (Vanargand_UpdateChargeBeam) */
    void *resource;
    u32 unknown78;
    struct ContactPosition *anchor; /* the head's anchor (VanargandHeadSprite.position) */
    struct ContactPosition offset;  /* the sprite sits at anchor + offset (PositionedEffect_UpdateVectors) */
    u32 unknown88;
};

void Vanargand_StopBackdropFade(struct ScreenPaletteTransition *fade);

/* The moves (base.actionState): what the body is doing. Vanargand_RequestMove(p, move) asks for
 * one (base.actionAnimation); Vanargand_StartRequestedMove installs it the same frame from
 * sVanargandMoveHandlers, and the handler runs every frame through base.actionCallback with its
 * own step (base.reactionPhase) and step timer (base.reactionTimer). A move sets
 * base.actionFinished when it is done; the controller below reads that. Names follow what each
 * handler does (docs/bosses/vanargand.md); the game has no names of its own for them. */
enum VanargandMove {
    VANARGAND_MOVE_NONE,
    VANARGAND_MOVE_IDLE,             /* Vanargand_Idle */
    VANARGAND_MOVE_REGROW_HALF,      /* Vanargand_RegrowHalf */
    VANARGAND_MOVE_CHARGE_BEAM,      /* Vanargand_UpdateChargeBeam */
    VANARGAND_MOVE_VOLLEY,           /* Vanargand_UpdateVolley: sweeping projectiles */
    VANARGAND_MOVE_SIDE_STRIKE,      /* Vanargand_UpdateSideStrike */
    VANARGAND_MOVE_ALTERNATE_SLAM,   /* Vanargand_UpdateAlternateSlam */
    VANARGAND_MOVE_DOUBLE_IMPACT,    /* Vanargand_UpdateDoubleImpact */
    VANARGAND_MOVE_STRIKE_FLURRY,    /* Vanargand_UpdateStrikeFlurry */
    VANARGAND_MOVE_GRAB_AND_CARRY,   /* Vanargand_UpdateGrabAndCarry: a half reaches for the player
                                      * and, if it holds them, the body carries them up */
    VANARGAND_MOVE_PINCER,           /* Vanargand_UpdatePincer */
    VANARGAND_MOVE_REPEATED_PINCER,  /* Vanargand_UpdateRepeatedPincer */
    VANARGAND_MOVE_SHOCKWAVE,        /* Vanargand_UpdateShockwave */
    VANARGAND_MOVE_DESCEND,          /* Vanargand_UpdateDescend: to the arena center at ground
                                      * height (y 256); sets lowered */
    VANARGAND_MOVE_RETURN_MID,       /* Vanargand_UpdateReturnMid: to (768, 512, 768), mid height */
    VANARGAND_MOVE_LONG_HOLD,        /* Vanargand_UpdateLongHold */
    VANARGAND_MOVE_RISE,             /* Vanargand_UpdateRise: up to (640, 768, 640); clears lowered */
    VANARGAND_MOVE_DRAIN,            /* Vanargand_UpdateDrain: the held player's life goes to the body */
    VANARGAND_MOVE_RELEASE_PLAYER,   /* Vanargand_UpdateReleasePlayer */
    VANARGAND_MOVE_DASH,             /* Vanargand_UpdateDash: a run along the ground (no halves) */
    VANARGAND_MOVE_HIT_LEAP,         /* Vanargand_UpdateHitLeap: the part broke; the body leaps
                                      * back to (640, 768, 640), invulnerable */
    VANARGAND_MOVE_DEFEAT,           /* Vanargand_UpdateDefeat */
    VANARGAND_MOVE_STAGGER_LEAP,     /* Vanargand_UpdateStaggerLeap */
    VANARGAND_MOVE_RECOVER,          /* Vanargand_UpdateRecover */
    VANARGAND_MOVE_BITTEN,           /* Vanargand_UpdateBitten: held still by the player's Dark Fang
                                      * bite (Vanargand_OnDamage kind 0) until it lets go */
    VANARGAND_MOVE_KNOCKBACK,        /* Vanargand_UpdateKnockback: thrown back when Dark Fang lets
                                      * go (Vanargand_OnDamage kind 2) */
    VANARGAND_MOVE_SCRIPT_POSE_A,    /* Vanargand_HoldScriptPoseA */
    VANARGAND_MOVE_SCRIPT_POSE_B,    /* Vanargand_HoldScriptPoseB */
    VANARGAND_MOVE_SCRIPT_ROAR,      /* Vanargand_HoldScriptRoar */
    VANARGAND_MOVE_SCRIPT_POSE_C,    /* Vanargand_HoldScriptPoseC */
    VANARGAND_MOVE_WAIT_PLAYER_FREE, /* Vanargand_WaitForPlayerFree */
    VANARGAND_MOVE_PART_REVEAL,      /* Vanargand_UpdatePartReveal */
    VANARGAND_MOVE_COUNT
};

/* The controller: the brain that picks the next move. base.actionMode picks a table
 * (Vanargand_RunAction), actionPhase an entry in it; Vanargand_StartAction(p, mode, 0, phase)
 * and Vanargand_EnterActionPhase(p, phase) move it. */
enum VanargandActionMode {
    VANARGAND_MODE_FIGHT,    /* VanargandAction_RunFight: interrupts first, then enum VanargandFightPhase */
    VANARGAND_MODE_REACTION, /* VanargandAction_RunReaction: enum VanargandReactionPhase */
    VANARGAND_MODE_SCRIPTED  /* VanargandAction_RunScripted: enum VanargandScriptPhase, driven by scene commands */
};

/* Mode 0: the fight. Each phase requests its move, waits for base.actionFinished, then lets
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
    VANARGAND_REACT_BITTEN,          /* VanargandAction_Bitten: a Dark Fang bite holds the body */
    VANARGAND_REACT_KNOCKBACK,       /* VanargandAction_Knockback: Dark Fang let go */
    VANARGAND_REACT_DEFEAT           /* VanargandAction_Defeat */
};

/* Mode 2: scripted steps. A scene command picks the phase; the phase acknowledges the command
 * (Trigger_ConsumePending) when its move finishes. */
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

/* VanargandPairAttack.base.actionFlags: requests for this frame. Vanargand_RunMove (through
 * SceneActors_RunStateCallback) clears the word before the
 * move's callback runs, so a move sets the bits it wants every frame;
 * Vanargand_UpdatePresentation and the next frame's Vanargand_UpdateAnimationAndTargets act on
 * them. Bits not listed here have readers that are not understood yet. */
enum VanargandFlags {
    /* the fight controller starts a stagger (VanargandAction_CheckInterrupts): set when damage
     * crosses the stage threshold (Vanargand_ApplyPendingDamage), and by the hit leap and the
     * knockback while they run (the controller is in reaction mode then and ignores it) */
    VANARGAND_FLAG_STAGGER = 1 << 0,
    VANARGAND_FLAG_DEFEATED = 1 << 1,         /* health reached 0 */
    VANARGAND_FLAG_INVULNERABLE = 1 << 2,     /* the damage collider is off and pending damage is dropped */
    VANARGAND_FLAG_COLLIDERS_PARKED = 1 << 3, /* the attack colliders are not moved or refreshed */
    VANARGAND_FLAG_HIDE_HEAD = 1 << 4,        /* the head sprite is hidden (and the charge sprite with it) */
    VANARGAND_FLAG_NO_DAMAGE = 1 << 6,        /* SceneActors_UpdateEffects turns the damage target off */
    VANARGAND_FLAG_PART_LEAP = 1 << 16,       /* the part broke: start the hit leap (move 20) */
    VANARGAND_FLAG_PLAYER_CAUGHT = 1 << 17,   /* the grab caught and carried the player: drain next */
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

/* The Vanargand body: a task (Vanargand_Create: Task_Create(9, 0xF48)) that is also boss slot 5
 * (SceneActors_Register, SceneActors_Initialize), so it opens with the boss base every boss
 * shares (struct BossActor): the scene body, health, the controller (actionMode, actionIndex,
 * actionPhase) and the move (actionState with its actionCallback, reactionPhase and
 * reactionTimer). Its own data begins at 0x174. */
struct VanargandPairAttack {
    struct BossActor base; /* 0x000-0x174: the boss base (bosses/boss_actor.h) */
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
    return owner->base.actionFlags & mask;
}

static inline void VanargandPairAttack_SetFlags(struct VanargandPairAttack *owner, u32 flags)
{
    owner->base.actionFlags |= flags;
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
    owner->base.reactionPhase = phase;
    owner->base.reactionTimer = 0;
}

/* StateActor_ConsumeActionEntry on the body. */
static inline u8 Vanargand_ConsumeActionEntry(struct VanargandPairAttack *owner)
{
    if (owner->base.actionEnter) {
        owner->base.actionEnter = 0;
        owner->base.actionFinished = 0;
        return TRUE;
    }
    return FALSE;
}

/* Request STATE for the next frame (SceneActorState_SetAnimation on the body).
 * Vanargand_RequestMove also stops the backdrop fade first; most action phases begin with it. */
static inline void Vanargand_SetRequestedMove(struct VanargandPairAttack *owner, u32 state)
{
    owner->base.actionAnimation = state;
}

static inline void Vanargand_RequestMove(struct VanargandPairAttack *owner, u32 state)
{
    Vanargand_StopBackdropFade(&owner->head.backdropFade);
    owner->base.actionAnimation = state;
}

/* SceneActorState_EnterPhase on the body: move to action phase PHASE and re-enter it. */
static inline void Vanargand_EnterActionPhase(struct VanargandPairAttack *owner, u32 phase)
{
    owner->base.actionPhase = phase;
    owner->base.actionTimer = 0;
    owner->base.actionEnter = 1;
}

/* SceneActorState_StartAction on the body. */
static inline void Vanargand_StartAction(struct VanargandPairAttack *owner, u32 mode, u32 index,
                                         u32 phase)
{
    owner->base.actionMode = mode;
    owner->base.actionIndex = index;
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
static inline void Vanargand_EnterMove(struct VanargandPairAttack *p, s32 state,
                                           void (*callback)(void *, s32))
{
    struct VanargandPairAttack *self = p;
    // Keep the transition owner distinct from the callback installation owner.
    if (p->base.actionState == 3)
        Vanargand_RestoreStagePalette(p, self);
    {
        p->base.actionState = state;
        p->base.actionCallback = callback;
        p->base.callbackFrame = 0;
        p->base.actionChanged = 1;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
}

#endif
