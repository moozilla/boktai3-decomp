#include "global.h"
#include "ui/books/bestiary_display.h"

void DisplayAnimation_UpdatePlayback(struct BestiaryAnimation *);
void BestiaryDisplay_UpdateAnimations(struct BestiaryDisplay *p)
{
    s32 i;

    for (i = 0; i < 5; i++)
        DisplayAnimation_UpdatePlayback(&p->animations[i]);
    DisplayAnimation_UpdatePlayback(&p->animations[5]);
}
