#ifndef GUARD_RATATOSK_H
#define GUARD_RATATOSK_H

#include "global.h"
#include "engine/task.h"
#include "engine/video/anim_sprite.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "scene/actor/scene_event_types.h"
#include "scene/camera/camera_tracking.h"
#include "scene/collision/contact_collider.h"
#include "scene/collision/contact_position.h"
#include "scene/actor/scene_actor_components.h"

/* Field meanings are provisional (confidence=low) unless a comment says where they come from.
 * docs/bosses/ratatosk.md describes the boss. */

/* A sun-orb point (0xD18) or target slot (0xDF0). */
struct RatatoskSlot {
    s32 active;
    struct ContactPosition position;
    u32 anchorDistance; /* 0xC: squared distance to the boss's anchor. */
    u32 distance; /* 0x10: squared distance to the player, tested against 0x3FFF by the sun-orb player transfer. */
    u8 unknown14[4];
};

/* 0x3AC: motion interpolation whose current point is at +0x20 (Math_SetMotionPosition,
 * PolarInterpolation_SetCurrentFromPoint). */
struct RatatoskMotion {
    u8 unknown0[0x20];
    struct ContactPosition position;
    u8 unknown28[8];
};

struct Player;

/* The Ratatosk boss: one task block (Ratatosk_Create: Task_Create(8, 0xF30)), registered as scene
 * actor 4. Offsets 0x48-0x178 are the head every boss of this family shares with the scene-actor
 * framework in src/scene/actor/scene_actors.c (SceneActors_Initialize, _SetHealthLimits,
 * _UpdateTargetMetrics, _StartAnimation, _RunStateCallback write these members on this block);
 * the names follow that framework's view, struct StateActor (state_actor.h), at the same
 * offsets. Past 0x178 the layout is Ratatosk's own. */
struct Ratatosk {
    struct Task task;
    /* 0x18: no reader or writer found, neither in the Ratatosk units nor in the shared
     * framework the boss calls. */
    u8 unknown18[0x30];
    struct SceneActorBody body; /* 0x48: direction (0x51) gives facing and facing8. */
    u32 callbackFrame;          /* 0x90: frames the current move callback has run. */
    s16 health, maxHealth;      /* 0x94: SceneActors_SetHealthLimits. */
    u16 extraHealth;            /* 0x98: script keyword 'l', second value. */
    u8 vulnerable;              /* 0x9A */
    u8 registrySlot;            /* 0x9B: 4, the scene-actor slot (SceneActors_Initialize). */
    u32 flags;                  /* 0x9C: enum RatatoskFlags. */
    /* 0xA0: health at or below half (healthRatio <= 63), set by SceneActors_UpdateTargetMetrics;
     * Ratatosk_Update picks a new destination when it changes. */
    u8 lowHealth;
    u8 behaviorFlag;  /* 0xA1: cleared before each Ratatosk_UpdateBehavior dispatch. */
    u8 reactionPhase; /* 0xA2: step of the current move. */
    u8 animationCompletions;
    u32 reactionTimer;  /* 0xA4: frames in reactionPhase. */
    u8 facing, facing8; /* 0xA8: four- and eight-way facing from body.direction. */
    /* 0xAA: the move the behavior requests this frame (enum RatatoskMove); cleared every
     * frame, started by Ratatosk_InitRequestedState. */
    u8 actionAnimation;
    u8 actionState; /* 0xAB: the move running now (enum RatatoskMove). */
    /* 0xAC: the behavior state machine: mode (enum RatatoskMode) selects a table, index a
     * subtable (always 0), phase the handler (enum RatatoskAttack in combat,
     * enum RatatoskScriptedPhase when scripted). */
    u8 actionMode, actionIndex, actionPhase;
    u8 actionFinished; /* 0xAF: the requested move finished. */
    u8 actionEnter;    /* 0xB0: first frame of a behavior phase. */
    u8 actionChanged;  /* 0xB1: first frame of a move. */
    u8 unknownB2;
    u8 locked; /* 0xB3: the cutscene Ratatosk (script keyword 'i'): no colliders or camera. */
    u8 shakeFrames, shakeStrength;         /* 0xB4: SceneActors_SetShake. */
    u8 animationOffset, animationMirrored; /* 0xB6: SceneActors_StartAnimation. */
    u16 animationSequence, previousAnimationSequence;
    u32 contactAttack, contactFlags; /* 0xBC: cleared every frame by the collider update. */
    u32 actionTimer;                 /* 0xC4: frames in the current behavior phase. */
    s32 playerDistance;              /* 0xC8: squared distance to playerPosition. */
    u8 requestedAngle;               /* 0xCC: the heading toward the player. */
    u8 unknownCD[3];
    struct ContactPosition targetPosition;    /* 0xD0 */
    s32 targetDistanceSquared, targetHeading; /* 0xD8: SceneActors_UpdateTargetMetrics. */
    u8 targetMetricsValid;
    u8 healthRatio;       /* 0xE1: health * 128 / maxHealth. */
    u8 contactHundredths; /* 0xE2: passed to PlayerStats_AddContactHundredths on a hit. */
    u8 unknownE3;
    u32 presentationFrames; /* 0xE4: counted up every frame by the collider update. */
    u32 firstEventScript, secondEventScript; /* 0xE8: script keyword 'e'. */
    s32 eventArguments[4];                   /* 0xF0 */
    void (*actionCallback)(void);            /* 0x100: the running move. */
    void *actionTryUpdate;                   /* 0x104: called through Callback_InvokeActor. */
    void *actionReset;                       /* 0x108 */
    struct Player *player;                   /* 0x10C: the target player. */
    const struct ContactPosition *playerPosition;
    s8 savedAngle; /* 0x114 */
    u8 unknown115[3];
    /* 0x118: scene commands sent to receiver kind 4 (Ratatosk_DispatchSceneCommands). */
    struct SceneMessageReceiver receiver;
    void *attachment; /* 0x14C: Ratatosk_PlayAttachmentEffect. */
    s16 attachmentParams[2];
    u8 unknown154[4];
    s32 defense;                 /* 0x158: SceneActors_SetDamageCallback. */
    u8 damageRegistration[0x10]; /* 0x15C: the TargetRegistry node. */
    s32 damageKind;              /* 0x16C */
    void *damageCallback;        /* 0x170: Ratatosk_ApplyDamageReaction. */
    u8 unknown174[8];
    s32 actionCounter; /* 0x17C: frames or events counted by the current action. */
    s32 sequence;      /* 0x180: step of the current action's sequence. */
    u32 sequenceDone; /* 0x184: the current attack finished; the attack selection picks the next. */
    struct ContactCollider hurtCollider;         /* 0x188: Ratatosk_InitHurtCollider. */
    struct ContactCollider bodyCollider;         /* 0x1DC: Ratatosk_InitBodyCollider. */
    struct ContactCollider frontCollider;        /* 0x230: Ratatosk_InitFrontCollider. */
    struct ContactCollider outerCollider;        /* 0x284: Ratatosk_InitOuterCollider. */
    struct ContactCollider wideBodyCollider;     /* 0x2D8: Ratatosk_InitWideBodyCollider. */
    struct AnimSpriteResource animationResource; /* 0x32C: sprite resource FB81. */
    /* 0x34C: the body sprite. Its position is where the colliders, shadow and effects are
     * placed (the body position raised by `distance`). */
    struct AnimSprite animation;
    struct RatatoskMotion motionPath;   /* 0x3AC */
    struct CameraTracking camera;       /* 0x3DC */
    struct ScaledShadow shadow;         /* 0x40C */
    u8 paletteAnimation[0x494 - 0x478]; /* 0x478: AnimData_SelectPaletteBank. */
    u32 displayResource;
    u8 unknown498[4];
    s32 animationIndex; /* 0x49C: the debug move viewer's move (RATATOSK_ATTACK_DEBUG). */
    u8 unknown4A0[0x4AC - 0x4A0];
    s8 blendStep; /* 0x4AC: palette blend position, 0 to 1 << blendShift. */
    u8 blendReturning;
    u8 blendMode; /* 0x4AE: 1 fade in, 2 fade out, 3 and 4 pulse. */
    u8 blendShift;
    u32 blendBank; /* 0x4B0 */
    u8 unknown4B4[4];
    u16 paletteBase[0x100]; /* 0x4B8: sixteen 16-color palettes each. */
    u16 paletteNormal[0x100];
    u16 paletteAlternate[0x100];
    u16 paletteAlternate2[0x100]; /* 0xAB8 */
    u8 unknownCB8[4];
    u32 unknownCBC;   /* only ever cleared (every frame, by the collider update). */
    u32 frontContact; /* 0xCC0: the front collider touched something this frame. */
    u8 unknownCC4[4];
    s32 cloneTimer;                   /* 0xCC8 */
    struct ContactPosition points[9]; /* 0xCCC: path points from script keyword 'm'. */
    u8 unknownD14[4];
    struct RatatoskSlot orbPoints[9]; /* 0xD18 */
    /* 0xDF0: the searches run over four target slots; the fourth one's unused last word
     * holds the two selections. */
    struct RatatoskSlot targets[3];
    u8 unknownE38[0xE4C - 0xE38];
    s16 selectedPoint, selectedTarget; /* 0xE4C */
    s16 distance;
    s16 scaleX, scaleZ; /* 0xE52: sprite scale, cleared by the directional animation update. */
    s16 scaleSpeed;
    s16 scaleMode;                      /* 0xE58: 0 normal, 1 stretched (960 by 1440). */
    u16 repeat;                         /* 0xE5A */
    struct ContactPosition destination; /* 0xE5C */
    struct ContactPosition center;      /* 0xE64 */
    u16 duration;                       /* 0xE6C */
    s16 frameDamage;                    /* 0xE6E: cleared every frame by the collider update. */
    u8 motionFlag;
    u8 unknownE71;
    u8 targetAngle; /* 0xE72 */
    u8 phaseTimer;
    s16 hitTimer;     /* 0xE74 */
    s16 terrainTimer; /* 0xE76 */
    s16 damageWindow; /* 0xE78 */
    s16 repeatHits;
    s16 flashTimer;    /* 0xE7C */
    s16 transferDelay; /* 0xE7E: sun-orb player transfer countdown. */
    s16 interruptLock;
    s16 transferArmed;
    s16 timer;    /* 0xE84 */
    s16 orbTimer; /* 0xE86 */
    s16 hasOrb;   /* 0xE88 */
    s16 previousAngle;
    s16 ended;
    s16 pattern;
    s16 choice;
    s16 previousOrb;
    s16 stateParameter; /* 0xE94 */
    s16 healthPhase;    /* 0xE96 */
    u32 lastAttack;
    s16 bodyAttack[3];       /* 0xE9C: attack, damage and kind of the body and outer colliders. */
    s16 frontAttack[3];      /* 0xEA2 */
    s16 attackEA8[3];        /* 0xEA8 */
    s16 wideAttack[3];       /* 0xEAE */
    s16 projectileAttack[3]; /* 0xEB4: homing projectile primary collider. */
    s16 secondaryAttack[3];  /* 0xEBA */
    s16 alternateAttack[3];  /* 0xEC0 */
    s16 cloneAttack[6];      /* 0xEC6 */
    u16 experienceReward; /* 0xED2: script keyword X (default 1000), Player_AddExperience at defeat. */
    u16 invulnerability; /* 0xED4 */
    s16 damageTimer;     /* 0xED6: shows the hurt palette while positive. */
    u16 fade;            /* 0xED8 */
    s16 projectileCount;
    s16 cloneCount;
    s16 waitTimer; /* 0xEDE */
    s16 particleTimer;
    s16 orbReady;      /* 0xEE2 */
    s16 paletteToggle; /* 0xEE4 */
    s16 angleLimit;
    /* 0xEE8: the interrupted attack (actionPhase) with its actionCounter, callbackFrame and
     * sequence, kept by Ratatosk_BeginInterruptState and the knockback; savedAttack also steers
     * the next attack choice. */
    u32 savedCounter, savedFrame, savedAttack, savedSequence;
    s16 pendingAttack; /* 0xEF8 */
    s16 gate;
    u16 range[3]; /* 0xEFC */
    u8 unknownF02[2];
    s32 interval; /* 0xF04 */
    u32 incomingDamage;
    s16 contactValue; /* 0xF0C */
    s16 orbParameter;
    struct ContactPosition shotTarget; /* 0xF10: point tracked by the homing shots. */
    void *homingProjectiles;           /* 0xF18 */
    void *playerClones;
    void *particles;
    void *animatedParticles;
    void *sceneProjectiles;
    void *sunOrbs; /* 0xF2C */
};

typedef char RatatoskSizeCheck[sizeof(struct Ratatosk) == 0xF30 ? 1 : -1];

/* actionMode: which table Ratatosk_UpdateBehavior runs. */
enum RatatoskMode {
    RATATOSK_MODE_COMBAT, /* Ratatosk_UpdateCombatMode: attack selection, enum RatatoskAttack */
    RATATOSK_MODE_INACTIVE, /* Ratatosk_UpdateInactiveMode: held, flinching, enum RatatoskInactivePhase */
    RATATOSK_MODE_SCRIPTED, /* Ratatosk_UpdateScriptedMode: scene commands, enum RatatoskScriptedPhase */
};

/* actionPhase in combat mode: the attack handlers of Ratatosk_UpdateAttackSelection. The names of
 * attacks 4, 5 and 7 are the in-game hint text's (script 979: "Shadow Puppeteer", "Puppeteer",
 * "Chakram"). */
enum RatatoskAttack {
    RATATOSK_ATTACK_DEBUG_VIEWER,       /* R cycles the moves, L dashes; never selected in play */
    RATATOSK_ATTACK_FACE_PLAYER,        /* stand facing the player for one idle loop */
    RATATOSK_ATTACK_RELOCATE,           /* stretch up, dash to `destination` */
    RATATOSK_ATTACK_HOMING_RING,        /* lash: a ring of homing projectiles around the player */
    RATATOSK_ATTACK_SHADOW_PUPPETEER,   /* player clones around the player, Ratatosk hides */
    RATATOSK_ATTACK_PUPPETEER,          /* pull the player in, then the whip */
    RATATOSK_ATTACK_SUN_ORB,            /* raise a sun orb at the point nearest the player */
    RATATOSK_ATTACK_CHAKRAM,            /* dash away, throw the chakram three times */
    RATATOSK_ATTACK_SUN_ORB_RELOCATION, /* move the sun orb */
    RATATOSK_ATTACK_TAUNT,              /* whip spin (flag 0x200000) */
    RATATOSK_ATTACK_RETREAT,            /* jump beside the player, whip, flee (flag 0x400000) */
    RATATOSK_ATTACK_REPEATED_RETREAT,   /* the retreat, repeated */
};

/* actionPhase in inactive mode (Ratatosk_UpdateInactiveState). */
enum RatatoskInactivePhase {
    RATATOSK_INACTIVE_HELD,            /* knocked back while flag 1 stays set */
    RATATOSK_INACTIVE_WAIT,            /* nothing; count frames */
    RATATOSK_INACTIVE_FLINCH,          /* the flinch move */
    RATATOSK_INACTIVE_FLINCH_RECOVERY, /* recover, then back to combat */
    RATATOSK_INACTIVE_EFFECT,          /* a 120-frame status effect, then back to combat */
};

/* actionPhase in scripted mode (Ratatosk_UpdateScriptedState): each plays one move and
 * acknowledges the scene command that chose it (Ratatosk_DispatchSceneCommands maps the
 * command kinds onto these). */
enum RatatoskScriptedPhase {
    RATATOSK_SCRIPTED_STAND,
    RATATOSK_SCRIPTED_IDLE,
    RATATOSK_SCRIPTED_IDLE_EIGHT_WAY,
    RATATOSK_SCRIPTED_STRETCH,
    RATATOSK_SCRIPTED_DASH,
    RATATOSK_SCRIPTED_KNOCKBACK,
    RATATOSK_SCRIPTED_DEFEAT,
    RATATOSK_SCRIPTED_POSE,
    RATATOSK_SCRIPTED_LASH,
    RATATOSK_SCRIPTED_RAISE_RING,
    RATATOSK_SCRIPTED_TWIRL_THEN_IDLE,
    RATATOSK_SCRIPTED_GESTURE,
    RATATOSK_SCRIPTED_POSE_VARIANT,
    RATATOSK_SCRIPTED_VANISH_THEN_STAND,
    RATATOSK_SCRIPTED_APPEAR_THEN_IDLE,
    RATATOSK_SCRIPTED_TWIRL,
    RATATOSK_SCRIPTED_FADE_SHAKE_THEN_IDLE,
    RATATOSK_SCRIPTED_SHAKE_THEN_STAND,
    RATATOSK_SCRIPTED_CHAKRAM_POSE,
    RATATOSK_SCRIPTED_HURT_POSE,
    RATATOSK_SCRIPTED_CHAKRAM_POSE_SHORT,
    RATATOSK_SCRIPTED_WHIP_SPIN,
    RATATOSK_SCRIPTED_TURN,
};

/* actionAnimation / actionState: the moves of sRatatoskReactionHandlers
 * (Ratatosk_InitRequestedState). A move picks the sprite sequence of resource FB81 and runs
 * until it sets actionFinished. Names come from what each handler does and from the sequence
 * it shows (build a contact sheet with tools/assets/sprites.py). */
enum RatatoskMove {
    RATATOSK_MOVE_NONE,
    RATATOSK_MOVE_IDLE,             /* sequence 0, four-way */
    RATATOSK_MOVE_IDLE_EIGHT_WAY,   /* sequence 2 */
    RATATOSK_MOVE_STRETCH,          /* toggle scaleMode: grow tall or shrink back */
    RATATOSK_MOVE_DASH,             /* to `destination` in `duration` frames, afterimages */
    RATATOSK_MOVE_DASH_FOUR_WAY,    /* the same with sequence 20 */
    RATATOSK_MOVE_SUMMON_LASH,      /* sequence 7: homing ring or clones at frame 57 */
    RATATOSK_MOVE_WHIP,             /* sequence 9: the Dark Whip */
    RATATOSK_MOVE_RAISE_RING_FLASH, /* sequence 8 with a palette flash */
    RATATOSK_MOVE_VOLLEY,           /* sequences 17-20: thrown orbs */
    RATATOSK_MOVE_CHAKRAM,          /* sequence 13: a homing chakram throw */
    RATATOSK_MOVE_SUN_ORB_SUMMON,   /* sequence 15 */
    RATATOSK_MOVE_SUN_ORB_RAISE,    /* sequence 16 */
    RATATOSK_MOVE_VANISH,
    RATATOSK_MOVE_APPEAR,
    RATATOSK_MOVE_DEFEAT,
    RATATOSK_MOVE_FLINCH, /* sequence 29 */
    RATATOSK_MOVE_FLINCH_RECOVERY,
    RATATOSK_MOVE_KNOCKBACK,
    RATATOSK_MOVE_WHIP_SPIN,    /* sequence 31 with particles */
    RATATOSK_MOVE_GESTURE_LONG, /* sequence 33, 120 frames */
    RATATOSK_MOVE_POSE,         /* sequence 32, 60 frames */
    RATATOSK_MOVE_POSE_VARIANT,
    RATATOSK_MOVE_STAND_TRANSLUCENT, /* sequence 32, flag 0x40000 */
    RATATOSK_MOVE_GESTURE,           /* sequences 33-35 by stateParameter */
    RATATOSK_MOVE_GESTURE_SHORT,     /* sequence 33, 16 frames */
    RATATOSK_MOVE_LASH,              /* sequence 7 without the summon */
    RATATOSK_MOVE_RAISE_RING,        /* sequence 8 */
    RATATOSK_MOVE_TWIRL,             /* sequences 15 and 16 */
    RATATOSK_MOVE_STAND,             /* sequence 0 */
    RATATOSK_MOVE_FADE_SHAKE,
    RATATOSK_MOVE_SHAKE,
    RATATOSK_MOVE_CHAKRAM_POSE,       /* sequence 13 */
    RATATOSK_MOVE_HURT_POSE,          /* sequences 26 and 17 */
    RATATOSK_MOVE_CHAKRAM_POSE_SHORT, /* sequence 13 */
    RATATOSK_MOVE_WHIP_SPIN_CUTSCENE, /* sequence 31 */
    RATATOSK_MOVE_TURN,               /* turn to savedAngle */
};

/* The StateActor recovery-pipeline operations (include/bosses/state_actor_action_entry.h) on
 * this type. */
static inline u8 Ratatosk_ConsumeActionEntry(struct Ratatosk *actor)
{
    if (actor->actionEnter) {
        actor->actionEnter = 0;
        actor->actionFinished = 0;
        return TRUE;
    }
    return FALSE;
}

/* SceneActors_SetFacing on this type: the body direction and the four- and eight-way
 * facings derived from it. */
static inline void Ratatosk_SetFacing(struct Ratatosk *actor, int angle)
{
    struct Ratatosk *self = actor;
    s32 shifted;
    u32 direction;
    self->body.direction = angle;
    shifted = (self->body.direction + 0x60) >> 6;
    direction = 3;
    direction &= shifted;
    self->facing = direction;
    shifted = (self->body.direction + 0x70) >> 5;
    direction = 7;
    direction &= shifted;
    self->facing8 = direction;
}

static inline void Ratatosk_SetAnimation(struct Ratatosk *actor, u32 animation)
{
    actor->actionAnimation = animation;
}

static inline u32 Ratatosk_TestFlags(const struct Ratatosk *actor, u32 mask)
{
    return actor->flags & mask;
}

static inline void Ratatosk_SetFlags(struct Ratatosk *actor, u32 flags)
{
    actor->flags |= flags;
}

/* SceneActorState_EnterAction on this type: hand the body to reaction callback UPDATE as
 * reaction state STATE. */
static inline void Ratatosk_StartReaction(struct Ratatosk *actor, void (*update)(void), u8 state)
{
    actor->actionState = state;
    actor->actionCallback = update;
    actor->callbackFrame = 0;
    actor->actionChanged = 1;
    actor->reactionPhase = 0;
    actor->reactionTimer = 0;
}

static inline void Ratatosk_EnterPhase(struct Ratatosk *actor, u32 phase)
{
    actor->actionPhase = phase;
    actor->actionTimer = 0;
    actor->actionEnter = 1;
}

static inline void Ratatosk_StartAction(struct Ratatosk *actor, u32 mode, u32 index, u32 phase)
{
    actor->actionMode = mode;
    actor->actionIndex = index;
    Ratatosk_EnterPhase(actor, phase);
}

/* Start a palette blend toward BANK: a fade out (mode 2) starts from the far end of its range,
 * a fade in (mode 1) from zero (SceneActorGraphics_SetEffect on Count's actors). */
static inline void Ratatosk_SetPaletteEffect(struct Ratatosk *p, int mode, int bank, int shift)
{
    p->blendBank = bank;
    p->blendMode = mode;
    p->blendShift = shift;
    if (p->blendMode == 2) {
        u32 step = shift == 5 ? 32 : 64;
        p->blendStep = step;
    } else if (p->blendMode == 1)
        p->blendStep = 0;
}

#endif
