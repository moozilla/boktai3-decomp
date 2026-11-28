#include "effects/scene/repeated_effect.h"
s32 RepeatedEffect_TickManager(struct RepeatedEffectManager *manager)
{
    s32 i;
    for (i = 0; i < manager->count; i++)
        RepeatedEffect_TickEntry(&manager->entries[i]);
    return 0;
}
