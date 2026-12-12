#ifndef GUARD_SCENE_ACTOR_DEFEATS_H
#define GUARD_SCENE_ACTOR_DEFEATS_H

#include "link/session/room_actor.h"
#include "system/game_state/enemy_defeats.h"

/* Count all defeated room actors. Only the categories below also advance
 * a type counter and earn a bonus for the body's reaction flags. */
static inline void SceneActor_RecordDefeatCounts(const struct RoomActor *actor)
{
    const struct ContactCollider *collider;

    EnemyDefeats_RecordTotals();
    collider = &actor->colliderA;
    switch (actor->category) {
        case MONSTER_CATEGORY_GHOUL:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.ghoul);
            break;
        case MONSTER_CATEGORY_MUMMY:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.mummy);
            break;
        case MONSTER_CATEGORY_SPIDER:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.spider);
            break;
        case MONSTER_CATEGORY_GOLEM:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.golem);
            break;
        case MONSTER_CATEGORY_OCTOPUS:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.octopus);
            break;
        case MONSTER_CATEGORY_IVY:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.ivy);
            break;
        case MONSTER_CATEGORY_MIMIC:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.mimic);
            break;
        case MONSTER_CATEGORY_SKELETON:
        case MONSTER_CATEGORY_SKELETON_GUARD:
        case MONSTER_CATEGORY_SKELETON_ARMED:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.skeleton);
            break;
        case MONSTER_CATEGORY_DOG:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.dog);
            break;
        case MONSTER_CATEGORY_BAT:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.bat);
            break;
        case MONSTER_CATEGORY_CROW:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.crow);
            break;
        case MONSTER_CATEGORY_LUN:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.lun);
            break;
        case MONSTER_CATEGORY_SLIME:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.slime);
            break;
        case MONSTER_CATEGORY_BEE:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.bee);
            break;
        case MONSTER_CATEGORY_TENTACLE:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.tentacle);
            break;
        case MONSTER_CATEGORY_GHOST:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.ghost);
            break;
        case MONSTER_CATEGORY_AXE:
        case MONSTER_CATEGORY_AXE_VARIANT:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.axe);
            break;
        case MONSTER_CATEGORY_VORN:
            EnemyDefeats_RecordType(collider->reactionFlags, &gGameState->defeats.vorn);
            break;
    }
}

#endif
