#include "global.h"
void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void *, void *);
s32 SceneStimulus_InitFromScript(void *, u32, u32);
void Task_Kill(void *);
void SceneStimulus_UpdateTask(void);
void SceneStimulus_DestroyTask(void);

/* Its two arguments are passed on to SceneStimulus_InitFromScript, which takes neither. */
void *SceneStimulus_CreateFromScript(u32 ignoredA, u32 ignoredB)
{
    void *state = Task_Create(5, 0xD8);
    if (state) {
        Task_SetCallbacks(state, SceneStimulus_UpdateTask, SceneStimulus_DestroyTask);
        if (SceneStimulus_InitFromScript(state, ignoredA, ignoredB) < 0) {
            Task_Kill(state);
            return 0;
        }
    }
    return state;
}
