#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_StartBackdropFade(struct ScreenPaletteTransition *fade)
{
    if (fade->stage == 0)
        fade->stage = 1;
}
