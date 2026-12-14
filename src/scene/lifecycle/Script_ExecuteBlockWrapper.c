#include "global.h"

u32 Script_RunBlock(u32, void *);

u32 Script_ExecuteBlockWrapper(u32 script, void *arguments)
{
    return Script_RunBlock(script, arguments);
}
