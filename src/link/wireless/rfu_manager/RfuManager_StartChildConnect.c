#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"

void RfuManager_NotifyEvent(u32, u32);

/* librfu rfu_LMAN_CHILD_connectParent: connects to the parent candidate with this id. */
u32 RfuManager_StartChildConnect(u16 id, u16 connectPeriod)
{
    u8 i;
    if (gRfuLinkManager.state != LMAN_STATE_READY &&
        (gRfuLinkManager.state < LMAN_STATE_START_SEARCH_PARENT ||
         gRfuLinkManager.state > LMAN_STATE_END_SEARCH_PARENT)) {
        gRfuLinkManager.event.words.code = 1;
        RfuManager_NotifyEvent(LMAN_MSG_LMAN_API_ERROR_RETURN, 1);
        return 1;
    }
    if (!rfu_getMasterSlave()) {
        gRfuLinkManager.event.words.code = 2;
        RfuManager_NotifyEvent(LMAN_MSG_LMAN_API_ERROR_RETURN, 1);
        return 2;
    }
    for (i = 0; i < gRfuLinkStatus->findParentCount; i++) {
        if (gRfuLinkStatus->partner[i].id == id)
            break;
    }
    if (gRfuLinkStatus->findParentCount == 0 || i == gRfuLinkStatus->findParentCount) {
        gRfuLinkManager.event.words.code = 3;
        RfuManager_NotifyEvent(LMAN_MSG_LMAN_API_ERROR_RETURN, 1);
        return 3;
    }
    if (gRfuLinkManager.state == LMAN_STATE_READY ||
        gRfuLinkManager.state == LMAN_STATE_START_SEARCH_PARENT) {
        gRfuLinkManager.state = LMAN_STATE_START_CONNECT_PARENT;
        gRfuLinkManager.next_state = LMAN_STATE_POLL_CONNECT_PARENT;
    } else {
        gRfuLinkManager.state = LMAN_STATE_END_SEARCH_PARENT;
        gRfuLinkManager.next_state = LMAN_STATE_START_CONNECT_PARENT;
    }
    gRfuLinkManager.work = id;
    gRfuLinkManager.connect_period = connectPeriod;
    if (gRfuLinkManager.pcswitch_flag != 0)
        gRfuLinkManager.pcswitch_flag = PCSWITCH_CP;
    return 0;
}
