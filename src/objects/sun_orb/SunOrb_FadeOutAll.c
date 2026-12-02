#include "global.h"
void OrbitEffect_ContractSlot(void *, s32);
u32 SunOrb_FadeOutAll(void *p)
{
    s32 i = 0;
    do {
        OrbitEffect_ContractSlot(p, i);
        i++;
    } while (i <= 3);
    return 0;
}
