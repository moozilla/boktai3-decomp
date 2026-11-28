#include "monsters/sword/sword_task.h"
void Sword_InitWaveAttack(struct SwordComponent *);
static inline u8 Take(struct SwordComponent *s)
{
    u32 test = 1;
    u8 *p = &s->entryFlags;
    u8 value = *p;
    test &= value;
    if (test) {
        u32 zero;
        s32 mask = -2;
        mask &= value;
        zero = 0;
        *p = mask;
        s->entryReset = zero;
        return 1;
    }
    return 0;
}
void Sword_UpdateWaveAttack(struct SwordComponent *component)
{
    if (Take(component))
        component->waveUpdate = Sword_InitWaveAttack;
    if (component->waveUpdate)
        Callback_InvokeActor(component, component->waveUpdate);
}
