#include "global.h"
#include "ui/save/save_menu.h"
// Runs the completion script at 0x1028 and kills the task

void LinkScorePanel_RunCompletionScript(struct SaveMenu *menu)
{
    if (menu->unknown1028) {
        Script_Call(menu->unknown1028, 0);
        Task_Kill(menu);
    }
}
