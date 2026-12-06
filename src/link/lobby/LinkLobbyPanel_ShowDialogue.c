#include "global.h"
#include "engine/engine.h"
#include "link/lobby/record_menu.h"
// Clears and shows the scrolling dialogue; same role as LinkRecordPanel_ShowDialogue
// Empty state callback; same role as LinkRecordPanel_OnIdle
// Hides dialogue; tilemaps and sprites; sets menu request 2; runs the exit script and kills the task
// Runs the finish script and kills the task; same role as LinkRecordPanel_RunCompletionScript

void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestShow(void);
void ScrollingDialogue_HideImmediately(void);
void LinkLobbyPanel_HideSprites(struct RecordMenu *menu);
void LinkSession_SetMenuRequest(u32 request);

void LinkLobbyPanel_ShowDialogue(void)
{
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestShow();
}

void LinkLobbyPanel_OnIdle(void)
{
}

void LinkLobbyPanel_RunExitScript(struct RecordMenu *menu)
{
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    Bg_ClearTilemap(0);
    Bg_ClearTilemap(1);
    Bg_ClearTilemap(2);
    Bg_ClearTilemap(3);
    LinkLobbyPanel_HideSprites(menu);
    LinkSession_SetMenuRequest(2);
    if (menu->exitScript) {
        Script_Call(menu->exitScript, NULL);
        Task_Kill(menu);
    }
}

void LinkLobbyPanel_RunCompletionScript(struct RecordMenu *menu)
{
    if (menu->finishScript) {
        Script_Call(menu->finishScript, NULL);
        Task_Kill(menu);
    }
}
