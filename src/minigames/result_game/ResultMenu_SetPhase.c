#include "minigames/result_game/result_tutorial.h"
#include "minigames/result_game/result_menu.h"

void ResultMenu_SetPhase(struct ResultMenu *menu, void (*update)(struct ResultMenu *))
{
    menu->phaseFrame = 0;
    menu->phaseStart = 1;
    menu->update = update;
}
