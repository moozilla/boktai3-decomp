#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
void Player_RecordInputTicks(struct Player *p)
{
    if (p->inputKeys->held) {
        if (p->actionMode == PLAYER_MODE_SOL_TRANCE) {
            if (gGameState->modeTwoInputTicks < 0x7fffffff)
                gGameState->modeTwoInputTicks++;
        } else if (p->actionMode == PLAYER_MODE_DARK_TRANCE) {
            if (gGameState->modeOneInputTicks < 0x7fffffff)
                gGameState->modeOneInputTicks++;
        }
        if (*(gGameState->counters640 + p->statModifierContext.statBOverrideEnabled) < 0x7fffffff)
            ++*(gGameState->counters640 + p->statModifierContext.statBOverrideEnabled);
    }
}
