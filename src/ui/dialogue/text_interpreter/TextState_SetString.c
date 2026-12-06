#include "ui/dialogue/message_window.h"

u32 TextState_SetString(void *playback, u32 index, u32 string)
{
    struct MessagePlaybackState *state = playback;

    state->strings[index] = (const u8 *)string;
#ifdef UBFIX
    return 0; // the ROM falls off the end with a leftover EWRAM address in r0 (0x020034AC when staged)
#endif
}
