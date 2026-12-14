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

struct GridAttackPacked {
    s32 x : 16, y : 16, z : 16, pad : 16;
};

struct NidhoggrDuel {
    struct BossActor base; /* 0x00: boss slot 3 */
    u32 targetCount; /* 0x174 */
    s32 damage;      /* 0x178 */
    u8 special;      /* 0x17C */
    u8 unknown17D[0x1];
    u8 damageAngle; /* 0x17E */
    u8 stage;       /* 0x17F */
    u32 counter;    /* 0x180 */
    s16 height;     /* 0x184 */
    u8 unknown186[6];
    s16 flash;          /* 0x18C */
    u16 stun;           /* 0x18E */
    u16 actionDuration; /* 0x190 */
    u16 bodyMode;       /* 0x192 */
    u8 shakeAngle;      /* 0x194 */
    u8 shake;           /* 0x195 */
    u8 unknown196[0x1];
    u8 reactionCooldown;       /* 0x197 */
    s32 accumulated;           /* 0x198 */
    s32 threshold;             /* 0x19C */
    s16 attackCount;           /* 0x1A0 */
    u8 forceAction;            /* 0x1A2 */
    u8 attackAnimationHistory; /* 0x1A3 */
    s16 attackLimit;           /* 0x1A4 */
    u8 contactCountLimit;      /* 0x1A6 */
    u8 messageParameter;       /* 0x1A7 */
    u8 linkedActorPhase;       /* 0x1A8 */
    u8 unknown1A9[0x1];
    u16 phaseTimer;            /* 0x1AA */
    s16 attackPower;           /* 0x1AC */
    s16 attackKind;            /* 0x1AE */
    s16 attackParameter;       /* 0x1B0 */
    s16 projectileDamage;      /* 0x1B2 */
    u16 targetAttackParameter; /* 0x1B4 */
    /* 0x1B6: script a (7th, 8th): idle frames after an attack (NidhoggrDuel_UpdateAttackAction),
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

    u8 normalDamageGraphics[0x200];      /* 0x3C4 */
    u8 specialDamageGraphics[0x200];     /* 0x5C4 */
    struct ContactCollider bodyCollider; /* 0x7C4 */
    struct ContactCollider damageCollider;
    struct SpriteRenderResource animData; /* 0x86C */

    struct ContactSwarmSprite drawable;    /* 0x888 */
    struct DisplaySequenceState animation; /* 0x8B4 */
    void *resource;                        /* 0x8C4 */
    struct ContactPosition shadowPosition; /* 0x8C8 */
    struct CameraTracking camera;
    void *projectedDisplay;          /* 0x900 */
    void *contactPool;               /* 0x904 */
    void *orbitContact;              /* 0x908 */
    void *contactBurst;              /* 0x90C */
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

void NidhoggrDuel_GetGridPosition(struct SceneVec *position, int x, int z);

void NidhoggrDuel_SpawnGridContact(struct NidhoggrDuel *p, int x, int z);

void NidhoggrDuel_SpawnGridPattern(struct NidhoggrDuel *p);

int NidhoggrDuel_OnDamage(struct NidhoggrDuel *p, int kind, int damage);

void NidhoggrDuel_ResetAttackAnimationHistory(struct NidhoggrDuel *p);

int NidhoggrDuel_SelectAttackAnimation(struct NidhoggrDuel *p);

void NidhoggrDuel_EmitSpriteParticles(struct NidhoggrDuel *p);

void NidhoggrDuel_RequestLinkedActorState(struct NidhoggrDuel *p);

void NidhoggrDuel_NotifyLinkedActorLatePhase(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateIdle(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateGridAttack(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_UpdateElevatedGridAttack(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateTargetedAttack(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_UpdateDamageHold(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateDamageRecovery(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_UpdateStaggerState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateDeathState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateHiddenState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateIdleState(struct NidhoggrDuel *s);

void NidhoggrDuel_UpdateAnimationNineState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationElevenState(struct NidhoggrDuel *s);

void NidhoggrDuel_UpdateAlternateIdleState(struct NidhoggrDuel *s);

void NidhoggrDuel_UpdateRandomAnimationState(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_UpdateAnimationThreeState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateFastAnimationThreeState(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateTimedHideState(struct NidhoggrDuel *p, int tick);

void NidhoggrDuel_RunStateIfUnpaused(u32 a);

u32 NidhoggrDuel_ApplyRequestedState(struct NidhoggrDuel *p);

int NidhoggrDuel_ApplyPendingDamage(struct NidhoggrDuel *p);

int NidhoggrDuel_SelectNextAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateStateNineAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateIdleAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateStateElevenAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateStateTwelveAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateStateThirteenAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationFourteen(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationFifteen(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationSixteen(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationSeventeen(struct NidhoggrDuel *p);

void NidhoggrDuel_DispatchSpecialAnimation(struct NidhoggrDuel *p);

int NidhoggrDuel_TryStartDamageReaction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateWaitAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateActionTwo(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateDeathAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAttackAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateAnimationFive(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateRecoveryAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateDamageAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdatePassiveAction(struct NidhoggrDuel *p);

void NidhoggrDuel_DispatchNormalAction(struct NidhoggrDuel *p);

void NidhoggrDuel_DispatchReactionAction(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateNormalActions(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateReactionActions(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateSpecialActions(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateActionController(struct NidhoggrDuel *p);

int NidhoggrDuel_Update(struct NidhoggrDuel *p);

u32 NidhoggrDuel_Destroy(struct NidhoggrDuel *p);

struct NidhoggrDuel *NidhoggrDuel_Create(u32 a);

#endif
