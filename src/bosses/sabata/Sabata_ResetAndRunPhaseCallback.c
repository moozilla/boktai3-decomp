#include "global.h"

static u32 sSabataResetPhaseHandlers[] = {0x817D54D, 0x817D589, 0x817D5A5};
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
    Callback_InvokeActor(p, sSabataResetPhaseHandlers[p->i]);
}
