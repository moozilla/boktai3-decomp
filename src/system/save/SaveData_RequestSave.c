#include "global.h"
#include "engine/runtime.h"
#include "link/session/session_save.h"
/* SaveData_RequestSave: Marks the session header for saving */
static inline void Save_SetRequest(u32 value, struct SessionSave *session)
{
    session->saveRequested = value;
}
void SaveData_RequestSave(void)
{
    Save_SetRequest(TRUE, gSessionState);
}
