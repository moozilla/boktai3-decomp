#include "global.h"
#include "link/session/session_save.h"
// Calls Save_ReadContinuation for the session's selected slot
u8 Save_ReadContinuation(u8);

u8 Save_ReadCurrentContinuation(void)
{
    return Save_ReadContinuation(gSessionState->selectedSlot);
}
