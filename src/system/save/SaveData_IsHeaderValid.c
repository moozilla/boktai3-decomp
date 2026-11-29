#include "global.h"
#include "link/session/session_save.h"
u32 SaveData_IsHeaderValid(void)
{
    if (gSessionState->magic == SESSION_SAVE_MAGIC)
        return 1;
    return 0;
}
