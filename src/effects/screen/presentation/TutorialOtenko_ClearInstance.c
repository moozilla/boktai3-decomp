// COMPILER: old_agbcc
#include "global.h"
#include "engine/ram.h"
/* TutorialOtenko_ClearInstance: Clears the global instance pointer used by the singleton scripted actor controller; ownership is provisional */

void TutorialOtenko_ClearInstance(void)
{
    gTutorialOtenko = 0;
}
