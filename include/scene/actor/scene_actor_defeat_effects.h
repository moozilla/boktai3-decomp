#ifndef GUARD_SCENE_ACTOR_DEFEAT_EFFECTS_H
#define GUARD_SCENE_ACTOR_DEFEAT_EFFECTS_H

#include "monsters/chase_actor.h"
#include "engine/math/random.h"
#include "effects/particles/spark_particle_spawn.h"
#include "script/script_utility.h"

/* The optional defeat script gets position, three placement arguments,
 * the hit ownership mask and the actor ID, in that order. */
static inline void SceneActor_RunDefeatScript(struct ChaseActor *actor)
{
    u16 script = (u16)actor->base.defeatScript;
    if (script) {
        s32 values[8];
        struct ScriptUtilityArguments arguments;
        values[0] = actor->base.body.position.x;
        values[1] = actor->base.body.position.y;
        values[2] = actor->base.body.position.z;
        values[3] = actor->base.scriptArguments[0];
        values[4] = actor->base.scriptArguments[1];
        values[5] = actor->base.scriptArguments[2];
        values[6] = actor->base.hitOwners;
        values[7] = actor->base.body.id;
        arguments.count = 8;
        arguments.values = values;
        Script_Call(script, &arguments);
    }
}

static inline u8 SceneActorEffects_RollSparkCount(void)
{
    u16 sample = Random_NextSample();
    u8 extra = sample & 3;
    return extra + 1;
}

static inline void SceneActorEffects_SpawnDefeatSpark(const struct RoomActor *actor,
                                                      const struct ContactPosition *spread,
                                                      s32 angle)
{
    SparkParticle_Spawn(&actor->body.position, SceneActorEffects_RollSparkCount(), spread, angle, 4,
                        20, 2, 1);
}

/* Each of the six launch angles rolls its own count. */
static inline void SceneActorEffects_PlayDefeatBurst(struct ChaseActor *actor)
{
    struct ContactPosition range;
    u8 category;
    range.x = 80;
    range.y = 60;
    range.z = 60;
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0x20);
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0x40);
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0x5E);
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0x80);
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0xC4);
    SceneActorEffects_SpawnDefeatSpark(&actor->base, &range, 0xF0);
    category = actor->base.category;
    if (category == MONSTER_CATEGORY_GHOUL || category == MONSTER_CATEGORY_MUMMY ||
        category == MONSTER_CATEGORY_SKELETON || category == MONSTER_CATEGORY_SKELETON_ARMED ||
        category == MONSTER_CATEGORY_SKELETON_GUARD || category == MONSTER_CATEGORY_IVY ||
        category == MONSTER_CATEGORY_VORN)
        Sound_PlaySong(0xE5);
}

#endif
