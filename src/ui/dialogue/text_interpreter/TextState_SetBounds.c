#include "ui/dialogue/message_window.h"

void TextState_SetBounds(struct MessagePlaybackState *state, int left, int top, int width,
                         int height)
{
    state->left = left;
    state->top = top;
    state->width = width;
    state->height = height;
    state->x = left;
    state->y = top;
}
