#include "global.h"
#include "system/game_state/game_state_flags.h"
// Sibling of Player_IsFlaggedWithGlobalModifier10: tests input bit 0x80 together with world flag 0x4000
u32 Player_IsFlaggedWithWorldFlag4000(u32 flags)
{
    if ((flags & 0x80) && GameState_TestWorldFlags(0x4000))
        return 1;
    return 0;
}
