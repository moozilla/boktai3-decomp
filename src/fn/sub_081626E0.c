#include "global.h"

extern void *gUnk_0200059C;
void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void *, void *);
s32 PlayerAttackEffect_Initialize(void *, void *, void *, void *);
void Task_Kill(void *);
void PlayerAttackEffect_UpdateParticles(void);
void PlayerAttackEffect_Destroy(void);

void *PlayerAttackEffect_Create(void *a, void *b, void *c)
{
    void *r;
    if (gUnk_0200059C != 0)
        return gUnk_0200059C;
    r = Task_Create(0xa, 0x5A8);
    if (r != 0) {
        Task_SetCallbacks(r, PlayerAttackEffect_UpdateParticles, PlayerAttackEffect_Destroy);
        if (PlayerAttackEffect_Initialize(r, a, b, c) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    gUnk_0200059C = r;
    return r;
}
