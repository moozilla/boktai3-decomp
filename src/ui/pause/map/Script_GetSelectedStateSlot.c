#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

/* Tentative: keyword 's' overrides the signed default index at +5AC. */
u32 Script_GetSelectedStateSlot(void)
{
    u32 flags;

    if (!Script_SeekToKeyword('s')) {
        flags = ((u32 *)gGameState->unk5C0)[(s16)gGameState->savedX];
    } else {
        s32 index = Script_GetValue();

        flags = ((u32 *)gGameState->unk5C0)[index];
    }
    return flags;
}
