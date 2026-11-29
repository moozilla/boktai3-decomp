#include "link/wireless/scene_pool.h"
void Modifier_StartDrainIfAboveThreshold(struct ScenePoolActor *);
static inline void ApplyMotionControls(struct ScenePoolEntry *entry, struct ScenePoolActor *actor)
{
    u32 controls;
    s32 blocked, vertical;
    controls = actor->controlFlags;
    vertical = actor->verticalSpeed;
    blocked = 1;
    if (vertical >= 0) {
        s32 value = actor->restrictionMetric >> 12;
        blocked = (u32)(-value | value) >> 31;
    }
    if (!blocked) {
        if (controls & SCENE_POOL_CONTROL_BOOST) {
            actor->timerB = 500;
            actor->timerA = 500;
            Modifier_StartDrainIfAboveThreshold(actor);
        }
        if (controls & SCENE_POOL_CONTROL_STEP)
            actor->forwardSpeed += entry->step;
        if (controls & SCENE_POOL_CONTROL_LATERAL_NEGATIVE)
            actor->lateralSpeed -= entry->turnStep;
        else if (controls & SCENE_POOL_CONTROL_LATERAL_POSITIVE)
            actor->lateralSpeed += entry->turnStep;
        if (controls & SCENE_POOL_CONTROL_FASTER)
            actor->forwardSpeed += entry->speed;
        else if (controls & SCENE_POOL_CONTROL_SLOWER)
            actor->forwardSpeed -= entry->speed;
    }
}

void ScenePool_ApplyMotionControls(struct ScenePoolActor *actor, struct ScenePoolEntry *entry)
{
    struct ScenePoolActor *owner = actor;
    ApplyMotionControls(entry, owner);
}
