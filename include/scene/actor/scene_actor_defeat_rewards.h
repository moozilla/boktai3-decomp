#ifndef GUARD_SCENE_ACTOR_DEFEAT_REWARDS_H
#define GUARD_SCENE_ACTOR_DEFEAT_REWARDS_H

#include "scene/actor/scene_actor_defeats.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/motion/scene_actor_chase_shared.h"

void Player_NotifyFirstSelectedSlot(u32 slots, u32 flags);
void Player_AddExperience(s32 amount);
void Player_RefreshLifeState(u32, u32);

/* Link sessions notify the selected player separately. Locally, bit zero
 * identifies the player's hit. Skeleton records its own final defeat after
 * deciding whether the enemy can revive. */
static inline void SceneActor_AwardDefeat(struct ChaseActor *actor)
{
    struct ContactCollider *body;
    u32 kind;

    if (SceneActorChase_Test(gEngineFlags, 0x4800)) {
        Player_NotifyFirstSelectedSlot(actor->base.hitOwners, actor->base.hitAttributes);
        return;
    }

    kind = actor->base.category;
    if ((actor->base.hitOwners & 1) && !SceneActorChase_HasPlacementFlags(actor, 0x80)) {
        if (kind != MONSTER_CATEGORY_SKELETON && kind != MONSTER_CATEGORY_SKELETON_ARMED &&
            kind != MONSTER_CATEGORY_SKELETON_GUARD)
            SceneActor_RecordDefeatCounts(&actor->base);
        Player_AddExperience(actor->base.experience);
        Player_RefreshLifeState(actor->base.hitAttributes, actor->base.fieldA1);
    }

    /* Check again after the player callbacks, even for a hit with no reward. */
    if (!SceneActorChase_HasPlacementFlags(actor, 0x80))
        SceneActorRecord_RecordDefeat(actor);
    body = &actor->base.colliderA;
    body->flags |= CONTACT_COLLIDER_DISABLED;
}

#endif
