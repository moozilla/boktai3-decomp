#include "global.h"
#include "ui/dialogue/text_state.h"
void TextState_PushStream(struct MessagePlaybackState *state, int style)
{
    if (state->depth <= 6) {
        state->styles[state->depth] = state->stream;
        state->depth++;
        state->stream = style;
    }
}
