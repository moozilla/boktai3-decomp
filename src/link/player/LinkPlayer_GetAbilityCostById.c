#include "global.h"
extern const u16 gLinkPlayerAbilityCosts[];
u16 LinkPlayer_GetAbilityCostById(u32 i)
{
    return gLinkPlayerAbilityCosts[i];
}
