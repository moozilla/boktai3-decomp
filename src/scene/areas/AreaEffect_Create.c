#include "global.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
void Task_Kill(void *);
void AreaEffect_Tick(void);
void AreaEffect_Destroy(void);
s32 AreaEffect_Initialize(void *, s32, s32);

void *AreaEffect_Create(s32 ignoredA, s32 ignoredB)
{
    void *manager = Task_Create(9, 0xAB4);
    if (manager) {
        Task_SetCallbacks(manager, AreaEffect_Tick, AreaEffect_Destroy);
        if (AreaEffect_Initialize(manager, ignoredA, ignoredB) < 0) {
            Task_Kill(manager);
            return 0;
        }
    }
    return manager;
}
