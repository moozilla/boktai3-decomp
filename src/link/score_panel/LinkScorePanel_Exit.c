#include "global.h"
// Hides dialogue; tilemaps and sprites; sets menu request 1 and kills the task
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_HideImmediately(void);
void Bg_ClearTilemap(s32);
void LinkScorePanel_HideSprites(void *);
void LinkSession_SetMenuRequest(s32);
void Task_Kill(void *);
void LinkScorePanel_Exit(void *task)
{
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    LinkScorePanel_HideSprites(task);
    LinkSession_SetMenuRequest(1);
    Task_Kill(task);
}
