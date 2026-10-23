#include "global.h"
void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void *, void *);
void Task_Kill(void *);
void ScriptCombatActor_UpdateState(void);
void ScriptCombatActor_Destroy(void);
s32 ScriptCombatActor_InitializeFromScript(void *, void *);
void *ScriptCombatActor_CreateFromScript(void *p)
{
    void *r = Task_Create(8, 0x1e0);
    if (r) {
        Task_SetCallbacks(r, ScriptCombatActor_UpdateState, ScriptCombatActor_Destroy);
        if (ScriptCombatActor_InitializeFromScript(r, p) < 0) {
            Task_Kill(r);
            return 0;
        }
        return r;
    }
}
