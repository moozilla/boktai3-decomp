#include "global.h"
#include "player/player.h"
#include "system/game_state/game_state.h"
void Player_CallEventScript(struct Player *, u32);
void Player_UpdateTimedScriptEvent(struct Player *p)
{
    if (!*(gGameState->counters628 + p->timedEventSlot)) {
        if (++*(gGameState->counters620 + p->timedEventSlot) > 35999) {
            *(gGameState->counters620 + p->timedEventSlot) = 0;
            *(gGameState->counters628 + p->timedEventSlot) = 180000;
            Player_CallEventScript(p, 0);
        }
    }
}
