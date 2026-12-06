#include "global.h"
#include "engine/ram.h"
// kills the gHresvelgrProjectilePool task; between Hresvelgr_InitializeProjectilePool and Hresvelgr_CreateProjectilePool
void Task_Kill(void *);

void Hresvelgr_KillProjectilePoolTask(void)
{
    Task_Kill(gHresvelgrProjectilePool);
}
