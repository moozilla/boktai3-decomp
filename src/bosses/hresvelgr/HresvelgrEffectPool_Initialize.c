#include "bosses/hresvelgr/hresvelgr_effect_entry.h"

s32 HresvelgrEffectPool_Initialize(struct HresvelgrEffectManager *pool, s32 attack, s32 force,
                                   s32 invincibility)
{
    pool->activeCount = 0;
    AnimData_Load(&pool->graphics, 0x306e);
    AnimData_SelectPaletteBank(&pool->graphics, 0x2f0);
    pool->sequence = ScriptProc_Start(0x922e, 0xd56f);
    pool->attack = attack;
    pool->force = force;
    pool->invincibilityFrames = invincibility;

    if (HresvelgrEffectPool_CreateEntries(pool) < 0)
        return -1;
    return 0;
}
