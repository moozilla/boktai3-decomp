#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

extern void (*const gRatatoskReactionHandlers[])(void);

u32 Ratatosk_InitRequestedState(struct Ratatosk *p)
{
    if ((u8)(p->actionAnimation - 1) > 0x24)
        return FALSE;
    Ratatosk_StartReaction(p, gRatatoskReactionHandlers[p->actionAnimation], p->actionAnimation);
    return TRUE;
}
