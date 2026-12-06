#include "effects/bursts/radial_burst.h"
#include "player/player.h"
#include "player/player_timed_cue.h"
#include "system/game_state/game_state.h"
// Zeroes the player's stat B (energy) and a game state stat then arms a 1800-frame timed player cue whose kind depends on the burst kind

void RadialBurstEffect_DrainEnergyAndStartCue(struct RadialBurst *burst)
{
    burst->player->currentStatB = 0;
    if (burst->kind == 0) {
        gGameState->unk2c = 0;
        Player_SetTimedCue(1, 0x708);
        gPlayerEffectPendingCount++;
        burst->started = 1;
    } else {
        gGameState->alternateStatB = 0;
        Player_SetTimedCue(2, 0x708);
    }
}
