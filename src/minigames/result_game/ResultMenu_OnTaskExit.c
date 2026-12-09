#include "global.h"
#include "minigames/result_game/result_menu.h"


s32 ResultMenu_OnTaskExit(void *p)
{
    ResultMenu_DestroyGraphics(p);
    return 0;
}
