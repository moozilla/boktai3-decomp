#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"

void Rfu_ReqCallback(u16);

void RfuManager_SetMscCallback(void (*callback)(u16 reqCommandId))
{
    gRfuLinkManager.mscCallback = callback;
    rfu_setMSCCallback(Rfu_ReqCallback);
}
