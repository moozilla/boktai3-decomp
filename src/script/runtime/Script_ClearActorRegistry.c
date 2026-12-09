// COMPILER: old_agbcc
#include "global.h"
/* Script_ClearActorRegistry: Clears the first registry callback to make the table appear empty */

extern u32 Script_ActorRegistry[];

void Script_ClearActorRegistry(void)
{
    Script_ActorRegistry[1] = 0;
}
