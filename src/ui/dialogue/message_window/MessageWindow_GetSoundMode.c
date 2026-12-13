#include "system/game_state/game_state.h"

s32 MessageWindow_GetSoundMode(void)
{
    return (s16)gGameState->unk86C;
}
