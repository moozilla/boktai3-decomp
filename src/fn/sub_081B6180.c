#include "global.h"
void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
void Task_Kill(void *);
void PairedSceneActor_UpdateHalves(void);
void Vanargand_DestroyPartController(void);
s32 Vanargand_InitializePartController(void *, s32, s32, s32);
extern void *gUnk_02000254;
void *Vanargand_CreatePartController(s32 a, s32 b, s32 c)
{
    void **global = &gUnk_02000254;
    void *p = Task_Create(9, 0x5b8);
    if (p) {
        Task_SetCallbacks(p, PairedSceneActor_UpdateHalves, Vanargand_DestroyPartController);
        *global = p;
        if (Vanargand_InitializePartController(p, a, b, c) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
