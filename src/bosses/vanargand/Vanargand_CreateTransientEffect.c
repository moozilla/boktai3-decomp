#include "global.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
s32 Vanargand_InitTransientEffect(void *, s32, s32);
void Task_Kill(void *);
void Vanargand_UpdateTransientEffect(void);
void Vanargand_DestroyTransientEffect(void);

void *Vanargand_CreateTransientEffect(s32 origin, s32 variant)
{
    void *effect = Task_Create(9, 0x64);
    if (effect != 0) {
        Task_SetCallbacks(effect, Vanargand_UpdateTransientEffect, Vanargand_DestroyTransientEffect);
        if (Vanargand_InitTransientEffect(effect, origin, variant) < 0) {
            Task_Kill(effect);
            return 0;
        }
    }
    return effect;
}
