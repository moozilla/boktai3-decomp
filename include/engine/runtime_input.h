#ifndef GUARD_RUNTIME_INPUT_H
#define GUARD_RUNTIME_INPUT_H
#include "engine/runtime.h"
#include "engine/input.h"

s32 TaskSystem_UpdateRoot(void);
void TaskSystem_Initialize(void);
u16 String_Hash(u8 *text);
u32 Random_Next15(void);
#endif
