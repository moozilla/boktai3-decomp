#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"

void RfuManager_UpdateLinkRecovery(u16);
void RfuManager_CompletePendingMscCycle(void);

void Rfu_ReqCallback(u16 reqCommandId)
{
    u8 active = gRfuLinkManager.active;
    u8 ack;

    gRfuLinkManager.active = 0;
    gRfuLinkManager.msc_exe_flag = 1;
    if (gRfuLinkStatus->parentChild == MODE_CHILD) {
        RfuManager_UpdateLinkRecovery(reqCommandId);
        if (gRfuLinkManager.childClockSlave_flag != 1) {
            RfuManager_CompletePendingMscCycle();
            gRfuLinkManager.msc_exe_flag = 0;
            gRfuLinkManager.active = active;
            return;
        }
    } else {
        if (rfu_UNI_PARENT_getDRAC_ACK(&ack) == 0) {
            gRfuLinkManager.parentAck_flag |= ack;
        }
    }
    if (gRfuLinkManager.mscCallback != NULL) {
        gRfuLinkManager.mscCallback(reqCommandId);
        rfu_waitREQComplete();
        if (gRfuLinkManager.childClockSlave_flag == 2) {
            RfuManager_CompletePendingMscCycle();
        }
    }
    gRfuLinkManager.msc_exe_flag = 0;
    gRfuLinkManager.active = active;
}
