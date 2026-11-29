#include "global.h"
#include "link/wireless/rfu_manager.h"

void RfuManager_SetEventCallback(void (*callback)(u8 message, u8 paramCount))
{
    gRfuLinkManager.eventCallback = callback;
}
