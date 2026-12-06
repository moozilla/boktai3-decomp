#include "global.h"
#include "engine/ram.h"
// kills the gEffectPoolManager task
void Task_Kill(void *);

void HresvelgrEffectPool_KillTask(void)
{
    Task_Kill(gEffectPoolManager);
}
