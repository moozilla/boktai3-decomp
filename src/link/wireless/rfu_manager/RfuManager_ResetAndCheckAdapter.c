#include "global.h"
#include "link/wireless/rfu_manager.h"
u32 rfu_REQBN_softReset_and_checkID(void);
void RfuManager_CompletePendingMscCycle(void);
u32 RfuManager_ResetAndCheckAdapter(void)
{
    u32 r = rfu_REQBN_softReset_and_checkID();
    if (r == 0x8001)
        gRfuLinkManager.RFU_powerOn_flag = 1;
    if (gRfuLinkManager.state != 0x17 && gRfuLinkManager.state != 1) {
        gRfuLinkManager.next_state = 0;
        gRfuLinkManager.state = 0;
    }
    gRfuLinkManager.pcswitch_flag = 0;
    gRfuLinkManager.reserveDisconnectSlot_flag = 0;
    gRfuLinkManager.acceptCount = 0;
    gRfuLinkManager.acceptSlot_flag = 0;
    gRfuLinkManager.parent_child = 0xff;
    RfuManager_CompletePendingMscCycle();
    return r;
}
