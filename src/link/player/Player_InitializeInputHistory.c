#include "global.h"
#include "player/player.h"
#include "engine/runtime_input.h"
void Player_InitializeInputHistory(struct Player *s)
{
    s32 i;
    s->inputKeys = &gPadState[s->slot].held;
    s->catalogSavedOption = s->actionConfig->catalogOption;
    for (i = 0; i < 10; i++)
        s->directionHistory[i] = 0xFFFF;
}
