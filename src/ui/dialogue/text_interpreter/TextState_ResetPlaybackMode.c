#include "system/game_state/game_state.h"
#include "ui/dialogue/text_state.h"

void TextState_ResetPlaybackMode(struct TextState *state)
{
    s32 mode;

    state->entered = 0;
    mode = (s16)gGameState->unk12;
    state->mode = mode;
}
