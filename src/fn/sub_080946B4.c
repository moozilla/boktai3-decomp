#include "global.h"

extern u8 *gPlayers;
void SceneActor_UpdateActiveCallbacks(u8 *);

u32 Bee_OnPlayerInteraction(u8 *p)
{
    *(u8 **)(p + 0xdc) = gPlayers + 0x24;
    SceneActor_UpdateActiveCallbacks(p);
    return 0;
}
