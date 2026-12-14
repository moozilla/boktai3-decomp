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
    u32 argument;
    struct ContactPosition offset;
    u32 unknown88;
};

void Vanargand_StopBackdropFade(struct ScreenPaletteTransition *fade);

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
    u8 requestedAnimation; /* 0xAA: state requested for the next frame (Vanargand_ApplyRequestedMode). */
    u8 state;              /* 0xAB: enum VanargandState, the running stateCallback. */
    u8 actionMode, actionIndex, actionPhase; /* 0xAC: the action machine (Vanargand_RunModeCallback). */
    u8 finished;           /* 0xAF: the current action finished this frame. */
    u8 entered;            /* 0xB0: set on entering an action phase, taken on its first frame. */
    u8 stateEntered;       /* 0xB1: set by Vanargand_StartReaction, taken on the state's first frame. */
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
    struct AnimSprite animation;        /* 0x18C: the body's head sprite (Vanargand_InitAnimatedAttachment). */
    u8 animationResource[0x20];         /* 0x1EC: its relocated resource header. */
    struct ContactPosition spritePosition; /* 0x20C: the sprite's anchor, copied from body.position. */
    struct ContactPosition arcEnd;         /* 0x214: where the arc of sprites ends. */
    struct ScreenPaletteTransition backdropFade; /* 0x21C: BG layer 1's palette fade. */
    struct VanargandChargeSprite chargeSprite;   /* 0x234 */
    u8 unknown2C0[0x10];
    struct PositionedArc arc; /* 0x2D0: six sprites strung from backdrop.shifted to arcEnd. */
    struct VanargandDamagePart part;
    struct MotionTrack track;
    struct VanargandAttackPair *pair;
    s32 targetCount;      /* 0x570 */
    u32 frameCounter;     /* 0x574: counted up by Vanargand_Update; the bob phase. */
    u32 impactShake;      /* 0x578 */
    void *projectilePool; /* 0x57C */
    u32 selected;
    u16 parameter584;
    u16 parameter;
    u16 parameter588;
    u16 drainDamage;
    u16 projectileAttack; /* 0x58C */
    u16 contactForce;    /* 0x58E (tentative) */
    u8 pad590[0x598 - 0x590];
    u16 partThresholds[3];
    u16 thresholds[3];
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
    u16 proximityTimer; /* 0x5C0: frames the player has stayed within 512 units. */
    s16 mode;
    u8 pairState;      /* 0x5C4: row of the pair transition table (tentative). */
    u8 pairCursor;     /* 0x5C5: column of that row. */
    u8 pairTransition; /* 0x5C6: the chosen transition. */
    u8 pairLevel;      /* 0x5C7 */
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
    u32 stageQueued
        [3]; /* 0xF28: per stage (indexed by transition), tested by the queued action state. */
    s32 transition;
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

/* Enter action animation ANIMATION: stop the running action sequence, then request the
 * animation. Some forty of the body's action states begin this way. */
/* SceneActorState_SetAnimation on the body. */
static inline void Vanargand_SetActionAnimation(struct VanargandPairAttack *owner, u32 animation)
{
    owner->requestedAnimation = animation;
}

static inline void Vanargand_EnterAction(struct VanargandPairAttack *owner, u32 animation)
{
    Vanargand_StopBackdropFade(&owner->backdropFade);
    owner->requestedAnimation = animation;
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
            Vanargand_SetStageColors(p->transition);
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
    Vanargand_StopBackdropFade(&self->backdropFade);
}

/* SceneActorState_EnterAction on the body, restoring the palette when it leaves state 3. */
static inline void Vanargand_StartReaction(struct VanargandPairAttack *p, s32 state,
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
