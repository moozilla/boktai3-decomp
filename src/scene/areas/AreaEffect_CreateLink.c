#include "global.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
void Task_Kill(void *);
void AreaEffect_TickLink(void);
void AreaEffect_DestroyLink(void);
s32 AreaEffect_InitializeLink(void *, s32, s32);

void *AreaEffect_CreateLink(s32 ignoredA, s32 ignoredB)
{
    void *manager = Task_Create(9, 0xAB4);
    if (manager) {
        Task_SetCallbacks(manager, AreaEffect_TickLink, AreaEffect_DestroyLink);
        if (AreaEffect_InitializeLink(manager, ignoredA, ignoredB) < 0) {
            Task_Kill(manager);
            return 0;
        }
    }
    return manager;
}
