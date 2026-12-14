#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void Sabata_ResetAttackSequence(struct Sabata *volume)
{
    if (volume->paletteMode) {
        volume->paletteTimer = 0;
        volume->paletteMode = 0;
        volume->paletteBank = 0x34;
        volume->graphics.palette = volume->normalPalette;
    }
}
