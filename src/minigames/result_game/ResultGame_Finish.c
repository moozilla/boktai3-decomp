#include "global.h"
#include "minigames/result_game/result_menu.h"
#include "minigames/result_game/result_tutorial.h"
void ResultGame_Finish(struct ResultMenu *menu)
{
    if (ResultMenu_IsPhaseStart(menu)) {
        ResultMenu_SendCommand(menu, 0x37, 0, 0);
        Sound_PlayTrackedSong(0xa9);
    }
    if (menu->phaseFrame > 29)
        ResultMenu_SetPhase(menu, Transformation_Charge);
    else
        menu->phaseFrame++;
}
