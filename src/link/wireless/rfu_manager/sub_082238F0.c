#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
void RfuManager_ResetConnectionState(void);
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);

/* Cancels the current RFU operation: with a nonzero argument resets the
   connection outright, otherwise steps the state back and reports it. */
void sub_082238F0(u8 reset)
{
    struct RfuLinkManager *m;
    u8 event = 0;
    gRfuLinkManager.pcswitch_flag = 0;
    m = &gRfuLinkManager;
    if (reset) {
        RfuManager_ResetConnectionState();
        m->state = LMAN_STATE_FORCED_STOP;
        return;
    }
    switch (m->state) {
        case LMAN_STATE_START_SEARCH_CHILD:
            m->state = LMAN_STATE_WAIT_RECV_CHILD_NAME;
            m->next_state = LMAN_STATE_READY;
            event = LMAN_MSG_SEARCH_CHILD_PERIOD_EXPIRED;
            break;
        case LMAN_STATE_POLL_SEARCH_CHILD:
        case LMAN_STATE_END_SEARCH_CHILD:
            m->state = LMAN_STATE_END_SEARCH_CHILD;
            m->next_state = LMAN_STATE_WAIT_RECV_CHILD_NAME;
            break;
        case LMAN_STATE_WAIT_RECV_CHILD_NAME:
        case LMAN_STATE_SEND_CHILD_NAME:
            break;
        case LMAN_STATE_START_SEARCH_PARENT:
            m->next_state = LMAN_STATE_READY;
            m->state = LMAN_STATE_READY;
            event = LMAN_MSG_SEARCH_PARENT_PERIOD_EXPIRED;
            break;
        case LMAN_STATE_POLL_SEARCH_PARENT:
        case LMAN_STATE_END_SEARCH_PARENT:
            m->state = LMAN_STATE_END_SEARCH_PARENT;
            m->next_state = LMAN_STATE_READY;
            break;
        case LMAN_STATE_START_CONNECT_PARENT:
            m->next_state = LMAN_STATE_READY;
            m->state = LMAN_STATE_READY;
            event = LMAN_MSG_CONNECT_PARENT_FAILED;
            break;
        case LMAN_STATE_POLL_CONNECT_PARENT:
        case LMAN_STATE_END_CONNECT_PARENT:
            m->state = LMAN_STATE_END_CONNECT_PARENT;
            break;
        case LMAN_STATE_START_LINK_RECOVERY:
            m->state = m->state_bak[0];
            m->next_state = m->state_bak[1];
            RfuManager_DisconnectAndWait(gRfuLinkStatus->linkLossSlotFlag);
            m->event.words.code = gRfuLinkStatus->linkLossSlotFlag;
            RfuManager_NotifyEvent(LMAN_MSG_LINK_RECOVERY_FAILED_AND_DISCONNECTED, 1);
            return;
        case LMAN_STATE_POLL_LINK_RECOVERY:
        case LMAN_STATE_END_LINK_RECOVERY:
            m->state = LMAN_STATE_END_LINK_RECOVERY;
            break;
        default:
            m->next_state = LMAN_STATE_READY;
            m->state = LMAN_STATE_READY;
            event = LMAN_MSG_MANAGER_STOPPED;
            break;
    }
    if (m->state == LMAN_STATE_READY)
        RfuManager_NotifyEvent(event, 0);
}
