#include "global.h"
#include "gba/m4a_internal.h"
// Wraps m4aSoundVSyncOn

void Sound_EnableVSync(void)
{
    m4aSoundVSyncOn();
}
