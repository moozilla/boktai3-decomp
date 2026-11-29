#include "global.h"
#include "link/wireless/rfu_manager.h"

void RfuManager_SetEventCallback(u32 a)
{
    gRfuLinkManager.unk40 = a;
}
