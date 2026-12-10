#ifndef GUARD_SCENE_ACTOR_PROFILE_ENTRY_H
#define GUARD_SCENE_ACTOR_PROFILE_ENTRY_H

#include "scene/actor/scene_actor_profile.h"

static inline void SceneActorProfile_SetEntry(u32 value, u32 flags,
                                             struct SceneActorProfileEntry *entry)
{
    entry->value = value;
    entry->flags = flags;
}

#endif
