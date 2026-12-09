#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActor_UpdateState29Command(void *);
void SceneActor_UpdateState1Command(void *);
void SceneActor_UpdateState2Command(void *);
void SceneActor_UpdateState3Command(void *);
void SceneActor_UpdateDirectionalTrigger(struct Ratatosk *p);
void SceneActor_UpdateState18Command(void *);
void SceneActor_UpdateState15Command(void *);
void SceneActor_UpdateState21Command(void *);
void SceneActor_UpdateState26Command(void *);
void SceneActor_UpdateState27Command(void *);
void SceneActor_UpdateState28AndReturnCommand(void *);
void SceneActor_UpdateState24AndConditionalReturnCommand(void *);
void SceneActor_UpdateState22Command(void *);
void SceneActor_UpdateState13Then29Command(void *);
void SceneActor_UpdateState14AndReturnCommand(void *);
void SceneActor_UpdateState28Command(void *);
void SceneActor_UpdateState30AndRestartCommand(void *);
void SceneActor_UpdateState31AndRestartCommand(void *);
void SceneActor_UpdateState32Command(void *);
void SceneActor_UpdateState33Command(void *);
void SceneActor_UpdateState34Command(void *);
void Ratatosk_UpdateTriggerState35(void *);
void Ratatosk_UpdateTriggerState36(void *);
static void *sRatatoskScriptedStateHandlers[] = {
    SceneActor_UpdateState29Command,
    SceneActor_UpdateState1Command,
    SceneActor_UpdateState2Command,
    SceneActor_UpdateState3Command,
    SceneActor_UpdateDirectionalTrigger,
    SceneActor_UpdateState18Command,
    SceneActor_UpdateState15Command,
    SceneActor_UpdateState21Command,
    SceneActor_UpdateState26Command,
    SceneActor_UpdateState27Command,
    SceneActor_UpdateState28AndReturnCommand,
    SceneActor_UpdateState24AndConditionalReturnCommand,
    SceneActor_UpdateState22Command,
    SceneActor_UpdateState13Then29Command,
    SceneActor_UpdateState14AndReturnCommand,
    SceneActor_UpdateState28Command,
    SceneActor_UpdateState30AndRestartCommand,
    SceneActor_UpdateState31AndRestartCommand,
    SceneActor_UpdateState32Command,
    SceneActor_UpdateState33Command,
    SceneActor_UpdateState34Command,
    Ratatosk_UpdateTriggerState35,
    Ratatosk_UpdateTriggerState36,
};
s32 Callback_InvokeActor(void *, void *);
void Ratatosk_UpdateScriptedState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskScriptedStateHandlers[p->actionPhase]);
}
