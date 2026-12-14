#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void Sabata_ResetPalette(struct Sabata *sabata)
{
    if (sabata->paletteMode) {
        sabata->paletteTimer = 0;
        sabata->paletteMode = 0;
        sabata->paletteBank = 0x34;
        sabata->graphics.palette = sabata->normalPalette;
    }
}
