#include "global.h"
#include "engine/runtime.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"

s32 Wireless_CheckAdapterReady(void)
{
    if (rfu_REQBN_softReset_and_checkID() == RFU_ID)
        return 1;
    if (gVBlankFrameCounter >= WIRELESS_ADAPTER_TIMEOUT_FRAMES)
        return -1;
    return 0;
}
