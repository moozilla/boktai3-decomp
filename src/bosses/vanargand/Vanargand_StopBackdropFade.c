#include "bosses/vanargand/vanargand_pair_attack.h"

void Sound_StopSong(s32);

void Vanargand_StopBackdropFade(struct ScreenPaletteTransition *fade)
{
    fade->timer = 0;
    fade->stage = 0;
    Sound_StopSong(0x583);
}
