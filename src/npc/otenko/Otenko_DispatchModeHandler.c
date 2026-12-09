#include "npc/otenko/otenko_actor.h"

extern u32 gOtenkoModeHandlers[];

void Otenko_DispatchModeHandler(void *context, struct OtenkoActor *npc)
{
    sub_08249240(context, npc, gOtenkoModeHandlers[npc->state]);
}
