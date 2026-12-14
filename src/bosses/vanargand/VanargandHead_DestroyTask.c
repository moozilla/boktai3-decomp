#include "global.h"

void VanargandHead_Hide(void *);
void Task_Kill(void *);

void VanargandHead_DestroyTask(void *p)
{
    VanargandHead_Hide(p);
    Task_Kill(p);
}
