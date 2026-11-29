#include "ui/dialogue/message_window.h"

void TextState_RunSelectedProcedures(struct MessagePlaybackState *state)
{
    u32 i;

    for (i = 0; i < state->selectedCount; i++)
        Script_Call(state->choices[state->selectedChoices[i]], 0);
}
