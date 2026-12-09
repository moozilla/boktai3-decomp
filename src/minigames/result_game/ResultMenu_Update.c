#include "global.h"
#include "minigames/result_game/result_menu.h"
#include "minigames/result_game/result_tutorial.h"
int Solar_GetLevel(void);
void Camera_SetPosition(void *);
int ResultMenu_Update(struct ResultMenu *menu)
{
    menu->level = Solar_GetLevel();
    Callback_InvokeActor(menu, menu->update);
    ResultMenu_UpdateDisplay(menu);
    Camera_SetPosition(&menu->cameraPosition);
    return 0;
}
