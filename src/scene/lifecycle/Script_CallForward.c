#include "global.h"
// Forwards to Script_Call; uncalled twin of Script_CallProcedureWrapper
s32 Script_Call(u32, void *);

s32 Script_CallForward(u32 script, void *args)
{
    return Script_Call(script, args);
}
