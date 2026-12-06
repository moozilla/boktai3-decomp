#include "global.h"
#include "engine/ram.h"
// Returns the transfer status when negative (error) and 0 otherwise

s32 Serial_GetErrorStatus(void)
{
    s32 status = gSerialTransferStatus;
    if (status >= 0)
        status = 0;
    return status;
}
