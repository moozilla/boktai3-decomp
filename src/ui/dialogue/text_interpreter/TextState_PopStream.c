#include "global.h"
#include "ui/dialogue/text_state.h"
void TextState_PopStream(struct MessagePlaybackState *state)
{
    if (state->depth) {
        state->depth--;
        state->stream = state->styles[state->depth];
    }
}
