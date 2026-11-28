#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
/* Player_ClearSlotTimer: Clears the game-state timer entry selected by the player's slot index */

void Player_ClearSlotTimer(struct Player *p)
{
    *(gGameState->counters628 + p->timedEventSlot) = 0;
}
