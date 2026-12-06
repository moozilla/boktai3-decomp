#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Per-frame manager entity: issues the rfu_REQ for the current state then services recovery and child names and failing targets; librfu rfu_LMAN_manager
struct RfuConfig {
    u8 maxMFrame, mcTimer;
    u16 availSlotFlag;
    u8 mbootFlag, pad5;
    u16 serialNo;
    const u8 *gname;
    const u8 *uname;
};
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_StepSlotTimer(u32);
u32 RfuManager_ResetAndCheckAdapter(void);
u8 RfuManager_UpdateLinkRecovery(u16);
void RfuManager_UpdateChildAdmissions(void);
void RfuManager_CheckChildNameSend(void);
void RfuManager_StartPendingRecovery(void);
void RfuManager_DropFailingTargets(void);

/* Per-frame RFU manager update: issues the request for the current state,
   then services link recovery and the child slots. */
void RfuManager_Update(u32 arg)
{
    if (gRfuLinkManager.eventCallback == NULL && gRfuLinkManager.state != LMAN_STATE_READY) {
        gRfuLinkManager.state = LMAN_STATE_READY;
        return;
    }
    if (gRfuLinkManager.pcswitch_flag)
        RfuManager_StepSlotTimer(arg);
    do {
        if (gRfuLinkManager.state != LMAN_STATE_READY) {
            rfu_waitREQComplete();
            gRfuLinkManager.active = 1;
            switch (gRfuLinkManager.state) {
                case LMAN_STATE_FORCED_STOP: {
                    u32 result = RfuManager_ResetAndCheckAdapter();
                    u8 event = result == RFU_ID ? LMAN_MSG_MANAGER_FORCED_STOPPED_AND_RFU_RESET : LMAN_MSG_RFU_FATAL_ERROR;
                    gRfuLinkManager.next_state = LMAN_STATE_READY;
                    gRfuLinkManager.state = LMAN_STATE_READY;
                    RfuManager_NotifyEvent(event, 0);
                    break;
                }
                case LMAN_STATE_CHECK_ADAPTER_ID:
                    if (RfuManager_ResetAndCheckAdapter() == RFU_ID) {
                        gRfuLinkManager.state = gRfuLinkManager.next_state;
                        gRfuLinkManager.next_state = LMAN_STATE_CONFIG_SYSTEM;
                    } else {
                        gRfuLinkManager.next_state = LMAN_STATE_READY;
                        gRfuLinkManager.state = LMAN_STATE_READY;
                        RfuManager_NotifyEvent(LMAN_MSG_RFU_FATAL_ERROR, 0);
                    }
                    break;
                case LMAN_STATE_RESET_ADAPTER:
                    rfu_REQ_reset();
                    break;
                case LMAN_STATE_CONFIG_SYSTEM:
                    rfu_REQ_configSystem(gRfuLinkManager.config->availSlotFlag,
                                         gRfuLinkManager.config->maxMFrame,
                                         gRfuLinkManager.config->mcTimer);
                    break;
                case LMAN_STATE_CONFIG_GAME_DATA:
                    rfu_REQ_configGameData(
                        gRfuLinkManager.config->mbootFlag, gRfuLinkManager.config->serialNo,
                        gRfuLinkManager.config->gname, gRfuLinkManager.config->uname);
                    break;
                case LMAN_STATE_START_SEARCH_CHILD:
                    rfu_REQ_startSearchChild();
                    break;
                case LMAN_STATE_POLL_SEARCH_CHILD:
                    rfu_REQ_pollSearchChild();
                    break;
                case LMAN_STATE_END_SEARCH_CHILD:
                    rfu_REQ_endSearchChild();
                    break;
                case LMAN_STATE_START_SEARCH_PARENT:
                    rfu_REQ_startSearchParent();
                    break;
                case LMAN_STATE_POLL_SEARCH_PARENT:
                    rfu_REQ_pollSearchParent();
                    break;
                case LMAN_STATE_END_SEARCH_PARENT:
                    rfu_REQ_endSearchParent();
                    break;
                case LMAN_STATE_START_CONNECT_PARENT:
                    rfu_REQ_startConnectParent(gRfuLinkManager.work);
                    break;
                case LMAN_STATE_POLL_CONNECT_PARENT:
                    rfu_REQ_pollConnectParent();
                    break;
                case LMAN_STATE_END_CONNECT_PARENT:
                    rfu_REQ_endConnectParent();
                    break;
                case LMAN_STATE_START_LINK_RECOVERY:
                    rfu_REQ_CHILD_startConnectRecovery(gRfuLinkStatus->linkLossSlotFlag);
                    break;
                case LMAN_STATE_POLL_LINK_RECOVERY:
                    rfu_REQ_CHILD_pollConnectRecovery();
                    break;
                case LMAN_STATE_END_LINK_RECOVERY:
                    rfu_REQ_CHILD_endConnectRecovery();
                    break;
                case LMAN_STATE_MS_CHANGE:
                    rfu_REQ_changeMasterSlave();
                    break;
                case LMAN_STATE_STOP_MODE:
                    rfu_REQ_stopMode();
                    break;
            }
            rfu_waitREQComplete();
            gRfuLinkManager.active = 0;
        }
    } while ((u8)(gRfuLinkManager.state - LMAN_STATE_END_LINK_RECOVERY) <=
             LMAN_STATE_MS_CHANGE - LMAN_STATE_END_LINK_RECOVERY);
    if (gRfuLinkStatus->parentChild == MODE_PARENT && RfuManager_UpdateLinkRecovery(0))
        return;
    RfuManager_UpdateChildAdmissions();
    RfuManager_CheckChildNameSend();
    RfuManager_StartPendingRecovery();
    RfuManager_DropFailingTargets();
}
