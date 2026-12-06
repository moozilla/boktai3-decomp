#include "global.h"
// Forwards to Script_RunBlock; uncalled twin of Script_ExecuteBlockWrapper
u32 Script_RunBlock(u32, void *);

u32 Script_RunBlockForward(u32 block, void *args)
{
    return Script_RunBlock(block, args);
}
