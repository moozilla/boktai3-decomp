#include "global.h"
#include "gba/m4a_internal.h"
// Wraps m4aSoundVSyncOff

void Sound_DisableVSync(void)
{
    m4aSoundVSyncOff();
}
