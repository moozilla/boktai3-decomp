#include "global.h"
#include "engine/ram.h"
// kills the gDirectionBurstEmitter task (the shot pool created by Hresvelgr_CreateShotPool)
void Task_Kill(void *);

void Hresvelgr_KillShotPoolTask(void)
{
    Task_Kill(gDirectionBurstEmitter);
}
