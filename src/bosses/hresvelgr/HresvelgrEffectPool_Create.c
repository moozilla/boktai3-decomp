#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"

struct HresvelgrEffectManager *HresvelgrEffectPool_Create(s32 attack, s32 force, s32 invincibility)
{
    struct HresvelgrEffectManager *pool;

    if (gEffectPoolManager)
        return gEffectPoolManager;

    gEffectPoolManager = Task_Create(8, sizeof(*pool));
    pool = gEffectPoolManager;
    if (pool) {
        Task_SetCallbacks(pool, HresvelgrEffectPool_UpdateActiveEntries,
                          Hresvelgr_DestroyHomingShotPool);
        if (HresvelgrEffectPool_Initialize(pool, attack, force, invincibility) < 0) {
            Task_Kill(pool);
            return NULL;
        }
    }
    return pool;
}
