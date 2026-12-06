#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Cancels the current manager operation by stepping the state back or forcing a reset and notifies the event; librfu rfu_LMAN_stopManager
void RfuManager_ResetConnectionState(void);
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);

/* Cancels the current RFU operation: with a nonzero argument resets the
   connection outright, otherwise steps the state back and reports it. */
void RfuManager_Stop(u8 reset)
{
    u8 event = 0;
    gRfuLinkManager.pcswitch_flag = 0;
    if (reset) {
        RfuManager_ResetConnectionState();
        gRfuLinkManager.state = LMAN_STATE_FORCED_STOP;
        return;
    }
    switch (gRfuLinkManager.state) {
        case LMAN_STATE_START_SEARCH_CHILD:
            gRfuLinkManager.state = LMAN_STATE_WAIT_RECV_CHILD_NAME;
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            event = LMAN_MSG_SEARCH_CHILD_PERIOD_EXPIRED;
            break;
        case LMAN_STATE_POLL_SEARCH_CHILD:
        case LMAN_STATE_END_SEARCH_CHILD:
            gRfuLinkManager.state = LMAN_STATE_END_SEARCH_CHILD;
            gRfuLinkManager.next_state = LMAN_STATE_WAIT_RECV_CHILD_NAME;
            break;
        case LMAN_STATE_WAIT_RECV_CHILD_NAME:
        case LMAN_STATE_SEND_CHILD_NAME:
            break;
        case LMAN_STATE_START_SEARCH_PARENT:
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            gRfuLinkManager.state = LMAN_STATE_READY;
            event = LMAN_MSG_SEARCH_PARENT_PERIOD_EXPIRED;
            break;
        case LMAN_STATE_POLL_SEARCH_PARENT:
        case LMAN_STATE_END_SEARCH_PARENT:
            gRfuLinkManager.state = LMAN_STATE_END_SEARCH_PARENT;
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            break;
        case LMAN_STATE_START_CONNECT_PARENT:
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            gRfuLinkManager.state = LMAN_STATE_READY;
            event = LMAN_MSG_CONNECT_PARENT_FAILED;
            break;
        case LMAN_STATE_POLL_CONNECT_PARENT:
        case LMAN_STATE_END_CONNECT_PARENT:
            gRfuLinkManager.state = LMAN_STATE_END_CONNECT_PARENT;
            break;
        case LMAN_STATE_START_LINK_RECOVERY:
            gRfuLinkManager.state = gRfuLinkManager.state_bak[0];
            gRfuLinkManager.next_state = gRfuLinkManager.state_bak[1];
            RfuManager_DisconnectAndWait(gRfuLinkStatus->linkLossSlotFlag);
            gRfuLinkManager.event.words.code = gRfuLinkStatus->linkLossSlotFlag;
            RfuManager_NotifyEvent(LMAN_MSG_LINK_RECOVERY_FAILED_AND_DISCONNECTED, 1);
            return;
        case LMAN_STATE_POLL_LINK_RECOVERY:
        case LMAN_STATE_END_LINK_RECOVERY:
            gRfuLinkManager.state = LMAN_STATE_END_LINK_RECOVERY;
            break;
        default:
            gRfuLinkManager.next_state = LMAN_STATE_READY;
            gRfuLinkManager.state = LMAN_STATE_READY;
            event = LMAN_MSG_MANAGER_STOPPED;
            break;
    }
    if (gRfuLinkManager.state == LMAN_STATE_READY)
        RfuManager_NotifyEvent(event, 0);
}
