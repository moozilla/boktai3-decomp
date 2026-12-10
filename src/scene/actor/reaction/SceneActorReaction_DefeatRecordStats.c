#include "global.h"
#include "engine/runtime.h"
#include "monsters/skeleton/enemy_defeat_statistics.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/actor/scene_actor_status.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

void Player_NotifyFirstSelectedSlot(u32, u32);
void Player_RefreshLifeState(u32, u32);
void Player_AddExperience(u32);

#define STATS ((struct EnemyDefeatStatistics *)gGameState)
static inline s32 ClampReactionCount(s32 v)
{
    if (v > 9999)
        v = 9999;
    else if (v < 0)
        v = 0;
    return v;
}
/* Saturating defeat counters in the game-state block. */
#define STAT_INC(n) IncrementDefeatCount(&STATS->n)
#define STAT_ADD(n) STATS->n = ClampReactionCount(STATS->n + 1)
#define COUNT_DEFEAT_REACTION(flags)                                                               \
    {                                                                                              \
        if ((flags) & 0x80)                                                                        \
            STAT_ADD(reactionCounts[0]);                                                           \
        else if ((flags) & 0x100)                                                                  \
            STAT_ADD(reactionCounts[1]);                                                           \
        else if ((flags) & 0x200)                                                                  \
            STAT_ADD(reactionCounts[2]);                                                           \
        else if ((flags) & 0x400)                                                                  \
            STAT_ADD(reactionCounts[3]);                                                           \
        else if ((flags) & 0x800)                                                                  \
            STAT_ADD(reactionCounts[4]);                                                           \
    }
#define COUNT_CATEGORY_DEFEAT(n)                                                                   \
    {                                                                                              \
        u32 flags = hit->reactionFlags;                                                            \
        STAT_INC(n);                                                                               \
        COUNT_DEFEAT_REACTION(flags);                                                              \
    }
static inline void IncrementDefeatCount(s16 *p)
{
    if (*p < 9999)
        *p = *p + 1;
    else
        *p = 9999;
}
static inline u8 TestPlacementFlags(u16 **out, struct ChaseActor *actor, u32 maskInput)
{
    u32 mask = maskInput;
    u16 *flags = &actor->base.placementFlags;
    u32 value = *flags & mask;
    *out = flags;
    if (value)
        return 1;
    return 0;
}
u32 SceneActorReaction_DefeatRecordStats(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    u16 *placementFlags;
    u8 *category;
    struct ContactCollider *collider;
    struct ContactCollider *hit;
    u32 kind;
    ActorStatus_ReleaseContact(actor);
    if (actor->base.health <= 0) {
        {
            u16 *reactionFlags = &actor->base.reactionFlags;
            u32 clear = ~0x49CB;
            u16 value = clear & *reactionFlags;
            u32 zero = 0;
            *reactionFlags = value;
            actor->base.hitLockTimer = zero;
        }
        if (TestPlacementFlags(&placementFlags, actor, 0x200)) {
            struct SceneActorChasePlacement *link = &group->common.placement;
            u32 one = 1;
            link->flags |= one;
        }
        SceneActorTerrain_InstallControl(actor, actor->base.onDefeat, 17);
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
        if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
            Player_NotifyFirstSelectedSlot(actor->base.hitOwners, actor->base.hitAttributes);
            goto done;
        }
        {
            u32 owner;
            kind = actor->base.category;
            owner = actor->base.hitOwners & 1;
            category = &actor->base.category;
            collider = &actor->base.colliderA;
            if (!owner)
                goto record;
        }
        {
            u8 blocked = SceneActorChase_TestField(placementFlags, 0x80);
            collider = &actor->base.colliderA;
            if (blocked)
                goto record;
        }
        if (kind != 5 && kind != 7 && kind != 6) {
            STAT_INC(lifetimeTotal);
            STAT_INC(total);
            hit = &actor->base.colliderA;
            {
                u32 index = *category - 1; /* category 1..25 */
                collider = hit;
                switch (index) {
                    case 3:
                        COUNT_CATEGORY_DEFEAT(category4);
                        break;
                    case 0:
                        COUNT_CATEGORY_DEFEAT(category1);
                        break;
                    case 1:
                        COUNT_CATEGORY_DEFEAT(category2);
                        break;
                    case 2:
                        COUNT_CATEGORY_DEFEAT(category3);
                        break;
                    case 13:
                        COUNT_CATEGORY_DEFEAT(category14);
                        break;
                    case 23:
                        COUNT_CATEGORY_DEFEAT(category24);
                        break;
                    case 9:
                        COUNT_CATEGORY_DEFEAT(category10);
                        break;
                    case 4:
                    case 5:
                    case 6:
                        COUNT_CATEGORY_DEFEAT(category5To7);
                        break;
                    case 20:
                        COUNT_CATEGORY_DEFEAT(category21);
                        break;
                    case 17:
                        COUNT_CATEGORY_DEFEAT(category18);
                        break;
                    case 18:
                        COUNT_CATEGORY_DEFEAT(category19);
                        break;
                    case 16:
                        COUNT_CATEGORY_DEFEAT(category17);
                        break;
                    case 21:
                        COUNT_CATEGORY_DEFEAT(category22);
                        break;
                    case 19:
                        COUNT_CATEGORY_DEFEAT(category20);
                        break;
                    case 8:
                        COUNT_CATEGORY_DEFEAT(category9);
                        break;
                    case 22:
                        COUNT_CATEGORY_DEFEAT(category23);
                        break;
                    case 11:
                    case 12:
                        COUNT_CATEGORY_DEFEAT(category12And13);
                        break;
                    case 24:
                        COUNT_CATEGORY_DEFEAT(category25);
                        break;
                }
            }
        }
        Player_AddExperience(actor->base.experience);
        Player_RefreshLifeState(actor->base.hitAttributes, actor->base.fieldA1);
    record:
        if (!SceneActorChase_TestField(placementFlags, 0x80))
            SceneActorRecord_RecordDefeat(actor);
        collider->flags |= 4;
    done:
        return 1;
    }
    return (u8)Callback_InvokeActor(actor, actor->base.onContact);
}
