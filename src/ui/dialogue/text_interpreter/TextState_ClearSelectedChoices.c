#include "ui/dialogue/message_window.h"

void TextState_ClearSelectedChoices(struct MessagePlaybackState *state)
{
    state->selectedCount = 0;
}
