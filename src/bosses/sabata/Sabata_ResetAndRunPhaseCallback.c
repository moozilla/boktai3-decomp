#include "global.h"

void Sabata_RunGuardedPhaseCallback(void *);
void Sabata_RunPhaseEntryCallback(void *);
void Sabata_RunPhaseExitCallback(void *);
static void *sSabataResetPhaseHandlers[] = {
    Sabata_RunGuardedPhaseCallback,
    Sabata_RunPhaseEntryCallback,
    Sabata_RunPhaseExitCallback,
};
struct A {
    u8 f[0xa1];
    u8 a;
    u8 g[0xa];
    u8 i;
};
s32 Callback_InvokeActor(void *, void *);

void Sabata_ResetAndRunPhaseCallback(struct A *p)
{
    p->a = 0;
    Callback_InvokeActor(p, sSabataResetPhaseHandlers[p->i]);
}
