#include "global.h"
#include "engine/ram.h"
// kills the gMotionEntryManager task (motion entry pool used by HresvelgrMotion_*)
void Task_Kill(void *);

void HresvelgrMotion_KillManagerTask(void)
{
    Task_Kill(gMotionEntryManager);
}
