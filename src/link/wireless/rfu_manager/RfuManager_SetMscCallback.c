#include "global.h"
#include "link/wireless/rfu_manager.h"

void Rfu_ReqCallback(void);
void rfu_setMSCCallback(void *);

void RfuManager_SetMscCallback(u32 a)
{
    gRfuLinkManager.unk44 = a;
    rfu_setMSCCallback(Rfu_ReqCallback);
}
