#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);
void RfuManager_CompletePendingMscCycle(void);
void RfuManager_ClearState(void);
void RfuManager_FinishSlotReception(void);
u8 RfuManager_FindAllowedParents(void);
void RfuManager_RemoveSendTargets(void);
void RfuManager_UpdateLinkRecovery(u16);
// pret/pokeemerald AgbRfu_LinkManager.c: rfu_LMAN_PARENT_checkRecvChildName
void RfuManager_UpdateChildAdmissions(void)
{
    u8 newSlot;
    u8 newAcceptSlot;
    u8 i;
    u8 flags;
    u8 tgtSlot;
    const u16 *ptr;

    if (gRfuLinkManager.state == LMAN_STATE_START_SEARCH_CHILD ||
        gRfuLinkManager.state == LMAN_STATE_POLL_SEARCH_CHILD ||
        gRfuLinkManager.state == LMAN_STATE_END_SEARCH_CHILD ||
        gRfuLinkManager.state == LMAN_STATE_WAIT_RECV_CHILD_NAME) {
        newSlot = ((gRfuLinkStatus->connSlotFlag ^ gRfuLinkManager.connectSlot_flag_old) &
                   gRfuLinkStatus->connSlotFlag) &
                  ~gRfuLinkStatus->getNameFlag;
        gRfuLinkManager.connectSlot_flag_old = gRfuLinkStatus->connSlotFlag;
        if (newSlot) {
            gRfuLinkManager.event.words.code = newSlot;
            RfuManager_NotifyEvent(LMAN_MSG_NEW_CHILD_CONNECT_DETECTED, 1);
        }
        newAcceptSlot = 0;
        for (i = 0; i < 4; i++) {
            tgtSlot = 1 << i;
            flags = 0;
            if (newSlot & tgtSlot) {
                gRfuLinkManager.nameAcceptTimer.count[i] = gRfuLinkManager.nameAcceptTimer.count_max;
                gRfuLinkManager.nameAcceptTimer.active |= tgtSlot;
            } else if (gRfuLinkManager.nameAcceptTimer.active & tgtSlot) {
                if (gRfuSlotStatusNI[i]->recv.state == SLOT_STATE_RECV_SUCCESS) {
                    if (gRfuSlotStatusNI[i]->recv.dataType == 1) {
                        flags = 2;
                        for (ptr = gRfuLinkManager.acceptable_serialNo_list; *ptr != 0xFFFF; ptr++) {
                            if (gRfuLinkStatus->partner[i].serialNo == *ptr) {
                                gRfuLinkManager.acceptSlot_flag |= tgtSlot;
                                gRfuLinkManager.acceptCount++;
                                newAcceptSlot |= tgtSlot;
                                flags |= 1;
                                break;
                            }
                        }
                        if (!(flags & 1))
                            flags |= 4;
                    }
                } else if (--gRfuLinkManager.nameAcceptTimer.count[i] == 0) {
                    flags = 2 | 4;
                }
                if (flags & 2) {
                    gRfuLinkManager.nameAcceptTimer.active &= ~tgtSlot;
                    gRfuLinkManager.nameAcceptTimer.count[i] = 0;
                    rfu_clearSlot(TYPE_NI_RECV, i);
                }
                if (flags & 4)
                    gRfuLinkManager.reserveDisconnectSlot_flag |= tgtSlot;
            }
        }
        if (newAcceptSlot) {
            gRfuLinkManager.event.words.code = newAcceptSlot;
            RfuManager_NotifyEvent(LMAN_MSG_NEW_CHILD_CONNECT_ACCEPTED, 1);
        }
        if (gRfuLinkManager.reserveDisconnectSlot_flag) {
            flags = 1;
            if (gRfuLinkStatus->sendSlotUNIFlag) {
                if ((gRfuLinkManager.parentAck_flag & gRfuLinkManager.acceptSlot_flag) != gRfuLinkManager.acceptSlot_flag)
                    flags = 0;
            }
            if (flags) {
                RfuManager_DisconnectAndWait(gRfuLinkManager.reserveDisconnectSlot_flag);
                gRfuLinkManager.event.words.code = gRfuLinkManager.reserveDisconnectSlot_flag;
                gRfuLinkManager.reserveDisconnectSlot_flag = 0;
                RfuManager_NotifyEvent(LMAN_MSG_NEW_CHILD_CONNECT_REJECTED, 1);
            }
        }
        if (gRfuLinkManager.nameAcceptTimer.active == 0 && gRfuLinkManager.state == LMAN_STATE_WAIT_RECV_CHILD_NAME) {
            if (gRfuLinkManager.pcswitch_flag == 0) {
                gRfuLinkManager.state = gRfuLinkManager.next_state = LMAN_STATE_READY;
                RfuManager_NotifyEvent(LMAN_MSG_END_WAIT_CHILD_NAME, 0);
            } else {
                if (gRfuLinkManager.pcswitch_flag == 2) {
                    gRfuLinkManager.pcswitch_flag = 3;
                    gRfuLinkManager.state = LMAN_STATE_START_SEARCH_PARENT;
                } else {
                    gRfuLinkManager.pcswitch_flag = 1;
                    gRfuLinkManager.state = LMAN_STATE_START_SEARCH_CHILD;
                }
                if (gRfuLinkManager.acceptSlot_flag) {
                    gRfuLinkManager.connect_period = 0;
                    gRfuLinkManager.pcswitch_flag = 8;
                    gRfuLinkManager.state = LMAN_STATE_START_SEARCH_CHILD;
                }
            }
        }
    }
}
