#ifndef GUARD_SCENE_ACTOR_PROFILE_H
#define GUARD_SCENE_ACTOR_PROFILE_H
#include "scene/actor/scene_actor_registry.h"
enum SceneActorProfileFlags {
    SCENE_ACTOR_PROFILE_START_AT_LAST_FRAME = 0x4,
    SCENE_ACTOR_PROFILE_FORCE_RESTART = 0x10,
};

/* Tentative profile records; entry meanings await their consumers. */
struct SceneActorProfileEntry {
    u8 value, flags, state, unknown3;
};
struct SceneActorProfile {
    struct SceneActorProfile *next;
    u8 id, mode, category, entryCount;
    struct SceneActorProfileEntry entries[30];
};
struct SceneActorProfileList {
    struct SceneActorProfile *head;
    s32 count;
};
s32 SceneActorProfiles_FindDefaultIndex(u32);
struct SceneActorProfile *SceneActorProfiles_Find(u32, u32);
struct SceneActorProfileEntry *SceneActorProfiles_GetEntryAddress(u32, u32, s32);
s32 SceneActorProfiles_Add(u32, u32);
s32 SceneActorProfiles_FindOrAdd(u32, u32);
#endif
