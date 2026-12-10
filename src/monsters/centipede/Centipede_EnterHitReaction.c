#include "monsters/centipede/centipede_body.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

static inline u8 CentipedeBody_HasPendingAttack(const struct TentacleBody *body)
{
    u32 mask = 2;
    if (body->attackFlags & mask)
        return 1;
    return 0;
}

void Centipede_EnterHitReaction(struct ChaseActor *actor)
{
    struct TentacleBody *body = actor->base.context;
    u8 attackPending = CentipedeBody_HasPendingAttack(body);
    u16 *flags = &body->attackFlags;
    u32 *statusFlags;
    u32 keepStatus;

    if (attackPending) {
        SceneActorTerrain_EnterState(actor, 0, 0, 4);
        statusFlags = &actor->base.statusFlags;
        keepStatus = ~0x100000;
        *statusFlags &= keepStatus;
        body->hitReactionTimer = 180;
        actor->base.field2E8 = 2;
        {
            u16 updatedAttackFlags = 4;
            updatedAttackFlags |= *flags;
            *flags = updatedAttackFlags;
        }
    }
    {
        u32 keepAttackFlags = ~2;
        *flags &= keepAttackFlags;
    }
}
