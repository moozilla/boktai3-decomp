#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_FadeInBackdrop(struct ScreenPaletteTransition *fade)
{
    if (fade->stage == 1)
        fade->stage = 2;
}
