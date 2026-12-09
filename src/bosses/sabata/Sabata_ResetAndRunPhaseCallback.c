#include "global.h"

extern u32 gSabataResetPhaseHandlers[];
struct A {
    u8 f[0xa1];
    u8 a;
    u8 g[0xa];
    u8 i;
};
void Callback_InvokeActor(void *, u32);

void Sabata_ResetAndRunPhaseCallback(struct A *p)
{
    p->a = 0;
    Callback_InvokeActor(p, gSabataResetPhaseHandlers[p->i]);
}
