#ifndef GUARD_BOSSES_NIDHOGGR_NIDHOGGR_DUEL_H

#define GUARD_BOSSES_NIDHOGGR_NIDHOGGR_DUEL_H

#include "engine/engine.h"
#include "bosses/boss_actor.h"

#include "engine/math/scene_vec.h"
#include "engine/video/sprite.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/camera/camera_tracking.h"
#include "scene/collision/contact_swarm.h"
#include "scene/collision/contact_actor.h"
#include "scene/actor/scene_event_dispatch.h"

/* The Nidhoggr duel actor, allocation size 0x924, boss slot 3: the boss base, then its own. Unknown spans are
 * retained; behavioral field names are provisional. */

/* Moves (base.actionAnimation; NidhoggrDuelMove_*). The animation sequences: 2 stand, 3 rise,
 * 4-7 attack swings, 8 hurt, 9 emerge, 10 defeat, 11 submerge. */
enum NidhoggrDuelMove {
    NIDHOGGR_DUEL_MOVE_NONE,
    NIDHOGGR_DUEL_MOVE_STAND,        /* 1: face the player */
    NIDHOGGR_DUEL_MOVE_GRID_ATTACK,  /* 2: swing, raising contacts on a grid pattern */
    NIDHOGGR_DUEL_MOVE_ORB_ATTACK,   /* 3: rise and expand the orbiting orbs */
    NIDHOGGR_DUEL_MOVE_BOMB,         /* 4: swing, dropping a bouncing bomb on the player */
    NIDHOGGR_DUEL_MOVE_BITTEN,       /* 5: held by Dark Fang (NidhoggrDuel_OnDamage kind 0): hurt pose */
    NIDHOGGR_DUEL_MOVE_RELEASED,     /* 6: Dark Fang let go (kind 2): hurt pose for 20 frames */
    NIDHOGGR_DUEL_MOVE_STAGGER,      /* 7: the minions die; back to standing */
    NIDHOGGR_DUEL_MOVE_DEFEAT,       /* 8 */
    NIDHOGGR_DUEL_MOVE_HIDDEN,       /* 9: not drawn, not hit */
    NIDHOGGR_DUEL_MOVE_SCRIPT_STAND, /* 10 */
    NIDHOGGR_DUEL_MOVE_EMERGE,       /* 11: emerge, trembling */
    NIDHOGGR_DUEL_MOVE_SUBMERGED,    /* 12: hold the submerge pose */
    NIDHOGGR_DUEL_MOVE_SCRIPT_STAND_2, /* 13 */
    NIDHOGGR_DUEL_MOVE_FEINT,        /* 14: attack swings with no attack */
    NIDHOGGR_DUEL_MOVE_RISE,         /* 15 */
    NIDHOGGR_DUEL_MOVE_RISE_FAST,    /* 16 */
    NIDHOGGR_DUEL_MOVE_VANISH,       /* 17: submerge, blinking out over a second */
};

/* Controller modes (base.actionMode). */
enum NidhoggrDuelControllerMode {
    NIDHOGGR_DUEL_MODE_AI,
    NIDHOGGR_DUEL_MODE_REACTION,
    NIDHOGGR_DUEL_MODE_SCRIPT,
};

/* AI steps (base.actionPhase in NIDHOGGR_DUEL_MODE_AI; NidhoggrDuelStep_*). */
enum NidhoggrDuelStep {
    NIDHOGGR_DUEL_STEP_WAIT,
    NIDHOGGR_DUEL_STEP_GRID_ATTACK,
    NIDHOGGR_DUEL_STEP_ORB_ATTACK,
    NIDHOGGR_DUEL_STEP_BOMB,
};

/* Reaction steps (NIDHOGGR_DUEL_MODE_REACTION; NidhoggrDuelReaction_*). */
enum NidhoggrDuelReactionStep {
    NIDHOGGR_DUEL_REACTION_BITTEN,
    NIDHOGGR_DUEL_REACTION_RELEASED,
    NIDHOGGR_DUEL_REACTION_STAGGER,
    NIDHOGGR_DUEL_REACTION_DEFEAT,
};

/* Script steps (NIDHOGGR_DUEL_MODE_SCRIPT; NidhoggrDuelScript_*), started by scene commands. */
enum NidhoggrDuelScriptStep {
    NIDHOGGR_DUEL_SCRIPT_HIDE,      /* command 0 */
    NIDHOGGR_DUEL_SCRIPT_TURN,      /* command 1: face (value + 5) * 32 */
    NIDHOGGR_DUEL_SCRIPT_EMERGE,    /* command 10 */
    NIDHOGGR_DUEL_SCRIPT_SUBMERGE,  /* command 11 */
    NIDHOGGR_DUEL_SCRIPT_STAND,     /* command 29 */
    NIDHOGGR_DUEL_SCRIPT_FEINT,     /* command 30 */
    NIDHOGGR_DUEL_SCRIPT_RISE,      /* command 31 */
    NIDHOGGR_DUEL_SCRIPT_RISE_FAST, /* command 32 */
    NIDHOGGR_DUEL_SCRIPT_VANISH,    /* command 18 */
};

struct GridAttackPacked {
    s32 x : 16, y : 16, z : 16, pad : 16;
};

struct NidhoggrDuel {
    struct BossActor base; /* 0x00: boss slot 3 */
    u32 targetCount; /* 0x174 */
    s32 damage;      /* 0x178 */
    u8 lightHit;      /* 0x17C: the hit was a light (solar) hit */
    u8 unknown17D[0x1];
    u8 damageAngle; /* 0x17E */
    u8 movePhase;   /* 0x17F: the orb attack's and the defeat's own phase */
    u32 moveFrames; /* 0x180: frames in movePhase (orb attack) */
    s16 height;     /* 0x184 */
    u8 unknown186[6];
    s16 hitFlashFrames;          /* 0x18C */
    u16 hitInvulnerableFrames;           /* 0x18E */
    u16 actionDuration; /* 0x190 */
    u16 defense;        /* 0x192: script s; the damage collider's body property, also passed to SceneActors_SetHealthLimits */
    u8 shakeAngle;      /* 0x194 */
    u8 shake;           /* 0x195 */
    u8 unknown196[0x1];
    u8 trembleFrames;       /* 0x197 */
    s32 staggerDamage;           /* 0x198 */
    s32 staggerThreshold;             /* 0x19C */
    s16 swarmCalmFrames;           /* 0x1A0 */
    u8 counterAttack;            /* 0x1A2 */
    u8 attackAnimationHistory; /* 0x1A3 */
    s16 gridAttackDelay;           /* 0x1A4 */
    u8 swarmLimit;      /* 0x1A6 */
    u8 messageParameter;       /* 0x1A7 */
    u8 linkedActorPhase;       /* 0x1A8 */
    u8 unknown1A9[0x1];
    u16 phaseTimer;            /* 0x1AA */
    s16 attackPower;           /* 0x1AC */
    s16 attackKind;            /* 0x1AE */
    s16 attackParameter;       /* 0x1B0 */
    s16 projectileDamage;      /* 0x1B2 */
    u16 targetAttackParameter; /* 0x1B4 */
    /* 0x1B6: script a (7th, 8th): idle frames after an attack (NidhoggrDuelStep_Bomb),
     * the second once base.healthRatio is below 64 (half health). */
    u8 attackRecovery;
    u8 lowHealthAttackRecovery;
    s16 contactReward;         /* 0x1B8 */
    s8 effectVariant;          /* 0x1BA */
    u8 effectDirection;
    u8 effectMode;     /* 0x1BC */
    u8 effectDuration; /* 0x1BD */
    u8 unknown1BE[0x2];
    u32 effectId;      /* 0x1C0 */
    u8 palette[0x200]; /* 0x1C4 */

    u8 hitPalette[0x200];      /* 0x3C4 */
    u8 lightHitPalette[0x200];     /* 0x5C4 */
    struct ContactCollider bodyCollider; /* 0x7C4 */
    struct ContactCollider damageCollider;
    struct SpriteRenderResource animData; /* 0x86C */

    struct ContactSwarmSprite drawable;    /* 0x888 */
    struct DisplaySequenceState animation; /* 0x8B4 */
    void *resource;                        /* 0x8C4 */
    struct ContactPosition shadowPosition; /* 0x8C8 */
    struct CameraTracking camera;
    void *projectedDisplay;          /* 0x900 */
    void *minionPool;               /* 0x904 */
    void *orbs;              /* 0x908 */
    void *burst;              /* 0x90C */
    s32 linkedActorId;               /* 0x910 */
    struct SceneEventCommand packet; /* 0x914 */
    u8 unknown920[0x4];
};

typedef char NidhoggrDuelSizeCheck[sizeof(struct NidhoggrDuel) == 0x924 ? 1 : -1];

/* The action flags at 0x9C, as the common scene actor controller keeps them. */
static inline void NidhoggrDuel_AddFlags(struct NidhoggrDuel *p, u32 mask)
{
    p->base.actionFlags |= mask;
}

static inline void NidhoggrDuel_ClearFlags(struct NidhoggrDuel *p, u32 mask)
{
    p->base.actionFlags &= ~mask;
}

/* Request the action animation (0xAA) the recovery pipeline plays next. */
static inline void NidhoggrDuel_RequestAnimation(struct NidhoggrDuel *p, u32 animation)
{
    p->base.actionAnimation = animation;
}

static inline u32 NidhoggrDuel_TestFlags(struct NidhoggrDuel *actor, u32 mask)
{
    return actor->base.actionFlags & mask;
}

void NidhoggrDuel_RemoveSprite(struct NidhoggrDuel *p);

void NidhoggrDuel_SetAnimation(struct NidhoggrDuel *p, int sequence, int start, int speed);

void NidhoggrDuel_OnBodyCollision(void);

void NidhoggrDuel_InitBodyCollider(struct NidhoggrDuel *p);

void NidhoggrDuel_InitDamageCollider(struct NidhoggrDuel *p, int mode);

void NidhoggrDuel_GetGridPosition(struct ContactPosition *position, int x, int z);

void NidhoggrDuel_SpawnGridContact(struct NidhoggrDuel *p, int x, int z);

void NidhoggrDuel_SpawnGridPattern(struct NidhoggrDuel *p);

int NidhoggrDuel_OnDamage(struct NidhoggrDuel *p, int kind, int damage);

void NidhoggrDuel_ResetAttackAnimations(struct NidhoggrDuel *p);

int NidhoggrDuel_PickAttackAnimation(struct NidhoggrDuel *p);

void NidhoggrDuel_SpawnHitSparks(struct NidhoggrDuel *p);

void NidhoggrDuel_RequestLinkedActorState(struct NidhoggrDuel *p);

void NidhoggrDuel_NotifyLinkedActorLatePhase(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Stand(struct NidhoggrDuel *p);

void NidhoggrDuelMove_GridAttack(struct NidhoggrDuel *p, int tick);

void NidhoggrDuelMove_OrbAttack(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Bomb(struct NidhoggrDuel *p, int tick);

void NidhoggrDuelMove_Bitten(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Released(struct NidhoggrDuel *p, int tick);

void NidhoggrDuelMove_Stagger(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Defeat(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Hidden(struct NidhoggrDuel *p);

void NidhoggrDuelMove_ScriptStand(struct NidhoggrDuel *s);

void NidhoggrDuelMove_Emerge(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Submerged(struct NidhoggrDuel *s);

void NidhoggrDuelMove_ScriptStand2(struct NidhoggrDuel *s);

void NidhoggrDuelMove_Feint(struct NidhoggrDuel *p, int tick);

void NidhoggrDuelMove_Rise(struct NidhoggrDuel *p);

void NidhoggrDuelMove_RiseFast(struct NidhoggrDuel *p);

void NidhoggrDuelMove_Vanish(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_RunMove(u32 a);

u32 NidhoggrDuel_StartRequestedMove(struct NidhoggrDuel *p);

int NidhoggrDuel_ApplyPendingDamage(struct NidhoggrDuel *p);

int NidhoggrDuel_SelectStep(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Hide(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Turn(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Emerge(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Submerge(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Stand(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Feint(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Rise(struct NidhoggrDuel *p);

void NidhoggrDuelScript_RiseFast(struct NidhoggrDuel *p);

void NidhoggrDuelScript_Vanish(struct NidhoggrDuel *p);

void NidhoggrDuel_RunScriptStep(struct NidhoggrDuel *p);

int NidhoggrDuel_CheckDefeatOrStagger(struct NidhoggrDuel *p);

void NidhoggrDuelStep_Wait(struct NidhoggrDuel *p);

void NidhoggrDuelStep_GridAttack(struct NidhoggrDuel *p);

void NidhoggrDuelStep_OrbAttack(struct NidhoggrDuel *p);

void NidhoggrDuelStep_Bomb(struct NidhoggrDuel *p);

void NidhoggrDuelReaction_Bitten(struct NidhoggrDuel *p);

void NidhoggrDuelReaction_Released(struct NidhoggrDuel *p);

void NidhoggrDuelReaction_Stagger(struct NidhoggrDuel *p);

void NidhoggrDuelReaction_Defeat(struct NidhoggrDuel *p);

void NidhoggrDuel_RunAiStep(struct NidhoggrDuel *p);

void NidhoggrDuel_RunReactionStep(struct NidhoggrDuel *p);

void NidhoggrDuel_RunAiMode(struct NidhoggrDuel *p);

void NidhoggrDuel_RunReactionMode(struct NidhoggrDuel *p);

void NidhoggrDuel_RunScriptMode(struct NidhoggrDuel *p);

void NidhoggrDuel_RunController(struct NidhoggrDuel *p);

int NidhoggrDuel_Update(struct NidhoggrDuel *p);

u32 NidhoggrDuel_Destroy(struct NidhoggrDuel *p);

struct NidhoggrDuel *NidhoggrDuel_CreateFromScript(u32 a);

#endif
