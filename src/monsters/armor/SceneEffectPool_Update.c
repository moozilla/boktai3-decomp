#include "global.h"

#define Callback_Invoke Callback_InvokeActor

struct SceneEffectPosition {
    u32 words[2];
};
struct SceneEffectEntry {
    u8 unknown0[0x11E];
    u8 callbackIndex;
    u8 unknown11F[0x1E4 - 0x11F];
};
struct SceneEffectPool {
    struct SceneEffectEntry entries[3];
    struct SceneEffectPosition position;
    u8 unknown5B4[0x5C2 - 0x5B4];
    u8 tick;
    u8 count;
};
struct Obj;
void Armor_UpdatePart(struct Obj *);
static void (*sSceneEffectPoolCallbacks[])(struct Obj *) = {
    NULL,
    Armor_UpdatePart,
};
s32 Callback_Invoke(void *, void *);

void SceneEffectPool_Update(struct SceneEffectPool *pool, struct SceneEffectPosition *position)
{
    s32 i;
    if (position)
        pool->position = *position;
    for (i = 0; i < pool->count; i++) {
        void *callback = sSceneEffectPoolCallbacks[pool->entries[i].callbackIndex];
        if (callback)
            Callback_Invoke(&pool->entries[i], callback);
    }
    pool->tick++;
}
