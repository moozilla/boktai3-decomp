// COMPILER: old_agbcc
#include "global.h"
#include "ui/dialogue/choice_menu.h"
/* Clear the active choice menu pointer during initialization. */

void ChoiceMenu_ResetSingleton(void)
{
    gChoiceMenu = 0;
}
