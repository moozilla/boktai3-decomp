#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_FadeOutBackdrop(struct ScreenPaletteTransition *fade)
{
    if (fade->stage == 3)
        fade->stage = 4;
}
