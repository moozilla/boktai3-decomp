#include "global.h"
// returns TRUE if any of count flag bytes at +0x74 is nonzero (low confidence on owner)
struct S {
    u8 pad0[0x1a];
    u16 count;
    u8 pad1[0x74 - 0x1c];
    u8 flags[1];
};

bool32 LinkSession_HasAnyFlagSet(struct S *p)
{
    s32 i;
    for (i = 0; i < p->count; i++) {
        if (p->flags[i])
            return TRUE;
    }
    return FALSE;
}
