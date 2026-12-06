#include "global.h"
#include "engine/runtime.h"
// Clears transition flags and the scene counter and inits scene state and locals then calls the entry procedure or the main script block
void SceneLifecycle_InitSceneState(void);
void Script_ResetLocalVariables(void);
s32 Script_Call(u32, void *);
void Script_RunMainBlock(void);

bool32 SceneLifecycle_RunEntryScript(struct SceneRuntimeTask *scene)
{
    u32 id;
    gSceneTransitionFlags = 0;
    scene->counter = 0;
    SceneLifecycle_InitSceneState();
    Script_ResetLocalVariables();
    if ((id = gScriptEntryProcedure) != 0)
        Script_Call(id, NULL);
    if (id == 0)
        Script_RunMainBlock();
    return TRUE;
}