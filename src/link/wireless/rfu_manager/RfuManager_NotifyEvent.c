#include "global.h"
#include "link/wireless/rfu_manager.h"

void RfuManager_NotifyEvent(u8 message, u8 paramCount)
{
    if (gRfuLinkManager.eventCallback != NULL)
        gRfuLinkManager.eventCallback(message, paramCount);
    gRfuLinkManager.event.words.value = 0;
    gRfuLinkManager.event.words.code = 0;
}
