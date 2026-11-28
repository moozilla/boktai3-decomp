#include "global.h"
void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
s32 ModifierMenu_Initialize(void *);
void Task_Kill(void *);
void ModifierMenu_UpdateTask(void);
void ModifierMenu_DestroyTask(void);
void *ModifierMenu_CreateTask(void)
{
    void *task = Task_Create(4, 0x1088);
    if (task) {
        Task_SetCallbacks(task, ModifierMenu_UpdateTask, ModifierMenu_DestroyTask);
        if (ModifierMenu_Initialize(task) < 0) {
            Task_Kill(task);
            return 0;
        }
    }
    return task;
}
