#include "global.h"

u32 Task_Create(u32, u32);
void Task_SetCallbacks(u32, void (*)(void), void (*)(void));
s32 FrostEmitter_Initialize(u32);
void Task_Kill(u32);
void FrostEmitter_Update(void);
void FrostEmitter_Destroy(void);

u32 FrostEmitter_CreateTask(void)
{
    u32 r = Task_Create(8, 0x3a8);
    if (r != 0) {
        Task_SetCallbacks(r, FrostEmitter_Update, FrostEmitter_Destroy);
        if (FrostEmitter_Initialize(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}
