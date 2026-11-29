#include "global.h"
#include "engine/ram.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_OnLinkEvent(u8 command)
{
    WirelessController *p = gWirelessController;

    if (!p)
        return;
    switch (command) {
        case LMAN_MSG_INITIALIZE_COMPLETED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_CHILD_SEARCH);
            break;
        case LMAN_MSG_NEW_CHILD_CONNECT_DETECTED:
        case LMAN_MSG_NEW_CHILD_CONNECT_REJECTED:
        case LMAN_MSG_CHANGE_AGB_CLOCK_SLAVE:
            break;
        case LMAN_MSG_NEW_CHILD_CONNECT_ACCEPTED:
            p->connectedSlots |= gRfuLinkManager.event.param[0];
            break;
        case LMAN_MSG_SEARCH_CHILD_PERIOD_EXPIRED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_CHILD_SEARCH);
            break;
        case LMAN_MSG_END_WAIT_CHILD_NAME:
            if (!gRfuLinkStatus->connCount)
                WirelessController_SetOperation(p, WIRELESS_OP_START_CHILD_SEARCH);
            else
                WirelessController_SetOperation(p, WIRELESS_OP_WAIT_PARENT_TRANSFER);
            break;
        case LMAN_MSG_LINK_LOSS_DETECTED_AND_START_RECOVERY:
            p->selectedSlots |= gRfuLinkManager.event.param[0];
            break;
        case LMAN_MSG_LINK_RECOVERY_SUCCEEDED:
            p->selectedSlots &= ~gRfuLinkManager.event.bytes.bits;
            break;
        case LMAN_MSG_LINK_LOSS_DETECTED_AND_DISCONNECTED:
        case LMAN_MSG_LINK_RECOVERY_FAILED_AND_DISCONNECTED:
            p->connectedSlots &= ~gRfuLinkManager.event.param[0];
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (!p->connectedSlots)
                WirelessController_SetOperation(p, WIRELESS_OP_SEARCH_RESTART_DELAY);
            break;
        case LMAN_MSG_LINK_DISCONNECTED_BY_USER:
            p->connectedSlots &= ~gRfuLinkManager.event.param[0];
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (!p->connectedSlots)
                WirelessController_SetOperation(p, WIRELESS_OP_SEARCH_RESTART_DELAY);
            break;
        case LMAN_MSG_RFU_POWER_DOWN:
            WirelessController_SetOperation(p, WIRELESS_OP_RESET_CONTROLLER);
            break;
        case LMAN_MSG_MANAGER_STOPPED:
            WirelessController_SetOperation(p, WIRELESS_OP_START_CHILD_SEARCH);
            break;
        case LMAN_MSG_MANAGER_FORCED_STOPPED_AND_RFU_RESET:
            WirelessController_SetOperation(p, WIRELESS_OP_REQUEST_ADAPTER_STOP);
            break;
        case LMAN_MSG_RFU_FATAL_ERROR:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR &&
                p->operation > WIRELESS_OP_INIT_LINK_CALLBACKS)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            gWirelessSessionState = 0;
            break;
        case LMAN_MSG_WATCH_DOG_TIMER_ERROR:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            gWirelessSessionState = 0;
            break;
        case LMAN_MSG_REQ_API_ERROR:
        case LMAN_MSG_CLOCK_SLAVE_MS_CHANGE_ERROR_BY_DMA:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
        case LMAN_MSG_RECV_DATA_REQ_COMPLETED:
            gWirelessSessionState = 0;
            break;
    }
}
