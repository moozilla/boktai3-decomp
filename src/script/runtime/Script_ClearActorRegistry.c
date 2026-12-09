// COMPILER: old_agbcc
#include "global.h"
/* Script_ClearActorRegistry: Clears the first registry callback to make the table appear empty */

extern u32 gScriptActorRegistry[];

void Script_ClearActorRegistry(void)
{
    gScriptActorRegistry[1] = 0;
}
