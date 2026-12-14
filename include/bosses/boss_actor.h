#ifndef GUARD_BOSSES_BOSS_ACTOR_H
#define GUARD_BOSSES_BOSS_ACTOR_H

#include "global.h"
#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/scene_event_types.h"
#include "scene/collision/contact_position.h"

struct Player;

/* The boss base: the first 0x174 bytes of every boss task that registers in the boss slots
 * (SceneActors_Register: 0 Count, 1 Hresvelgr, 2 Sabata, 3 Nidhoggr's duel actor, 4 Ratatosk,
 * 5 Vanargand) and is run by the shared boss code in src/scene/actor/scene_actors.c. Each boss
 * appends its own members at 0x174.
 *
 * The shared code itself still describes this block as `struct StateActor`
 * (include/npc/story_character/state_actor.h). That header is a merge of three objects: the
 * story characters' state table (its 0x00-0x48), this boss base (0x48-0x174) and the Count's own
 * tail (0x174 on, where its members disagree with every other boss). Up to 0x174 the member
 * names here are the ones StateActor uses, so a boss can read its base through either type;
 * members StateActor leaves unnamed are named here from the bosses' readers. Bosses that read
 * their base through this type: Count (include/bosses/count/count.h).
 *
 * The base runs two machines, both stepped once a frame by the boss's update task:
 *  - the controller (actionMode -> actionIndex -> actionPhase), a table of decision steps the
 *    boss provides; a step asks for a move by writing actionAnimation;
 *  - the move (actionState with its per-frame actionCallback); a move starts when
 *    actionReset (the boss's request hook) sees a requested move and installs it
 *    (SceneActorState_EnterAction), or when a hit reaction installs one directly. */
struct BossActor {
    struct Task task;                       /* 0x00: Task_Create(8, size) */
    u8 unknown18[0x48 - 0x18];              /* no boss in this tree reads it */
    struct SceneActorBody body;             /* 0x48: SceneActors_Initialize -> SceneBody_Init */
    u32 callbackFrame;                      /* 0x90: frames since the move began */
    s16 health, maxHealth;                  /* 0x94 */
    u16 extraHealth;                        /* 0x98 */
    u8 vulnerable;                          /* 0x9A: set each frame by steps that can be hit */
    u8 registrySlot;                        /* 0x9B: the boss slot */
    u32 actionFlags;                        /* 0x9C: per-frame bits, see each boss */
    u8 lowHealth;                           /* 0xA0 */
    u8 unkA1;                               /* 0xA1: cleared before every controller step */
    u8 reactionPhase;                       /* 0xA2 */
    u8 animationCompletions;                /* 0xA3 */
    u32 reactionTimer;                      /* 0xA4 */
    u8 animationFacing4, animationFacing8;  /* 0xA8: body direction in 4 and 8 sectors */
    u8 actionAnimation;                     /* 0xAA: the move the controller asks for */
    u8 actionState;                         /* 0xAB: the move that runs */
    u8 actionMode, actionIndex, actionPhase; /* 0xAC: the controller's three levels */
    u8 actionFinished;                      /* 0xAF: the move has ended */
    u8 actionEnter;                         /* 0xB0: first frame of a controller step */
    u8 actionChanged;                       /* 0xB1: first frame of a move */
    u8 animationFinished;                   /* 0xB2 */
    u8 locked;                              /* 0xB3: keep savedFacing instead of turning */
    u8 shakeFrames, shakeStrength;          /* 0xB4 */
    u8 animationOffset, animationMirrored;  /* 0xB6 */
    u16 animationSequence, previousAnimationSequence; /* 0xB8 */
    u32 hitStatRewardFlags; /* 0xBC: the last hitting collider's statRewardFlags */
    u32 hitReactionFlags;   /* 0xC0: the last hitting collider's reactionFlags */
    u32 actionTimer;        /* 0xC4: frames in the controller step */
    /* 0xC8: squared distance and bearing to each tracked player. There is room for one: a
     * second entry would overlap the next member. */
    u32 playerDistances[1];
    u8 playerBearings[1];   /* 0xCC: StateActor's requestedAngle */
    u8 unknownCD[3];
    struct ContactPosition targetPosition; /* 0xD0 */
    s32 targetDistanceSquared, targetHeading; /* 0xD8 */
    u8 targetMetricsValid, healthRatio;     /* 0xE0: healthRatio is health * 255 / maxHealth */
    u8 contactHundredths;                   /* 0xE2: added to the hitting player's statistics */
    u8 unknownE3;
    u32 effectTimer;                        /* 0xE4 */
    u32 firstEventScript, secondEventScript; /* 0xE8 */
    s32 eventArguments[4];                  /* 0xF0 */
    void (*actionCallback)(void *, int);    /* 0x100: the move's per-frame update */
    u8 (*actionTryUpdate)(void *);          /* 0x104: the damage hook, nonzero when a hit
                                             * reaction took over */
    u8 (*actionReset)(void *);              /* 0x108: the request hook, nonzero when a
                                             * requested move was started */
    /* 0x10C: the tracked players and their positions. There is room for one of each. */
    struct Player *players[1];
    struct ContactPosition *playerPositions[1]; /* 0x110 */
    s8 savedFacing;                         /* 0x114 */
    u8 unknown115[3];
    struct SceneMessageReceiver messages;   /* 0x118: SceneMessages_RegisterReceiver */
    void *attachmentEffect;                 /* 0x14C */
    s16 effectParameter; /* 0x150: the attached effect counts it; Sabata counts it down in move 10 */
    s16 effectDuration;
    u8 ambientParticle, intermittentEffect, continuousEffect; /* 0x154 */
    u8 unknown157;
    s32 defense;                            /* 0x158 */
    u32 damageEffect[2];                    /* 0x15C: TargetRegistry node */
    u8 unknown164[8];
    void *damageKind; /* 0x16C: the collider registered as the damage target */
    int (*damageCallback)(void *, int, int); /* 0x170 */
};

typedef char BossActorSizeCheck[sizeof(struct BossActor) == 0x174 ? 1 : -1];

/* Install the boss's two per-frame hooks (Count and Ratatosk set them the same way). */
static inline void BossActor_SetDamageHook(struct BossActor *boss, void *hook)
{
    boss->actionTryUpdate = hook;
}

static inline void BossActor_SetRequestHook(struct BossActor *boss, void *hook)
{
    boss->actionReset = hook;
}

#endif
