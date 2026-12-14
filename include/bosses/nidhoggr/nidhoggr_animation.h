#ifndef GUARD_BOSSES_NIDHOGGR_NIDHOGGR_ANIMATION_H
#define GUARD_BOSSES_NIDHOGGR_NIDHOGGR_ANIMATION_H
#include "global.h"
#include "bosses/nidhoggr/nidhoggr_effect_pool.h"
#include "player/target_registry/target_registry.h"
#include "engine/video/sprite.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/contact_collider.h"
#include "engine/video/anim_sprite.h"
#include "scene/actor/scene_event_dispatch.h"

/* Tentative: Nidhoggr, a dragon boss task (allocated at 0x72FC bytes, Task_Create(8, ...)).
 * It has 26 body-segment "parts", each with its own animation row, collider and small
 * extra record, but only 9 of them track independent hit points (the rest are purely
 * cosmetic). `mode` selects one of its ~19 high-level behaviors (entrance, two attack
 * phases, retreat, cutscene reactions, ...) via the table at gNidhoggrBehaviorCallbacks, and `state`
 * is the sub-state within whichever behavior is active. Field names are provisional
 * (confidence=low); several short byte/word fields, and most of the suspended-object
 * and terrain-cell sub-regions, are still guesses. */

/* `mode`: index into gNidhoggrBehaviorCallbacks, set only by Nidhoggr_SetBehavior.
 * The full battle (pilot-nidhoggr-full-battle) runs WAITING, ENTRANCE, FIRST_PARTS,
 * SECOND_PHASE_TRANSITION, SECOND_PARTS, SLOW_RETURN, TIMED_ATTACK, LEFTWARD_RETREAT,
 * DEPARTURE. Nothing selects RETREAT, EFFECT_ATTACK_8 or EFFECT_ATTACK_9 (BUGS D45). */
enum NidhoggrBehavior {
    NIDHOGGR_BEHAVIOR_WAITING,                 /* Nidhoggr_InitWaitingPose */
    NIDHOGGR_BEHAVIOR_ENTRANCE,                /* Nidhoggr_UpdateEntrance */
    NIDHOGGR_BEHAVIOR_FIRST_PARTS,             /* Nidhoggr_UpdateFirstPartPhase: five parts */
    NIDHOGGR_BEHAVIOR_SECOND_PHASE_TRANSITION, /* Nidhoggr_UpdateSecondPhaseTransition */
    NIDHOGGR_BEHAVIOR_SECOND_PARTS,            /* Nidhoggr_UpdateSecondPartPhase: nine parts */
    NIDHOGGR_BEHAVIOR_SLOW_RETURN,             /* Nidhoggr_UpdateSlowReturn */
    NIDHOGGR_BEHAVIOR_TIMED_ATTACK,            /* Nidhoggr_UpdateTimedAttackSequence: the two groups */
    NIDHOGGR_BEHAVIOR_RETREAT,                 /* Nidhoggr_UpdateRetreat: never selected */
    NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8,         /* Nidhoggr_UpdateEffectAttack: never selected */
    NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_9,         /* Nidhoggr_UpdateEffectAttack: never selected */
    NIDHOGGR_BEHAVIOR_EFFECT_ATTACK,           /* Nidhoggr_UpdateEffectAttack */
    NIDHOGGR_BEHAVIOR_FAST_RETURN,             /* Nidhoggr_UpdateFastReturn */
    NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT,        /* Nidhoggr_UpdateLeftwardRetreat: life gone */
    NIDHOGGR_BEHAVIOR_OFFSCREEN,               /* Nidhoggr_InitOffscreenPose */
    NIDHOGGR_BEHAVIOR_DESCENDING_EXIT,         /* Nidhoggr_UpdateDescendingExit */
    NIDHOGGR_BEHAVIOR_RIGHTWARD_PASS,          /* Nidhoggr_UpdateRightwardPass */
    NIDHOGGR_BEHAVIOR_LEFTWARD_EXIT,           /* Nidhoggr_UpdateLeftwardExit */
    NIDHOGGR_BEHAVIOR_DEPARTURE,               /* Nidhoggr_UpdateDepartureTransition */
    NIDHOGGR_BEHAVIOR_ARRIVAL,                 /* Nidhoggr_UpdateArrival */
};

/* Part animation state indexes into the dispatcher table at 0824F364. */
enum NidhoggrPartAnimation {
    NIDHOGGR_PART_ANIM_NONE = 0,
    NIDHOGGR_PART_ANIM_REVEAL_FOUR = 1,
    NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTEEN = 2,
    NIDHOGGR_PART_ANIM_EFFECT_FIVE = 3,
    NIDHOGGR_PART_ANIM_HIDE_FOUR = 4,
    NIDHOGGR_PART_ANIM_REVEAL_SIX = 6,
    NIDHOGGR_PART_ANIM_HOLD_FRAME_TWENTY = 7,
    NIDHOGGR_PART_ANIM_EFFECT_SEVEN = 8,
    NIDHOGGR_PART_ANIM_HIDE_SIX = 9,
    NIDHOGGR_PART_ANIM_REVEAL_EIGHT = 11,
    NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTY_ONE = 12,
    NIDHOGGR_PART_ANIM_EFFECT_NINE = 13,
    NIDHOGGR_PART_ANIM_HIDE_EIGHT = 14,
};

enum NidhoggrPartSequenceDelay {
    NIDHOGGR_PART_SEQUENCE_FOUR_DELAY = 40,
    NIDHOGGR_PART_SEQUENCE_SIX_DELAY = 50,
    NIDHOGGR_PART_SEQUENCE_EIGHT_DELAY = 20,
};

struct NidhoggrTerrainCell {
    u8 unknown0[6];
    u16 flags;
    u8 unknown8[0x10 - 8];
};

struct Nidhoggr {
    struct Task task;                   /* 0x00 */
    struct SceneEventReceiver receiver; /* 0x18 */
    u8 unknown40[0x4C - 0x40];
    u32 actorId;                  /* 0x4C: id used for SceneMessages/MessageQueue routing */
    void *bgScript;               /* 0x50: ScriptProc_Start handle for the background layers */
    struct NidhoggrEffectPool effectPool; /* 0x54 */
    struct ContactPosition pos;           /* 0x5404: current world position */
    struct ContactPosition basePos; /* 0x540C: anchor/base position that sway offsets add to */
    s16 speed;                      /* 0x5414 */
    s16 bgScrollX;                  /* 0x5416 */
    s16 bgScrollY;                  /* 0x5418 */
    u8 unknown541A[0x541C - 0x541A];
    struct AnimSpriteResource animHdr;                /* 0x541C: shared keyframe/resource header for all part rows */
    struct AnimSprite rows[26]; /* 0x543C: one per body segment */
    struct ContactCollider timedCollider;       /* 0x5DFC: refreshed each frame in Update while
                                                 * flags[0] counts down */
    struct ContactCollider attackColliders[26]; /* 0x5E50: one per part */
    struct ContactCollider colliders[26];  /* 0x66D8 */
    struct MotionTarget partExtra[26]; /* 0x6F60 */
    struct NidhoggrTerrainCell
        terrainCells[2];      /* 0x7100: registered via TerrainModifiers_RegisterCell */
    struct SpriteRenderResource suspendedAnim; /* 0x7120 */
    struct DisplaySequenceSprite suspendedSprite; /* 0x713C */
    struct ContactCollider suspendedCollider; /* 0x7168 */
    u8 suspendedState;          /* 0x71BC: descent/retraction/shake sub-state */
    u8 terrainCellsRegistered;  /* 0x71BD */
    u8 attackActive;            /* 0x71BE: timed-attack collider active latch */
    u8 unknown71BF;
    u16 suspendedTimer; /* 0x71C0 */
    u8 partState[26];   /* 0x71C2: per-part state (Nidhoggr_ChangeCompletedPartState) */
    u8 rowInitFlag[26]; /* 0x71DC: per-row "keyframes loaded" latch, indexed like rows[] */
    u8 rowCounter[26];  /* 0x71F6: per-row counter bumped by Nidhoggr_UpdatePartMotion */
    u8 rowDoneFlag[26]; /* 0x7210: per-row "animation finished" latch */
    u8 rowBlink[26];    /* 0x722A: per-row blink countdown */
    s16 timer;          /* 0x7244: generic frame counter for the current state */
    u16 timer2;         /* 0x7246: a second, apparently independent frame counter
                                          * used the same way by a different set of behaviors */
    u8 active;          /* 0x7248 */
    u8 mode;   /* 0x7249: top-level behavior select (Nidhoggr_SetBehavior); drives gNidhoggrBehaviorCallbacks */
    u8 state;  /* 0x724A: sub-state within the current behavior */
    u8 bgMode; /* 0x724B: Nidhoggr_SetBackgroundMode's current mode */
    u8 flags[9];        /* 0x724C: per-part misc flags (meaning mostly unconfirmed) */
    /* 0x7255: each part's attack sequence (Nidhoggr_UpdatePartSequences): 0 idle, 1 reveal, then
     * fire and hold steps, 8-9 hide. Destroying the part resets it to 0. Measured
     * (pilot-nidhoggr-full-battle): steps 2-9 run while the part keeps its hp. */
    u8 partSequence[9];
    u8 shuffleCursor;   /* 0x725E: Nidhoggr_GetNextShuffledPart index */
    u8 shuffleOrder[9]; /* 0x725F */
    u8 unknown7268[0x7268 - 0x7268];
    u16 maxLife;     /* 0x7268: option -l, default 4000 */
    u16 maxHp;       /* 0x726A: option -g, default 100; per-part max hp */
    s16 optionY;     /* 0x726C: option -Y, default 1000 */
    u16 attackPower; /* 0x726E: option -A, default 40; suspended object's collider power */
    u16 optionD;     /* 0x7270: option -D, default 20 */
    u16 optionE;     /* 0x7272: option -E, default 100 */
    s16 optionS;     /* 0x7274: option -S, default 0 */
    s16 life;        /* 0x7276: boss total life (option -l, kept twice) */
    u8 unknown7278[0x7278 - 0x7278];
    s16 hp[9];    /* 0x7278: per-part current hp */
    s16 groupHp[2]; /* 0x728A: the two body groups' hp, scaled from optionY */
    u8 unknown728E[0x7290 - 0x728E];
    struct ContactPosition
        cameraPos; /* 0x7290: current camera position (ApproachCameraTarget eases toward cameraTarget) */
    struct ContactPosition cameraTarget; /* 0x7298: configured camera target */
    u16 targetSourceX, targetSourceY,
        targetSourceZ; /* 0x72A0: option -c (two) or -f (three) values */
    u8 targetMode;     /* 0x72A6: 0 if configured via -c, 1 via -f */
    u8 unknown72A7;
    s32 posOffsetX;         /* 0x72A8: coarse horizontal motion, stepped by posOffsetXVelocity */
    s32 swayX;              /* 0x72AC: small bounded horizontal sway, stepped by swayXVelocity */
    s32 posOffsetZ;         /* 0x72B0: coarse depth motion, stepped by posOffsetZVelocity */
    s32 posOffsetXVelocity; /* 0x72B4 */
    s32 swayXVelocity;      /* 0x72B8 */
    s32 posOffsetZVelocity; /* 0x72BC */
    u32 script;             /* 0x72C0: option -e; a script key to call when a cutscene departs */
    u8 paletteTransition[0x38]; /* 0x72C4 */
};

typedef char NidhoggrSizeCheck[sizeof(struct Nidhoggr) == 0x72FC ? 1 : -1];

/* Bit 2 of a part collider's flags disables it. */
static inline void Nidhoggr_DisablePartCollider(struct ContactCollider *collider)
{
    collider->flags |= 4;
}

static inline void Nidhoggr_SetPartExtraFlags(struct MotionTarget *extra, u32 mask)
{
    extra->flags |= mask;
}

/* Defined outside this unit's range; callers disagree on its exact signature. */
s32 Nidhoggr_ChangeCompletedPartState(void *, s32, s32);

/* Declared once here so every caller in this unit (which may come before or after the
 * definition in ROM order) agrees on the signature. */
void Nidhoggr_ActivateRandomPart(struct Nidhoggr *);
void Nidhoggr_ApproachCameraTarget(struct Nidhoggr *);
void Nidhoggr_CheckActivationTriggers(struct Nidhoggr *);
void Nidhoggr_ClearTargetValues(struct Nidhoggr *);
s32 Nidhoggr_Destroy(struct Nidhoggr *);
s32 Nidhoggr_DestroyCutscene(struct Nidhoggr *);
void Nidhoggr_DestroyParts(struct Nidhoggr *);
void Nidhoggr_DestroySuspendedObjectSprite(struct Nidhoggr *);
s32 Nidhoggr_GetNextShuffledPart(struct Nidhoggr *);
s32 Nidhoggr_Init(struct Nidhoggr *, s32, s32);
void Nidhoggr_InitBackgrounds(struct Nidhoggr *);
void Nidhoggr_InitBobbingMotion(struct Nidhoggr *, s32, s32);
void Nidhoggr_InitFirstPhaseParts(struct Nidhoggr *);
void Nidhoggr_InitRelativeMotion(struct Nidhoggr *, s32, s32);
void Nidhoggr_InitSuspendedObject(struct Nidhoggr *);
u32 Nidhoggr_IsSuspendedObjectHidden(struct Nidhoggr *);
u32 Nidhoggr_IsSuspendedObjectReady(struct Nidhoggr *);
void Nidhoggr_ReadOptions(struct Nidhoggr *);
void Nidhoggr_RegisterTerrainCells(struct Nidhoggr *);
void Nidhoggr_ResetAllPartHealth(struct Nidhoggr *);
void Nidhoggr_SetBackgroundMode(struct Nidhoggr *, u32);
void Nidhoggr_SetBehavior(struct Nidhoggr *, s32);
void Nidhoggr_SetConfiguredTargetValues(struct Nidhoggr *);
void Nidhoggr_SetTerrainCellFlag40(struct Nidhoggr *);
void Nidhoggr_ShufflePartOrder(struct Nidhoggr *);
void Nidhoggr_StartSuspendedObjectDescent(struct Nidhoggr *);
void Nidhoggr_StartSuspendedObjectRetraction(struct Nidhoggr *);
void Nidhoggr_StartSuspendedObjectShake(struct Nidhoggr *);
void Nidhoggr_TrackPlayerDepth(struct Nidhoggr *);
void Nidhoggr_UnregisterTerrainCells(struct Nidhoggr *);
s32 Nidhoggr_Update(struct Nidhoggr *);
void Nidhoggr_UpdateAnchoredSway(struct Nidhoggr *, s32, s32);
void Nidhoggr_UpdateBackgroundScroll(struct Nidhoggr *);
s32 Nidhoggr_UpdateCutscene(struct Nidhoggr *);
void Nidhoggr_UpdateHorizontalSway(struct Nidhoggr *);
void Nidhoggr_UpdateState(struct Nidhoggr *);
void Nidhoggr_UpdateWideSway(struct Nidhoggr *);
void Nidhoggr_ActivateRandomParts2(struct Nidhoggr *);

#endif
