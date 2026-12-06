#include "global.h"
#include "gba/io_reg.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Times out or fails the child-name send then waits for clock slave release and disconnects with LMAN_MSG_CHILD_NAME_SEND_FAILED; librfu CHILD_checkSend
void RfuManager_NotifyEvent(u32, u32);
void RfuManager_RequestMscCycleCompletion(void);
void RfuManager_DisconnectAndWait(u32);
// confidence=low: counts down the slot timeout and tears the link down when it expires.
void RfuManager_CheckChildNameSend(void)
{
    u16 ime = REG_IME; // concession-ok(literal-local): saved IME of the critical section
    REG_IME = 0;
    if (gRfuLinkManager.state == LMAN_STATE_SEND_CHILD_NAME) {
        if (--gRfuLinkManager.nameAcceptTimer.count[gRfuLinkManager.child_slot] == 0 ||
            gRfuSlotStatusNI[gRfuLinkManager.child_slot]->send.state == SLOT_STATE_SEND_FAILED) {
            RfuManager_RequestMscCycleCompletion();
            gRfuLinkManager.state = LMAN_STATE_WAIT_CHILD_DISCONNECT;
            rfu_clearSlot(TYPE_NI_SEND, gRfuLinkManager.child_slot);
            gRfuLinkManager.nameAcceptTimer.active &= ~(1 << gRfuLinkManager.child_slot);
            gRfuLinkManager.nameAcceptTimer.count[gRfuLinkManager.child_slot] = 0;
        }
    }
    REG_IME = ime;
    if (gRfuLinkManager.state == LMAN_STATE_WAIT_CHILD_DISCONNECT) {
        if (gRfuLinkManager.childClockSlave_flag == 1)
            RfuManager_RequestMscCycleCompletion();
        if (gRfuLinkManager.childClockSlave_flag == 0) {
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            gRfuLinkManager.state = LMAN_STATE_READY;
            RfuManager_DisconnectAndWait(gRfuLinkStatus->connSlotFlag |
                                         gRfuLinkStatus->linkLossSlotFlag);
            gRfuLinkManager.event.words.code = 0;
            RfuManager_NotifyEvent(LMAN_MSG_CHILD_NAME_SEND_FAILED_AND_DISCONNECTED, 1);
        }
    }
}
